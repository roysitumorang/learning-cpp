// The same tool in idiomatic, allocation-aware Go (single goroutine), for comparison.
// Usage: go run . <file>
package main

import (
	"bufio"
	"bytes"
	"cmp"
	"fmt"
	"os"
	"runtime"
	"slices"
	"time"
)

type stats struct {
	requests, errors, bytes, latencyUs uint64
}

type row struct {
	path string
	stats
}

func parseUint(b []byte) (uint64, bool) {
	if len(b) == 0 {
		return 0, false
	}
	var n uint64
	for _, c := range b {
		if c < '0' || c > '9' {
			return 0, false
		}
		n = n*10 + uint64(c-'0')
	}
	return n, true
}

func addLine(line []byte, byPath map[string]*stats) bool {
	var fields [5][]byte
	for i := range fields {
		field, rest, ok := bytes.Cut(line, []byte{' '})
		if !ok {
			return false
		}
		fields[i], line = field, rest
	}
	status, ok1 := parseUint(fields[3])
	size, ok2 := parseUint(fields[4])
	latency, ok3 := parseUint(line)
	if !ok1 || !ok2 || !ok3 {
		return false
	}
	s := byPath[string(fields[2])] // the compiler avoids the string allocation here
	if s == nil {
		s = &stats{}
		byPath[string(fields[2])] = s
	}
	s.requests++
	if status >= 500 {
		s.errors++
	}
	s.bytes += size
	s.latencyUs += latency
	return true
}

func main() {
	if len(os.Args) < 2 {
		fmt.Println("usage: logstat <file>")
		os.Exit(2)
	}
	var before, after runtime.MemStats
	runtime.ReadMemStats(&before)
	start := time.Now()

	f, err := os.Open(os.Args[1])
	if err != nil {
		fmt.Println("error:", err)
		os.Exit(1)
	}
	defer f.Close()

	byPath := make(map[string]*stats)
	skipped := 0
	sc := bufio.NewScanner(f)
	sc.Buffer(make([]byte, 1<<20), 1<<20)
	for sc.Scan() {
		if !addLine(sc.Bytes(), byPath) {
			skipped++
		}
	}
	if err := sc.Err(); err != nil {
		fmt.Println("error:", err)
		os.Exit(1)
	}

	rows := make([]row, 0, len(byPath))
	for path, s := range byPath {
		rows = append(rows, row{path, *s})
	}
	slices.SortFunc(rows, func(a, b row) int {
		return cmp.Or(cmp.Compare(b.requests, a.requests), cmp.Compare(a.path, b.path))
	})

	elapsed := time.Since(start)
	runtime.ReadMemStats(&after)
	fmt.Fprintf(os.Stderr, "%d ms, %d allocations\n", elapsed.Milliseconds(), after.Mallocs-before.Mallocs)

	fmt.Printf("%-28s %10s %8s %14s %10s\n", "path", "requests", "errors", "bytes", "avg us")
	for _, r := range rows[:min(10, len(rows))] {
		fmt.Printf("%-28s %10d %8d %14d %10d\n", r.path, r.requests, r.errors, r.bytes, r.latencyUs/r.requests)
	}
	fmt.Printf("%d paths, %d malformed lines skipped\n", len(rows), skipped)
}

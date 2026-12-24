// The fast version. Same result, but no allocation per line:
//   - fields are string_views into the input (chapter 6)
//   - numbers are parsed in place with from_chars (chapter 9)
//   - the hash table is one flat array (chapter 18)
//   - each thread has its own table, merged at the end (chapters 13 and 18)
#pragma once

#include <charconv>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "record.hpp"

// Open-addressing hash table with linear probing.
// The keys are views: the input must outlive the table.
class PathTable {
  public:
    PathTable() : slots_(256) {}  // the size is always a power of two

    Stats& operator[](std::string_view key) {
        const std::size_t hash = std::hash<std::string_view>{}(key);
        Slot* slot = &probe(hash, key);
        if (!slot->used) {
            if ((size_ + 1) * 2 > slots_.size()) {  // stay at most half full
                grow();
                slot = &probe(hash, key);
            }
            *slot = Slot{.key = key, .hash = hash, .stats = {}, .used = true};
            ++size_;
        }
        return slot->stats;
    }

    template <class F>
    void for_each(F&& fn) const {
        for (const Slot& s : slots_)
            if (s.used) fn(s.key, s.stats);
    }
    std::size_t size() const { return size_; }

  private:
    struct Slot {
        std::string_view key;
        std::size_t hash = 0;
        Stats stats;
        bool used = false;
    };

    Slot& probe(std::size_t hash, std::string_view key) {
        const std::size_t mask = slots_.size() - 1;
        std::size_t i = hash & mask;
        // Comparing hashes first avoids nearly all string comparisons with other keys.
        while (slots_[i].used && !(slots_[i].hash == hash && slots_[i].key == key))
            i = (i + 1) & mask;
        return slots_[i];
    }

    void grow() {
        std::vector<Slot> old = std::exchange(slots_, std::vector<Slot>(slots_.size() * 2));
        for (const Slot& s : old)
            if (s.used) probe(s.hash, s.key) = s;
    }

    std::vector<Slot> slots_;
    std::size_t size_ = 0;
};

// Removes the text up to `sep` from the front of `rest` and returns it.
inline bool take_field(std::string_view& rest, char sep, std::string_view& field) {
    const auto pos = rest.find(sep);
    if (pos == std::string_view::npos) return false;
    field = rest.substr(0, pos);
    rest.remove_prefix(pos + 1);
    return true;
}

template <class Int>
bool parse_number(std::string_view text, Int& out) {
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, out);
    return ec == std::errc{} && ptr == end;
}

inline bool add_line(std::string_view line, PathTable& table) {
    std::string_view time, method, path, status_text, bytes_text;
    if (!take_field(line, ' ', time) || !take_field(line, ' ', method) ||
        !take_field(line, ' ', path) || !take_field(line, ' ', status_text) ||
        !take_field(line, ' ', bytes_text))
        return false;
    unsigned status{};
    std::uint64_t bytes{}, latency{};
    if (!parse_number(status_text, status) || !parse_number(bytes_text, bytes) ||
        !parse_number(line, latency))
        return false;
    table[path].add(status, bytes, latency);
    return true;
}

struct Partial {
    PathTable table;
    std::uint64_t skipped = 0;
};

inline Partial analyze_chunk(std::string_view text) {
    Partial result;  // a local: nothing is shared while the thread is working
    while (!text.empty()) {
        const auto newline = text.find('\n');
        if (!add_line(text.substr(0, newline), result.table)) ++result.skipped;
        if (newline == std::string_view::npos) break;
        text.remove_prefix(newline + 1);
    }
    return result;
}

inline Report analyze_fast(std::string_view text, unsigned threads) {
    if (threads == 0) threads = 1;
    std::vector<Partial> partials(threads);
    {
        std::vector<std::jthread> workers;
        workers.reserve(threads);
        const std::size_t target = text.size() / threads;
        for (unsigned i = 0; i < threads; ++i) {
            std::string_view chunk = text;
            if (i + 1 < threads) {  // cut after the next line break, never inside a line
                const auto newline = text.find('\n', target);
                if (newline != std::string_view::npos) chunk = text.substr(0, newline + 1);
            }
            text.remove_prefix(chunk.size());
            workers.emplace_back([chunk, &out = partials[i]] { out = analyze_chunk(chunk); });
        }
    }  // joined here

    PathTable& total = partials[0].table;
    Report report{.rows = {}, .skipped = partials[0].skipped};
    for (std::size_t i = 1; i < partials.size(); ++i) {
        partials[i].table.for_each([&](std::string_view k, const Stats& s) { total[k].merge(s); });
        report.skipped += partials[i].skipped;
    }
    report.rows.reserve(total.size());
    total.for_each([&](std::string_view k, const Stats& s) {
        report.rows.push_back({std::string(k), s});  // copy the key only now
    });
    sort_rows(report.rows);
    return report;
}

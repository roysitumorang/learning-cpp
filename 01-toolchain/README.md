# 01. Toolchain

**Run:** `./build/release/ch01_hello YourName` · **Code:** [hello.cpp](hello.cpp),
[greeting.hpp](greeting.hpp), [greeting.cpp](greeting.cpp)

## From Go to C++

`go build` is one tool that does everything. In C++ the same jobs are split up:

| Go | C++ |
|---|---|
| `go build` | A compiler (`g++`, `clang++`) driven by a build system (CMake) |
| `go.mod` | `CMakeLists.txt`, plus a package manager such as vcpkg or Conan if you need one |
| `go test` | `ctest`, with a framework such as GoogleTest or Catch2 |
| `gofmt`, `go vet` | `clang-format`, `clang-tidy` |
| `gopls` | `clangd` |
| `go test -race` | ThreadSanitizer |

## How a program is built

The compiler handles **one `.cpp` file at a time** and knows nothing about the others. A second
tool, the linker, joins the results.

```text
hello.cpp    ──compile──> hello.o ───┐
                                     ├──link──> ch01_hello
greeting.cpp ──compile──> greeting.o ┘
```

So how does `hello.cpp` know that `greeting::make` exists? Through a **header**. It holds the
*declaration* (name and types), and the `.cpp` file holds the *definition* (body):

```cpp
// greeting.hpp
#pragma once

#include <string>
#include <string_view>

namespace greeting {

std::string make(std::string_view name);

}  // namespace greeting
```

`#include` is literal: the header's text is pasted into the file. `#pragma once` prevents pasting
the same header twice. A `namespace` groups names, like a package name does.

By hand, the build looks like this:

```bash
g++ -std=c++23 -O2 -Wall -Wextra -Icommon 01-toolchain/hello.cpp 01-toolchain/greeting.cpp -o hello
```

Two errors you will meet early:

- **`undefined reference to 'greeting::make'`** comes from the linker. The declaration was found, but
  the `.cpp` with the body is missing from the build.
- **`multiple definition of ...`** means a function body in a header ended up in several files. Move
  it to a `.cpp`, or mark it `inline`.

Templates and `constexpr` functions are the exception: their bodies belong in headers, because the
compiler must see them wherever they are used.

## Best practices

- Turn on `-Wall -Wextra` from the first day. C++ warnings often point at real bugs.
- Include what you use, and never write `using namespace std;` in a header.
- Put file-private helpers in an unnamed namespace, the counterpart of unexported names.
- Point your editor at `clangd`. CMake writes `build/release/compile_commands.json`, which clangd
  reads. Link it to the project root: `ln -s build/release/compile_commands.json .`

## Exercises

1. Add `std::string shout(std::string_view name)` to the greeting files and call it from `main`.
2. Remove `greeting.cpp` from `CMakeLists.txt` and read the linker error. Then put it back.

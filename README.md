# mini-grep

A small `grep`-like command-line tool in C++17. It searches a file or a whole directory tree for a
piece of text. Files are searched in parallel, and the results always come out in the same order.

```text
> mini-grep -r -n --include "*.txt" cat filedata
filedata\textFile.txt:1:a cat
filedata\textFile.txt:3:another cat
filedata\top.txt:1:first cat
```

## Usage

```text
mini-grep [options] [--] pattern path
```

| Option | Effect |
|---|---|
| `-i` | ignore the case of ASCII letters |
| `-n` | print line numbers |
| `-r` | search all files in the directory `path` and below |
| `--include PATTERN` | with `-r`, search only files whose name ends in `PATTERN`, e.g. `*.txt` |
| `--exclude PATTERN` | with `-r`, skip files whose name ends in `PATTERN` |
| `--help` | print the help |

Options come before the pattern and the path. Use `--` if the pattern starts with a dash.

The exit code is 0 if a line matched, and 1 if none matched or an error occurred.

## How it works

- **Matching** uses the Boyer-Moore-Horspool algorithm, which can skip ahead by up to the length of
  the pattern instead of checking every position.
- **Parallel search** first collects and sorts the file paths. Each file is then a job for a
  [thread pool](mini-grep/src/thread_pool.h), fed by a
  [blocking queue](mini-grep/src/thread_queue.h) built on a mutex and a condition variable.
- **Stable output** comes from giving each job its own result slot. The calling thread merges the
  slots in path order after all workers have finished, so the workers never print.
- **Errors** in one file do not hide the matches from the others. They are printed first, then the
  failure is reported on stderr.

The reasoning behind two of these choices is written down as decision records:
[option order](docs/adr/0001-cli-option-order.md) and
[ordering of parallel results](docs/adr/0002-parallel-directory-search-ordering.md).

## Performance

Recursive search compared with the earlier single-threaded version, median times:

| Files | Single-threaded | Parallel | Speedup |
|---|---|---|---|
| 200 files of 256 KB | 2032 ms | 490 ms | 4.1x |
| 2000 files of 2 KB | 582 ms | 217 ms | 2.7x |

Measured on Windows 11 with an Intel Core i5-1135G7 (4 cores, 8 threads), generated text files that
were already in the file cache, and a Clang release build. The single-threaded version was pinned to
one core, where it ran fastest.

The matcher has its own benchmark, `mini-grep-benchmark`. In it, Boyer-Moore-Horspool was about 5 to
7 times faster than a naive search for patterns of 17 and 20 characters, but about 4 times slower for
a single character, where it cannot skip anything.

## Build and test

You need CMake 3.21 or newer, a C++17 compiler and [vcpkg](https://vcpkg.io), with the environment
variable `VCPKG_ROOT` set to the vcpkg folder. vcpkg installs the only dependency, Catch2.

```text
cd mini-grep
cmake --preset ci -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

With Visual Studio the program is `build/Release/mini-grep.exe`; with a single-configuration
generator such as Ninja or Make it is `build/mini-grep`.

The tests cover the matcher, the option parser, the queue and the thread pool as units, and the
finished program from the command line. GitHub Actions runs them on Windows with MSVC, and on Linux
with AddressSanitizer and UndefinedBehaviorSanitizer.

## Limits

- The pattern is plain text, not a regular expression.
- `-i` only covers ASCII letters.
- Files that contain a NUL byte count as binary and are not searched.
- `--include` and `--exclude` only compare the end of the file name, after one optional leading `*`.
- Paths are printed as UTF-8. If names look garbled in a Windows console, run `chcp 65001` first.

## License

[MIT](LICENSE)

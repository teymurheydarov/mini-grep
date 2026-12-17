# ADR 0002: Parallel directory search ordering

- **Date:** 2026-12-15
- **Status:** Accepted

## Context

Milestone 7 introduces parallel recursive file searching. Worker threads may
finish files in a different order from which the files were discovered.
Without an explicit output-order contract, the same command could print its
matches in a different order between runs, making CLI output and integration
tests nondeterministic.

The current recursive search uses
`std::filesystem::recursive_directory_iterator`, which does not guarantee a
stable traversal order.

## Decision

Recursive file paths are sorted before they are assigned to worker jobs. Each
accepted file receives a monotonically increasing sequence number. Workers may
complete in any order, but the final results are flattened in sequence-number
order. Matches from each file retain the line-number order returned by the
single-file search.

Worker threads search files and return or store their results. Only the calling
thread prints output, after the results have been ordered.

The worker count defaults to `std::thread::hardware_concurrency()`, with a
minimum of one worker. The count will remain an internal parameter so tests
can exercise the search with a controlled number of workers.

Existing error behavior is preserved: binary files are skipped, while a file or
traversal error sets the directory result status to `FileError`. Worker
exceptions must be contained so the queue can be closed and all worker threads
can be joined.

## Consequences

- Output remains deterministic despite nondeterministic worker completion.
- The producer must collect and sort eligible paths before enqueueing work.
- Sorting delays the start of searching until enumeration has completed and
  requires memory proportional to the number of discovered files.
- Aggregation must track each job's sequence number or place results into an
  indexed collection.
- CLI output code remains unchanged because ordering is handled before results
  reach the caller.
- Tests can verify one-worker and multi-worker behavior against the same
  expected output.

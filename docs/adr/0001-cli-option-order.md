# ADR 0001: Command-line option order

- **Date:** 2026-11-21
- **Status:** Accepted

## Context

The CLI accepts a pattern, a path, and the options `-i`, `-n`, and `-r`.
Options mixed with positional arguments make parsing and error handling more
complex.

## Decision

Options must precede the pattern and path:

```text
mini-grep [options] [--] pattern path
```

The optional `--` marks the end of options, allowing positional arguments
that begin with a dash. Recursive search remains a future milestone; `-r`
currently reports that it is unsupported.

## Consequences

- Users cannot rely on options after the pattern being interpreted as options.
- The current parser consumes recognized options only at the beginning. For
  example, `cat -i` treats `-i` as the path, not as an option or a misplaced
  option error. Unknown dash-prefixed arguments before `--` are rejected.
- The simpler rule should be documented in CLI usage and covered by tests.

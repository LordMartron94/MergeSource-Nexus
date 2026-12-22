# Require explicit file sizing for memory maps

Page rounding can expose an unusable range past EOF and lead to SIGBUS.
Refining [ADR 0006](./0006-anonymous-files-and-file-backed-memory-map.md),
`nexus_memory_map` keeps its signature, reports the requested usable byte count
and rejects requests beyond the [observed file size](https://man7.org/linux/man-pages/man2/stat.2.html).
Callers flush pending output and explicitly [resize](https://man7.org/linux/man-pages/man2/ftruncate.2.html)
writable files before mapping when needed.

## Considered Options

Automatic growth could mutate a file even if mapping failed. A separate
mapping object would change every caller to expose a rounded extent that
the kernel already manages.

## Consequences

A short file returns `NEXUS_FILESYSTEM_ERROR_FILE_TOO_SMALL` and clears the
outputs. Reject unrepresentable sizes before conversion. Resizing preserves
the prefix, zero-fills growth and discards truncated data. Clients coordinate
later truncation because the initial check cannot prevent concurrent changes.

[Unmapping](https://man7.org/linux/man-pages/man2/mmap.2.html) and
[protection changes](https://man7.org/linux/man-pages/man2/mprotect.2.html)
accept the returned length at page-aligned addresses and affect all touched
pages. Stack guards still require explicit rounding.

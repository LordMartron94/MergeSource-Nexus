# Resolve symlinks to canonical absolute paths

A single link’s target can be relative or contain further links.
`nexus_filesystem_path_resolve` uses Linux [realpath](https://man7.org/linux/man-pages/man3/realpath.3.html)
to resolve every component of an existing path and return a caller-owned
absolute path. Relative inputs use the current working directory.

## Consequences

Native scratch space follows `PATH_MAX` independently of `NexusPath`
capacity. A result too large for the destination returns `FILE_SIZE_OUT_OF_RANGE`,
and dangling links or cycles return OS errors. Failures clear the output
even when it aliases the input. Omit the input path from native diagnostics
to keep long names from overflowing bounded messages.

Resolution performs filesystem I/O. The result is a snapshot and cannot
guarantee the same object will exist when opened later.

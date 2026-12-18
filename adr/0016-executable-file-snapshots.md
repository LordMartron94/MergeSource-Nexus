# 0016. Capture immutable executable file snapshots in filesystem

## Status
Proposed

## Context and Problem Statement
Proteus inspected a source-backed mapping and later loaded its original
pathname. Renaming or editing that source could make native execution consume
bytes different from those admitted. Retaining the source descriptor alone does
not prevent in-place writes or truncation. Nexus owns the file acquisition,
anonymous backing resources and opaque stream construction needed for a fix.

## Decision Drivers
- Freeze the complete candidate before parsing or authentication begins.
- Enforce immutable bytes and length through every alias of the backing inode.
- Keep foundational OS operations inside Nexus, with explicit executable intent.
- Preserve existing writable anonymous files and their consumers.
- Bound copying work without mapping a concurrently mutable source.

## Considered Options
- Expose a staged open/copy/flush/seal sequence to Proteus.
- Provide one Nexus executable-snapshot constructor using the existing handle.
- Use a private filesystem temporary copy instead of sealed memory backing.

## Decision Outcome
Add `nexus_filesystem_file_executable_snapshot_create(path, out_snapshot)`.
It opens once with final-component no-follow and close-on-exec semantics,
prevents FIFO blocking, checks the opened object is a nonempty regular file,
and copies its initially observed representable byte length into an executable
memfd. It handles partial/interrupted reads and writes, rejects early EOF and
observed length changes, and closes the source before publishing the snapshot.

All raw writes finish before adding and verifying `F_SEAL_WRITE`, `F_SEAL_GROW`,
`F_SEAL_SHRINK` and `F_SEAL_SEAL`. No writable shared mapping or buffered output
exists at that boundary, so no flush step is needed. A successful return owns a
read-only stream at position zero; failure publishes NULL. The inode seals
protect even writable descriptors reopened through procfs. Existing
`nexus_filesystem_file_close` releases the returned stream.

Use explicit `MFD_EXEC` on kernels supporting it. An `EINVAL` rejection of that
fixed flag combination permits retry without only the new EXEC flag on legacy
kernels. Permission/policy denial does not take this fallback. All required
content and length seals remain mandatory. Other platforms retain the existing
unsupported-platform behavior; no writable-file fallback is introduced.

### Pros and Cons of the Options
The staged sequence is flexible, but every consumer must implement the
security-critical order and partial-resource cleanup. The single constructor
absorbs those obligations and uses the existing handle/close API. Its cost is a
new foundational operation plus executable-memfd platform restrictions.

A temporary copy avoids memfd dependence but introduces mutable names,
permissions and cleanup. Ordinary chmod/unlink does not establish equivalent
kernel-enforced immutability against existing writable aliases.

## Consequences
Capture takes O(file size) time and memory-backed storage, using one reusable
buffer without per-chunk allocation. Concurrent source writes can produce a
mixed copy; consumers authenticate exactly the frozen result, not an alleged
instantaneous filesystem version. Intermediate directory symlinks are permitted.

The source mount's noexec setting is not an execution boundary for the copied
object. Executable-memfd policy denial is propagated rather than weakened.
The consumer must reserve the snapshot descriptor for as long as a native
loader may retain its filename identity; this constructor does not own native
loader state or promise a sandbox or authenticated dependency graph.

Tests build the actual public client against the shared library and separately
redirect native calls in a test-only backend object. Production has no test
hook. The regression target checks mutable sources, every backing alias,
capability denial, legacy flags, partial/interrupted I/O and failure cleanup.

## Related Decisions
- [0006-anonymous-files-and-file-backed-memory-map](./0006-anonymous-files-and-file-backed-memory-map.md)
  establishes anonymous files, opaque handles and explicit descriptor access.
- [0011-explicit-file-sizing-for-memory-maps](./0011-explicit-file-sizing-for-memory-maps.md)
  establishes exact usable byte lengths and source-truncation limitations.
- Proteus `adr/0001-immutable-admission-image` consumes this capability for
  admission and native loading of the same image.

## References
- [Linux memfd creation](https://man7.org/linux/man-pages/man2/memfd_create.2.html)
- [Linux file seals](https://man7.org/linux/man-pages/man2/F_GET_SEALS.2const.html)
- [Executable-memfd policy](https://docs.kernel.org/userspace-api/mfd_noexec.html)

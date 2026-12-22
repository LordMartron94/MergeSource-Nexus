# Freeze executable bytes before admission

Proteus could inspect one file image and later load different bytes from
the same path. Nexus captures a complete, nonempty regular file in a
[Linux memfd](https://man7.org/linux/man-pages/man2/memfd_create.2.html)
and verifies [seals](https://man7.org/linux/man-pages/man2/F_GET_SEALS.2const.html)
against writes, growth, shrinkage and further seal changes before returning
a read-only stream. Proteus uses that same snapshot for admission and loading.

## Considered Options

A staged API would distribute ordering and cleanup obligations across
clients. Retaining a descriptor or unlinking a temporary copy leaves
writable aliases capable of changing the image.

## Consequences

Capture builds on [ADR 0006](./0006-anonymous-files-and-file-backed-memory-map.md)
and [ADR 0011](./0011-explicit-file-sizing-for-memory-maps.md). Open the
source once without following the final symlink. Copy the observed length
with bounded scratch storage, rejecting early EOF and detected length changes.
Concurrent edits can still mix versions, so authenticate the frozen result.
Failure publishes no handle.

Use explicit executable intent where supported. Retry without `MFD_EXEC`
only for legacy flag rejection, never for [policy denial](https://docs.kernel.org/userspace-api/mfd_noexec.html).
The copy does not inherit the source mount’s noexec setting, so capture
refuses such a source unless the caller opts in. Keep the
descriptor reserved while a loader may retain its name (Proteus ADR 0001).
This does not isolate execution or authenticate dependencies.

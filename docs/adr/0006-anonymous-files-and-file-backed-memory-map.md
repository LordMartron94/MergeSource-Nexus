# Separate anonymous file ownership from memory mapping

Janus needs to share a buffer with a Wayland compositor without duplicating
Linux memory management. The filesystem owns anonymous files as ordinary
`NexusFileHandle` objects, while `nexus_memory_map` maps either a file or
anonymous memory. The explicit `nexus_filesystem_file_descriptor_get`
accessor allows handoff to external APIs while preserving handle opacity.

## Considered Options

A mapping-only helper would hide ordinary buffered file operations. Widening
the existing map call affected only the stack implementation and avoided
duplicate entry points. A separate `NexusMemorySharing` enum makes the
private or shared choice visible and independent of protection flags.

## Consequences

Linux uses `memfd_create` to create a file without a path. Following
[ADR 0004](./0004-process-spawn-communicate.md), support for other platforms
awaits a concrete implementation. The original contract required sizing
the file for a page-rounded mapping. [ADR 0011](./0011-explicit-file-sizing-for-memory-maps.md)
refines this to the requested usable byte count and explicit size checks.

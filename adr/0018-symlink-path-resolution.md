# 0018. Resolve symlinks to canonical absolute paths

## Status
Proposed

## Context and Problem Statement
Nexus can detect a symlink and follow it for an existence check, but callers
cannot obtain the resolved pathname. Filesystem resolution belongs in Nexus,
without exposing native buffers or making consumers traverse link chains.

## Decision Drivers
- Resolve relative targets and symlinks in every path component correctly.
- Keep output storage and failure handling explicit and caller-owned.
- Reuse native filesystem semantics and existing Nexus memory/error APIs.
- Avoid a mandatory Nexus allocation when a native buffer bound is available.

## Considered Options
- Return a single link's stored target, with readlink semantics.
- Return the fully resolved absolute path, with realpath semantics.

## Decision Outcome
Add `nexus_filesystem_path_resolve(path, out_path)` with realpath semantics.
It accepts files, directories and links, resolves relative input against cwd,
follows links in every component and removes redundant separators and dot
components. Every component must exist. Dangling links and cycles return OS
errors; output exceeding NexusPath capacity returns FILE_SIZE_OUT_OF_RANGE.
Failure empties the output. Input and output may name the same NexusPath.
Native failure messages omit the input pathname so that a valid long path
cannot overflow Nexus's bounded error-message storage while reporting an error.

Linux uses realpath with a native PATH_MAX scratch buffer. The buffer must
follow the native limit, independently of configurable NexusPath capacity.
This adds no wrapper allocation. Other platforms use the established
unsupported-platform behavior, matching Nexus's currently Linux-only errno
conversion rather than supporting success while raising on native failures.

### Pros and Cons of the Options
A single link's stored target can describe dangling links, but it may be
relative and may itself contain more links. It does not answer the requested
whole-path resolution task without additional caller-side traversal.

Canonical resolution delegates traversal and loop detection to the OS and
returns a directly usable absolute path. It requires an existing target and
does not preserve the link's original spelling. A later API can expose raw
link contents if a caller needs that distinct operation.

## Consequences
The public result needs no cleanup. Resolution performs filesystem I/O and
should not be repeated in a hot loop when a stable result can be retained.
Relative inputs depend on the process cwd. The result is a pathname snapshot,
not an opened object or a guarantee against changes before a subsequent open.

Tests exercise the shared-library client through success, failure, explicit
recovery and fixture cleanup. API usability is supported by a call-site
walkthrough and existing Nexus conventions; no human usability study is claimed.

## References
- [realpath semantics and native buffer requirements](https://man7.org/linux/man-pages/man3/realpath.3.html)

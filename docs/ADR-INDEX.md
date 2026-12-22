# Nexus architecture decisions

## Errors and assertions

- [0001 — Return stable pointers to causal error chains](adr/0001-nexus-error-representation.md)
- [0005 — Recover Nexus assertion failures inside isolated test workers](adr/0005-recoverable-assertion-mode.md)

## Memory and containers

- [0002 — Verify allocation metadata before trusting it](adr/0002-memory-debugger-tracking.md)
- [0006 — Separate anonymous file ownership from memory mapping](adr/0006-anonymous-files-and-file-backed-memory-map.md)
- [0007 — Opt into allocation tracking for third-party source](adr/0007-memory-hijack-opt-in-allocation-redirect.md)
- [0008 — Keep surviving elements stable in slabbed containers](adr/0008-slabbed-containers-preserve-element-identity.md)
- [0011 — Require explicit file sizing for memory maps](adr/0011-explicit-file-sizing-for-memory-maps.md)

## Processes and environment

- [0003 — Read environment variables on every lookup](adr/0003-no-environment-variable-caching.md)
- [0004 — Distinguish process launch errors from child exits](adr/0004-process-spawn-communicate.md)
- [0016 — Freeze executable bytes before admission](adr/0016-executable-file-snapshots.md)
- [0017 — Build process arguments and environments separately](adr/0017-process-argument-and-environment-builders.md)

## Files and paths

- [0006 — Separate anonymous file ownership from memory mapping](adr/0006-anonymous-files-and-file-backed-memory-map.md)
- [0011 — Require explicit file sizing for memory maps](adr/0011-explicit-file-sizing-for-memory-maps.md)
- [0016 — Freeze executable bytes before admission](adr/0016-executable-file-snapshots.md)
- [0018 — Resolve symlinks to canonical absolute paths](adr/0018-symlink-path-resolution.md)

## Random generation and hashing

- [0009 — Separate OS entropy acquisition from random generation](adr/0009-separate-entropy-and-random-generation.md)
- [0012 — Shuffle with a caller-owned generator](adr/0012-caller-owned-generator-shuffling.md)
- [0013 — Preserve partial PCG32 draws in portable checkpoints](adr/0013-portable-pcg32-checkpoints.md)
- [0015 — Keep cryptographic hash backends behind Nexus](adr/0015-cryptographic-hash-backends.md)

## Networking

- [0010 — Keep Internet socket policy with callers](adr/0010-low-level-internet-networking.md)

## Builds

- [0014 — Support standalone CMake builds](adr/0014-standalone-cmake-builds.md)

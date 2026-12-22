# Verify allocation metadata before trusting it

Nexus needs heap diagnostics without making its allocator depend on a
container that allocates through it. In `NEXUS_MEMORY_DEBUG_MODE`, each
allocation carries a checksummed header, guards on both sides of the
payload, and links into the live allocation list. Normal bookkeeping
therefore takes constant time.

## Considered Options

Scanning external buckets makes each free scale with the live heap. A
custom hash table adds deletion complexity, while a magic word alone can
miss corrupted sizes or links. As with the [error pool in ADR 0001](./0001-nexus-error-representation.md),
the diagnostic mechanism must avoid circular dependencies.

## Consequences

Check guards and metadata at free and reallocation. On corruption, locate
the block by address from the list head instead of trusting its links.
Keep recently freed blocks poisoned in a bounded quarantine with both
allocation and release sites. Count their resident bytes toward peak memory.

Explicit sweeps check live boundaries and quarantined contents. Persistent
allocations skip leak reporting but still receive integrity checks. The
quarantine limits detection to recent frees, and tracking targets
accidental corruption. Never pass a zero-size reallocation through to libc.

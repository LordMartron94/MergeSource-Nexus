# 0013. Portable PCG32 checkpoints

## Status
Proposed — implementation draft for Mr. Hoorn to finalize.

## Context and Problem Statement
Vertex Siege needs exact continuation of separate encounter and loot streams.
The transparent generator contains algorithm state, pointers and a partly
consumed byte buffer. Copying numeric state words alone does not preserve the
next byte across byte orders; saving the C structure includes representation and
pointer data.

## Decision Drivers
Exact next-byte continuation, explicit value ownership, portability, transactional
validation and keeping private buffer layout out of consumers.

## Considered Options
- Owning-library export/import of a small PCG32 checkpoint value.
- Consumers serialize the generator's transparent fields themselves.

## Decision Outcome
Expose a PCG32 checkpoint with numeric state/increment, eight canonical pending
bytes and their next-byte offset. Export does not advance the stream. Import
checks the odd increment and offset before changing the destination. Persistent
consumers record NEXUS_RANDOM_SEQUENCE_VERSION separately and serialize individual
fields, never padding.

### Pros and Cons of the Options
The owning API preserves the partial buffer without teaching every consumer its
layout. Its surface is algorithm-specific; future algorithms need their own
supported checkpoint contract. Consumer-side snapshots avoid a new API but
expose buffer offsets and host byte order, making persistence depend on details
that are not its responsibility.

## Consequences
Checkpoint operations allocate nothing and retain no storage. Invalid imports
leave the destination unchanged. Tests cover partial byte boundaries and
continuation across multiple generated blocks. This is for deterministic
simulation, not secret storage or secure random generation.

## Related Decisions
Extends [0009. Separate entropy and random generation](./0009-separate-entropy-and-random-generation.md).

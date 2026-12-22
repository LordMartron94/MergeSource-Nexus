# Preserve partial PCG32 draws in portable checkpoints

Vertex Siege needs to resume encounter and loot streams at the exact next
byte. Extend [ADR 0009](./0009-separate-entropy-and-random-generation.md)
with a PCG32 checkpoint containing state, increment, eight canonical pending
bytes and their offset. Numeric state alone drops pending bytes, while a
raw generator copy includes pointers and platform-specific representation.

## Consequences

Export leaves the stream unchanged. Import validates the odd increment
and offset before changing the destination. Callers persist individual
fields and `NEXUS_RANDOM_SEQUENCE_VERSION` separately. The checkpoint
owns its values and serves deterministic simulation only.

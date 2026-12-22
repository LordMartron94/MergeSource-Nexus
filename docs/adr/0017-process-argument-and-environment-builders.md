# Build process arguments and environments separately

Manual array sizing, termination and string lifetimes made process launch
error-prone. Add separate owned argument and environment builders alongside
the [borrowed spawn options of ADR 0004](./0004-process-spawn-communicate.md).
Both copy strings, terminate arrays and keep each argument intact without
shell interpretation.

## Considered Options

Adding fields to the options struct would expose uninitialized values
in existing callers. A generic array would permit invalid operations.
Individual allocations suit small lists and allow immediate replacement
of strings without retaining arena blocks.

## Consequences

Borrowed arrays expire on mutation or destruction. Builders may be destroyed
after spawn returns. Environment updates scan linearly, preserve the first
matching position and drop duplicates. Linux inheritance takes an explicit
snapshot, so later changes visible under [ADR 0003](./0003-no-environment-variable-caching.md)
do not reach the builder.

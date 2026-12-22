# Recover Nexus assertion failures inside isolated test workers

SHIELD needs to report explicit Nexus failures without changing assertion
call sites or weakening normal abort behavior. An armed thread jumps to
the caller’s recovery point and exposes the specific violation through
the [existing error pool](./0001-nexus-error-representation.md) from ADR 0001.
Other threads and unarmed callers retain their normal behavior.

## Considered Options

A global recovery point could jump across threads. A wrapper that calls
`setjmp` and returns would leave an invalid target frame. Restricting
recovery to `_OR_ERROR` would miss ordinary assertions and panics.

## Consequences

The caller executes `setjmp` in a live frame, arms recovery on the direct
return, and disarms it on exit. Recovery disarms itself before `longjmp`
to prevent recursive jumps. Reuse an existing panic error or construct
one from the already rendered message and violation code.

Jumping skips cleanup and may leave locks held or data partially updated.
SHIELD discards workers after any failure (tools/shield ADR 0001).
Hardware faults still require [process isolation under ADR 0004](./0004-process-spawn-communicate.md).

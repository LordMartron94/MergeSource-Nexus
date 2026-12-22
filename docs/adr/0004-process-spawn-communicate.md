# Distinguish process launch errors from child exits

SHIELD needs to distinguish setup failures, ordinary test exits and crashes.
On Linux, Nexus uses `fork` and `execve` with a close-on-exec pipe to relay
setup errors through the OS error facility, preserving a legitimate exit
code of 127. A pidfd identifies the child for polling, signaling and
`waitid` even when process IDs are reused.

## Considered Options

Plain fork and exec lose the reason for an early exit, and `posix_spawn`
does not guarantee the required error detail across implementations.
A numeric PID alone cannot participate in the pipe polling loop. A portable
fallback and pseudo-terminal support await concrete consumers.

## Consequences

The extra pipe requires a short blocking read during launch. The child
uses only async-signal-safe operations before exec. A single poll loop
services input, output, errors and exit together to avoid pipe deadlocks.
Signal termination is an ordinary `NexusProcessExitStatus` outcome.

For repeated requests to a live worker, SHIELD (tools/shield ADR 0001)
borrows the parent-side stdin and stdout descriptors and owns framing
and polling. `nexus_process_communicate` remains a one-shot operation.

Destroy closes descriptors and releases the handle without signaling or
waiting. Callers must explicitly stop and reap a child when needed.
An unreaped child can remain a zombie until its parent exits.

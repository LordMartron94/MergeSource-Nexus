# Return stable pointers to causal error chains

Several call paths can produce the same error code, and the diagnostic
context stack changes as calls return. Nexus returns a `NexusError *` into
a dedicated pool of nonmoving slabs so callers can inspect an arbitrary
chain of causes without copying it. A plain return adds no frame, while
explicit wrapping or forwarding records the path.

## Considered Options

- Forwarding once updated a local value copy and silently lost the link.
  The self-pointer in that copy was easy to overlook, and copying the outer
  value still left its message and cause tied to the pool.
- Stack nodes expire on return, fixed traces lose deep causes, and growing
  one array would require indexing every link to survive relocation.
- Deferred typed argument capture measured faster but complicated the API.
  Format messages immediately because a saved `va_list` cannot safely
  outlive its originating call. Revisit typed capture if profiling warrants it.

## Consequences

The pool grows lazily. Growth failure is fatal because reporting it through
the pool would recurse. Clients never free individual errors and must wait
until outstanding references expire before reclaiming storage in bulk.
Leak reports should recognize retained slabs as intentional. A null format
means no message, and exceeding `NEXUS_PROGRAM_ERROR_MESSAGE_MAX_SIZE` is
a programmer error.

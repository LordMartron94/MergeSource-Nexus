# Opt into allocation tracking for third-party source

Nexus normally poisons raw memory calls to catch accidental use. A
translation unit compiling third-party source can first include
`nexus_hijack.h` to redirect `malloc`, `calloc`, `realloc`, `free`,
`memset` and `memcpy` to Nexus while leaving the default intact elsewhere.

## Considered Options

A global flag would obscure which units opt in. Leaving `calloc` poisoned
would prevent common dependencies from compiling, so an internal adapter
provides zero initialization only for the redirect. Mapping calls stay
poisoned because their flags and error conventions require real translation.

## Consequences

Macros cannot intercept allocations inside prebuilt libraries. For foreign
memory whose contract specifies libc `free`, `nexus_memory_foreign_free`
bypasses both redirection and tracking and accepts null. This replaces the
private Janus wrapper for XCB replies without exposing raw libc calls to
each consumer.

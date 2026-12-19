# 0017. Build process argv and envp with owned builders beside the spawn options

## Status
Proposed

## Context and Problem Statement
`nexus_process_spawn` takes `argv` and `envp` as caller-built `const char *const *`
arrays ([0004-process-spawn-communicate](./0004-process-spawn-communicate.md)).
Callers pay for that. The Advent of Code REPL sizes a `child_arguments[42]` stack
array by hand, tracks its own index, writes the terminating NULL itself and keeps a
separate `option_names[N][64]` buffer so a formatted `--%s` survives until spawn. A
changed `envp` is worse: Nexus does not expose the current environment, so passing
"the environment plus one variable" means copying `environ` by hand. The power
compiler's spawn call shows the other failure: it never set `argv` at all.

## Decision Drivers
- Existing callers and their field-by-field option setup must keep working unchanged.
- No fixed capacity and no caller-owned scratch strings.
- Untrusted text must stay one argument; nothing here may route through a shell.
- Overriding a few environment variables must not mean rebuilding the whole block.
- A spawn is a fork and an exec, so clarity and exact lifetimes beat allocation tuning.

## Considered Options
- Two opaque owned builders, `NexusProcessArguments` and `NexusProcessEnvironment`,
  whose `array_get` yields the field value.
- New builder fields inside `NexusProcessSpawnOptions`.
- One generic string-array type used for both arrays.
- Leave the arrays caller-built and document a recommended pattern.

## Decision Outcome
Add the two builders to `n_process.c` and leave `NexusProcessSpawnOptions` untouched.

`NexusProcessArguments` offers `create`, `append`, `append_formatted`, `array_get` and
`destroy`. `NexusProcessEnvironment` offers `create` (empty), `create_inherited` (a
snapshot of this process's variables), `set`, `set_formatted`, `unset`, `array_get` and
`destroy`. `set` replaces the first entry of that name in place and drops later
duplicates, so an inherited environment keeps its order. Every string is a private copy.
`array_get` returns the builder's own NULL-terminated storage, valid until the next
mutation; `nexus_process_spawn` does not retain it, so a builder is destroyed right after
spawn returns. Allocation follows Nexus's panic-on-exhaustion contract, so none of these
return a `NexusError`; misuse (a NULL handle, an empty name, a name containing `=`)
asserts.

Storage is a `NexusDataList` of pointers that always ends in one NULL element, with one
allocation per string. A `NexusDataArena` was rejected because its blocks are 64 KiB,
which is a poor fit for a handful of short strings, and replaced environment entries could
not be freed until the arena ended.

### Pros and Cons of the Options
Builders beside the options add API but break no caller, and spawn's contract stays
"borrowed, not retained". Builder fields inside the options struct would allow only one of
`argv` or the builder to be meaningful, and every existing caller sets the six fields one
by one, so a new field they never assign would be read uninitialised. A single generic
array type needs fewer symbols but accepts `set` on an argument list and `append` on an
environment, which the compiler cannot catch. Documenting a pattern changes nothing for
the caller that already has to size and terminate the array.

## Consequences
Callers add one create, a few appends and one destroy, and drop the sizing, the manual
NULL and the scratch buffers. Each append is one small allocation and `set` or `unset`
scans the entries linearly; both are negligible next to a fork and an exec, but a caller
that spawns in a tight loop should reuse one builder rather than rebuild it. The
environment builder is a snapshot: later `nexus_environment_variable_set` calls do not
reach it. `create_inherited` is Linux-only like spawn itself; the rest of both builders is
platform independent. Adopting the builders in the AoC REPL and the power compiler is
separate consumer work.

## Related Decisions
- [0004-process-spawn-communicate](./0004-process-spawn-communicate.md) defines spawn,
  its borrowed `argv`/`envp` contract and the Linux scope this record extends.
- [0003-no-environment-variable-caching](./0003-no-environment-variable-caching.md) is
  why the snapshot is explicit and documented rather than a hidden cache.

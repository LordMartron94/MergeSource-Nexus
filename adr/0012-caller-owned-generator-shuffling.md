# 0012. Caller-owned generator shuffling

## Status

Proposed draft for Mr. Hoorn to finalize.

## Context and Problem Statement

Nexus needs shuffling for its reorderable sequences and ordinary C arrays.
Its random API already separates caller-owned generators from secure system
sources and supports fallible byte tapes for replay. Circular containers
can have spare storage; slabbed containers promise stable payload identity.
Intrusive lists have no constant-time indexed access.

## Decision Drivers

- Let callers control reproducibility, generator quality, and security.
- Reuse unbiased bounded sampling rather than introduce another RNG policy.
- Avoid workspace allocation and quadratic scans in the shuffle operation.
- Reorder only live elements and preserve container and pointer contracts.
- Make partial failure and generator advancement explicit.

## Considered Options

1. Accept a seed and choose an internal generator for each shuffle.
2. Accept the existing NexusRandomSource capability.
3. Accept a borrowed NexusRandomGenerator directly.

## Decision Outcome

Choose the third option, as explicitly requested by Mr. Hoorn, following
[0009-separate-entropy-and-random-generation](./0009-separate-entropy-and-random-generation.md).
Every shuffle takes a borrowed, initialized NexusRandomGenerator pointer.
The caller chooses the algorithm, seeds it, and owns its lifetime and state.
No generator, seed, or mutable global state is chosen internally. The
existing generator bounded-draw API owns sampling and error behavior.

`nexus_data_shuffle` handles tightly packed raw arrays of arbitrary element
width. Array views shuffle every capacity slot, with subviews selecting a
range. Lists, stacks, queues, ring buffers, and slabbed list/stack/queue
variants shuffle only live elements. Slabbed variants swap directory
references, preserving payload identity as required by
[0008-slabbed-containers-preserve-element-identity](./0008-slabbed-containers-preserve-element-identity.md).
Circular variants map logical indices directly without linearizing spare
capacity. HashMaps, heaps, bitsets, and append-only chunked lists receive no
shuffle API: their invariants or published purpose do not expose arbitrary
sequence ordering.

Descending Fisher-Yates draws an unbiased uint64 index below each remaining
length and swaps that index with the last remaining element. Fixed-width
draws make the same input and generator byte stream yield the same permutation
across 32-bit and 64-bit index widths. Zero and one element consume no bytes.
Uniform independent draws yield equiprobable permutations; a shuffle cannot
improve a weak generator. Rejection sampling has no finite worst-case draw bound.

### Intrusive linked-list workspace

The linked-list operation borrows caller-provided scratch storage for one
pointer per node. It shuffles the directory and commits links after success,
avoiding both hidden workspace allocation and repeated linear selection. Empty
and single-node lists require no workspace. Node addresses, ownership, and
payloads are preserved. The extra caller workspace is the cost of expected
linear time without allocating a directory internally.

### Failure and mutation

Every API returns a Nexus error chain when the generator exhausts. Array-backed
operations retain completed swaps, leaving a valid permutation with unchanged
length, capacity, and allocation. Linked-list failure leaves the original
links untouched because the directory has not been committed. In either
case generator state can have advanced, including through rejected draws; no
rollback of generator state is promised. Callers must check success before
treating output as fully shuffled. Error propagation may grow Nexus's error
pool. Shuffling allocates no workspace; generator calls inherit the existing
lazy per-thread diagnostic initialization. Allocation tests check steady-state
use after that setup. The generator must not overlap the shuffled storage;
shared mutable state requires synchronization.

### Pros and Cons of the Options

Seed-only entry points are convenient but hard-code RNG policy and discard
the caller's stream position. NexusRandomSource would allow custom callbacks
and direct system randomness, but the caller explicitly prefers passing a
RandomGenerator. Accepting that generator matches the requested ownership
boundary and still supports ordinary seeded algorithms, keyed ChaCha20, and
finite replay tapes. It requires explicit initialization and a fallible
return even when a selected algorithm cannot exhaust; direct source injection
is intentionally outside this API.

## Consequences

- Raw arrays and container operations share the same permutation algorithm.
- No scratch allocation or payload copy buffer is hidden in a shuffle.
- Container slot pointers may identify different elements after shuffling;
  slabbed payload pointers retain their identity.
- Intrusive callers provide a reusable pointer directory and synchronize it.
- Reproducible permutations depend on input order, generator state, and the
  documented descending 64-bit sampling contract, not a seed alone.
- Focused tests cover exact permutations and rejection, no-op draw
  consumption, replay, generator exhaustion, wrapped occupancy, allocation
  counts, and slabbed/node identity. Statistical tests alone cannot establish
  correctness or generator security.

## Validation

Debug and Release builds passed `nexus_tests`, `nexus_shuffle_tests`, and
`nexus_random_range_tests`. The focused suites also passed AddressSanitizer
and UndefinedBehaviorSanitizer with `STB_SPRINTF_NOUNALIGNED=1`; leak
detection was disabled. Without that supported stb option, UBSan stops on
a pre-existing unaligned store in vendored `stb_sprintf.h:427`.

The exact compilation-database syntax commands passed all 49 variants for
Nexus and the testbed consumer without compiler warnings. The full project
clang-tidy configuration was run and inspected. Existing include-cleaner
noise (including Nexus-owned NULL), preprocessor/style findings, and
analyzer findings in unchanged filesystem, identity, and memory code keep
the library-wide checker from reporting clean. No actionable findings
remain in the new shuffle/range logic or focused tests.

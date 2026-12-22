# Separate OS entropy acquisition from random generation

Deterministic replay and OS entropy have different guarantees. Keep
`nexus_entropy_system_fill` responsible for OS acquisition and move random
sources, explicit generator state and basic sampling to Nexus’s random
system so Blaze can build on them. Distribution sampling, SIMD and parallel
scheduling belong in Blaze.

## Consequences

Migrate identity injection and generator callers without compatibility
aliases. Secure system draws use OS entropy with no deterministic fallback.
Seed helpers return raw bits and leave generator initialization to callers.
Hash maps use secure system bytes. Callers synchronize shared mutable state.

`NEXUS_RANDOM_SEQUENCE_VERSION` fixes each named stream across platforms,
including little-endian word order and mixed draw sizes. Preserve algorithm
variants and golden vectors across releases. Changes require a new identifier
or versioned API. Generator object memory is private working state.

Bounded integers use [rejection sampling](https://www.pcg-random.org/using-pcg-c-basic.html).
Uniform reals use 24 or 53 upper bits on a fixed grid in [0, 1). Finite
sources can exhaust during rejection. Assign scalars only on success and
discard partial buffers after failure.

Keep the [reference generator variants](https://prng.di.unimi.it/) distinct
from OS randomness. The explicitly seeded [RFC 8439 stream](https://www.rfc-editor.org/rfc/rfc8439.html)
requires an unpredictable secret key and unique stream positions for secure
use. Exhaustion fails before output or state changes. It provides no automatic
reseeding or forward secrecy.

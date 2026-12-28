# Nexus

[Architecture decision index](docs/ADR-INDEX.md)

Some of the implementation in this library is LLM-generated. Nexus is reused
as an extensive foundational core rather than a domain project or mastery goal.

Restored from the archived Nexus snapshot
`705f971421e9c2d31996f4446cd533ec73874a7a`, including the original source,
tests, ADRs, allocation-hijack header, and reference Helm configuration.
The active build uses CMake; `nexus.helm` is retained as archived material.

The public interface is `nexus.h`. The implementation covers platform and
primitive types, errors and assertions, memory, containers, strings, files,
processes, signals, threads, time, entropy, random generation, hashing, identity,
and Internet networking.

For byte decoding with a byte order selected once, initialize a
`NexusByteReader` with `NBO_LSB` (little-endian) or `NBO_MSB` (big-endian):

```c
NexusByteReader reader;
uint32 value;

nexus_bits_reader_initialize(&reader, NBO_MSB);
value = nexus_bits_reader_uint32_read(&reader, bytes + offset);
```

The reader stores only the byte order. Each call accepts a byte pointer;
the caller supplies enough readable bytes and controls offsets. Reads
allocate nothing and leave the reader unchanged. The typed read functions
cover uint16/32/64, int16/32/64, and real32/64, alongside the existing
explicit `_lsb` and `_msb` decoders.

Identity lives in `nexus_identity_*`. `nexus_identity_uuid_is_nil` tests for the
Nil UUID, `nexus_identity_uuid_precedes` orders two of them, and
`nexus_identity_uuid_is_canonical` for text in the lowercase
8-4-4-4-12 spelling. `nexus_identity_uuid_key_write` writes a UUID as the key of a
`NexusDataWordMap` with `NEXUS_UUID_KEY_WORDS` key words. Equal UUIDs, and only
those, give equal keys. The word order may differ between architectures, so do
not store the key.

Calendar dates live in `nexus_time_date_*`: parse and format `YYYY-MM-DD`, count
days from 1970-01-01, add days or months (clamped to the month's end) and find
the weekday, with no time zone. Decimal amounts are whole numbers of units of
10^-scale: `nexus_strings_decimal_parse` and `nexus_strings_decimal_format` read
and write them without floating point.

## Dependencies and build

On Debian 12, install the build tools and OpenSSL 3 development files with
`sudo apt install build-essential cmake git libssl-dev`. Other Linux systems
need C and C++ compilers, Git, CMake 3.20+ and OpenSSL 3 development files.
Linux is the validated platform.

```sh
git clone --branch public https://github.com/LordMartron94/MergeSource-Nexus.git nexus
cmake -S nexus -B nexus/build -DCMAKE_BUILD_TYPE=Release
cmake --build nexus/build --parallel 2
ctest --test-dir nexus/build --output-on-failure --parallel 2
```

CMake downloads pinned stb, xxHash, BLAKE3 and Argon2 sources into the build directory.
For offline builds, provide existing source directories:

```sh
cmake -S nexus -B nexus/build -DCMAKE_BUILD_TYPE=Release \
  -DFETCHCONTENT_SOURCE_DIR_NEXUS_STB=/path/to/stb \
  -DFETCHCONTENT_SOURCE_DIR_NEXUS_XXHASH=/path/to/xxHash \
  -DFETCHCONTENT_SOURCE_DIR_NEXUS_BLAKE3=/path/to/BLAKE3 \
  -DFETCHCONTENT_SOURCE_DIR_NEXUS_ARGON2_SOURCE=/path/to/phc-winner-argon2
```

The pins are stb `31c1ad37456438565541f4919958214b6e762fb4` and
xxHash `c0b5ea995d66691734b1a79ad89e73a0d2fd5a53`. stb is available under MIT or public domain;
xxHash uses BSD 2-Clause. Their source directories contain the licences.

An embedding CMake project can use `add_subdirectory(path/to/nexus)` and link
`Nexus::Nexus`. Existing `MergeSource::Options`, `External::stb`,
`External::xxhash` and `Threads::Threads` targets are reused when provided by
the parent. Set
`BUILD_TESTING=OFF` to omit the tests. This is a source build; installed
`find_package` packages are not provided.

Diagnostic source locations beneath the current working directory are displayed
relative to it. Locations outside that directory keep their original paths.
Error capture and diagnostic observers retain the original source locations;
the shortening happens only when rendering text, without allocating memory.

Entropy acquisition lives in `nexus_entropy_system_fill`. General random
generation lives in `nexus_random_*`: the system source supplies secure OS
bytes, while caller-owned generators use explicit seeds and never acquire
entropy automatically. There is no implicit global PRNG state. Statistical
distributions, vectorized generation, and parallel stream scheduling belong
in Blaze.

Use `nexus_random_system_source_get` for secure random sampling, or initialize
a `NexusRandomGenerator` for reproducible output. Source and generator APIs
provide byte fills, uint32/uint64 draws, unbiased bounded integers in
`[0, upper_bound)`, and real32/real64 values on uniform 24/53-bit grids in
`[0, 1)`. Bounds must be positive. Sampling inherits the source's quality;
tapes and counters are diagnostic fixtures. Scalar outputs change only on
success; byte buffers must be discarded after a source failure. Rejection
sampling may consume rejected draws before a finite source exhausts.

For explicit lower and upper bounds, use
`nexus_random_source_uint32_range_get` / `uint64_range_get`, or their
`nexus_random_generator_*` equivalents. Signed `int32_range_get` and
`int64_range_get` variants support negative bounds and intervals crossing
zero, including spans wider than the signed type's positive range, without
signed overflow or out-of-range signed casts. These draw unbiased integers in
`[minimum, maximum)`: minimum is included, maximum is excluded, and minimum
must be less than maximum. They retain the max-only APIs' rejection and
failure behavior, including leaving output unchanged on failure.

`NEXUS_RANDOM_SEQUENCE_VERSION` pins the byte-stream and scalar conventions
across library releases. Named algorithms retain their specified sequences;
generator object memory is not a serialization format. ChaCha20 follows
RFC 8439 and reports exhaustion before its block counter could repeat. A
secret, unpredictable key and unique stream positions remain the caller's
responsibility; use the system source for ordinary secure randomness.

To draw a fresh seed without constructing a source, use
`nexus_random_seed_uint32_get`, `nexus_random_seed_uint64_get`, or
`nexus_random_seed_uint128_get`. Use `nexus_random_seed_fill` for arbitrary
byte counts, such as a 32-byte ChaCha20 key. These helpers always use the
secure OS source, accept every bit pattern including zero, and leave
generator initialization explicit. Record the resulting seed for replay;
typed outputs change only on success. Discard a byte seed buffer on error.

The entropy/random split removes the old entropy generator/source API:
`NexusEntropyGenerator`, `NexusEntropySource`, `NexusEntropyAlgorithm`,
`NEA_*`, and `nexus_entropy_generator_*` / `nexus_entropy_source_*` become
their `Random`, `NRA_*`, and `nexus_random_*` equivalents. The system-source
getter moves to random; the entropy fill drops its dummy state argument.
Generator errors use `NEXUS_RANDOM_ERROR_*`. UUID injection uses
`nexus_identity_uuid_v4_generate_with_random` and
`nexus_identity_uuid_v7_generate_with_random`. Compatibility aliases are
deliberately absent. See the draft
[ADR 0009](docs/adr/0009-separate-entropy-and-random-generation.md) for the
responsibility boundary and exact sequence contract.

Networking lives in `nexus_network_*`: numeric IPv4/IPv6 endpoints, explicit
OS hostname resolution, TCP/UDP socket ownership, bind/listen/accept/connect,
partial I/O, half-close, socket options, and reusable readiness waits. The
backend currently supports Linux; other platforms raise on use. It provides
no event loop, TLS, HTTP, or protocol framing. Socket handles and wait sets
must be released explicitly. See the draft
[ADR 0010](docs/adr/0010-low-level-internet-networking.md).

For a TCP server, parse a local address, create a socket, set options before
binding, bind, and listen. Query the local address after binding port zero
to discover the assigned port. Accept returns a separately owned socket.
A client resolves or parses its destination, creates a matching socket,
and connects. When connect returns `NNO_IN_PROGRESS`, wait for readiness
and call `nexus_network_socket_connect_finish` to inspect the final result.
Close a failed TCP connection rather than reusing it.

`NNO_WOULD_BLOCK` and pending connections are ordinary outcomes, separate
from `NexusError`. Keep the untransferred suffix after a short TCP send.
TCP receive distinguishes `NNO_END_OF_STREAM`; an empty UDP datagram is
`NNO_COMPLETE`. UDP truncation is `NNO_TRUNCATED`, and the reported size is
the full message length, potentially larger than the buffer. Only the
buffer's capacity was written, and the discarded suffix cannot be read
later. `nexus_network_wait` reuses a fixed-capacity wait set, reports
readiness/error/hangup flags, and preserves its timeout across signals.
Nonblocking I/O remains necessary after readiness because readiness is a
hint. Another thread ends a wait early with `nexus_network_wait_set_wake`,
and the waiter asks `nexus_network_wait_set_woken_take` whether that happened.
Successful I/O and waits allocate no Nexus memory. Resource setup,
resolution, and diagnostics retain Nexus's documented allocation and
synchronization contracts.

From the Nexus source directory, use a separate debug build.

```sh
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug --parallel 4 --target nexus_tests nexus_network_tests
ctest --test-dir build-debug --output-on-failure -R '^nexus(_network)?_tests$'
```

Consumers link the CMake target `Nexus::Nexus`. Debug builds enable developer
assertions, memory guards, and allocation tracing consistently in the library
and its consumers; other configurations disable those development facilities.

## Structured reports

Nexus reports retain copied, typed content independently of an output target.
A builder composes sections, fields, groups, paragraphs, lists, tables, notices,
literals, separators, and series through a small generic element descriptor.
Finalization transfers an immutable report; resetting the builder starts another
without altering reports already finalized. A finalized report can be inspected
and rendered repeatedly or concurrently to independent destinations.

Storage type, semantic unit, notation/scaling, and presentation style are separate
value properties. Typed constructors avoid selecting incompatible storage kinds.
Caller-defined units, rate denominators and custom formatters remain available.
IEC notation scales caller-defined units by powers of 1024; SI uses powers of
1000. Explicit scale/prefix overrides automatic selection.
The count/size/duration/rate constructors are convenience annotations on ordinary
values. Report composition performs no statistical computations: series retain
supplied coordinates, values and optional bounds, with semantic tags for custom
renderers. Blaze remains responsible for numerical analysis.

Columns retain machine keys, headings, type expectations, explicit missing data,
independent formatting and layout, optional visibility/priority, spanning group
labels, summary rows and individual/common scaling policies. Budgets constrain
retained elements, values, text, rows and columns; there is no fixed 16-column
ceiling. Generic hierarchy uses stable handles, independent of list storage.

The plain-text renderer controls alignment, wrapping, truncation, optional columns,
units and depth. ANSI role themes and Unicode display-width callbacks belong to
that renderer, not to the document. Default rendering is unstyled. The default
width convention counts codepoints; a terminal-aware caller may supply wide and
combining character widths. Custom renderers inspect original values through the
public report API; HTML, JSON, Markdown and interactive graphics need not become
foundational dependencies.

Renderers write through a caller-owned callback. Writes consume every supplied
byte or fail; nontransactional destinations can retain a partial prefix. Optional
begin/commit/rollback hooks allow atomic destinations. The string-builder adapter
rolls back to its original length on failure. Output is buffered before delivery
so small layout fragments do not become individual file/network writes.

`nexus_report_tests` covers retained ownership and lifecycle, original numerical
values across different renderers, column typing/scaling, optional columns,
Unicode widths, themes, explicit missing values, capacity failures, and atomic
versus partial output behavior.

## Cryptographic hashes

`nexus_hash_digest` and its named SHA-256, SHA-512, BLAKE2b-512, BLAKE2s-256,
and BLAKE3 entry points produce canonical digest bytes. For streaming input,
create a `NexusHashContext`, update it, finalize into caller storage, and
always destroy it, including after an error. HMAC-SHA-256 and HMAC-SHA-512
produce full-length authentication tags; `nexus_hash_equal_constant_time`
compares validated equal-length tags. Existing XXH3 remains noncryptographic.

Argon2id v1.3 derives 32 bytes with a 16-byte salt. Generate a fresh salt
with `nexus_entropy_system_fill`, persist the salt, costs, version and digest,
and bound stored costs against your resource policy before verification.
The default costs are 64 MiB total memory, three passes and four lanes.

Builds require OpenSSL 3 development files. CMake fetches pinned BLAKE3 1.8.2
and Argon2 20190702 backends; BLAKE3's build also requires a C++ compiler.
`-DNEXUS_HASH_ENABLE_BLAKE3=OFF` and `-DNEXUS_HASH_ENABLE_ARGON2ID=OFF` disable
those dependencies explicitly. Disabled entry points return
`GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED`; no other algorithm is substituted.
Backend headers and types are private. See the proposed decision
[0015-cryptographic-hash-backends](docs/adr/0015-cryptographic-hash-backends.md).

Build target `nexus_hash_crypto_tests` and run
`ctest --test-dir <build-directory> -R '^nexus_hash_crypto_tests$' --output-on-failure`
for the focused crypto regression suite.

## API reference

The [API reference](docs/api/README.md) is generated from the public headers. To read it in a browser, run
this from the Nexus directory and open the address it prints. It needs Python 3.9 or later and no packages.

```sh
python3 docs/api/serve.py
```

# 0015. Cryptographic hash backends

## Status
Proposed

## Context and Problem Statement
Nexus has fast noncryptographic hashes but now exposes cryptographic digests,
message authentication and password hashing. Their implementations need
maintained backends, canonical byte outputs, and repeatable build integration
both in MergeSource and in a standalone Nexus checkout.

## Decision Drivers
- Keep backend types and includes inside `src/n_hash_crypto.c`.
- Verify wrapper behavior against known digests and independent implementations.
- Preserve C90 for Nexus and its consumers, and upstream SIMD dispatch for BLAKE3.
- Make unavailable optional algorithms explicit rather than substituting a hash.

## Considered Options
- Declare the existing OpenSSL, BLAKE3 and Argon2 backend choices in CMake,
  pinning the two fetched implementations.
- Require manually installed BLAKE3 and Argon2 libraries in every environment.

## Decision Outcome
Keep OpenSSL 3 as a required system dependency and fetch pinned BLAKE3 1.8.2
and Argon2 20190702 sources through CMake. Both optional backends default to
on; explicit disable switches retain the API and return `UNSUPPORTED`.
OpenSSL provides SHA-256, SHA-512, BLAKE2, HMAC, cleansing and comparison.
The reference Argon2 backend fixes version 1.3 and uses its portable core.
BLAKE3 retains upstream's architecture dispatch. Its internal C99 requirement
does not propagate into Nexus's C90 compilation.

### Pros and Cons of the Options
Pinned sources make optional algorithms available consistently without local
package conventions, at the cost of initial network access, fetched source
maintenance and extra build work. OpenSSL remains a system dependency so its
security maintenance follows the host environment.

Manual installation avoids source fetching but BLAKE3 and Argon2 development
packages were absent in the validation environment; installations and versions
would vary between standalone and workspace builds.

## Consequences
Digest contexts own backend state; callers destroy them after success or
failure. Updates allocate no Nexus wrapper storage. One-shot calls allocate
a context; repeated small-message hot paths should account for that cost.
Argon2 callers retain resource-policy, salt-generation and credential-storage
responsibility. Disabled algorithms fail explicitly, preserving output bytes.
Tests cover both enabled and disabled configurations, known digests, streaming,
HMAC and independent Argon2id outputs. This is functional assurance, not a
cryptographic certification or a timing proof.

## Related Decisions
- [0009-separate-entropy-and-random-generation](./0009-separate-entropy-and-random-generation.md)
  supplies the salt-generation boundary.
- [0014-standalone-cmake-builds](./0014-standalone-cmake-builds.md)
  establishes pinned dependencies for standalone builds.

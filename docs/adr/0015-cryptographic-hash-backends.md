# Keep cryptographic hash backends behind Nexus

Workspace and standalone builds need consistent algorithms without exposing
backend types through the C90 interface. Require system OpenSSL 3 and use
the [pinned build approach of ADR 0014](./0014-standalone-cmake-builds.md)
for BLAKE3 1.8.2 and Argon2 20190702. Both optional backends default on,
and disabling either preserves its API and returns `UNSUPPORTED` without
changing output bytes.

## Considered Options

Manual installation avoids fetching source but depends on local package
availability. System OpenSSL follows host maintenance, while Nexus maintains
the other pins and isolates BLAKE3’s SIMD dispatch and C99 requirements.

## Consequences

Callers destroy digest contexts after success or failure. Updates allocate
no wrapper storage, while one-shot calls allocate a context. Argon2 uses
the portable version 1.3 core. Clients own resource limits, credential
storage and [salt generation under ADR 0009](./0009-separate-entropy-and-random-generation.md).

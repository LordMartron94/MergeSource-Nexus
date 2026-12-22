# Support standalone CMake builds

Public Nexus and Blaze checkouts previously required private workspace
targets. Prefer parent-provided targets, with fallback compiler policy and
FetchContent pins for the upstream bases of stb and xxHash in Nexus.
Blaze uses a sibling Nexus checkout or `BLAZE_NEXUS_SOURCE_DIR` when
`Nexus::Nexus` is absent.

## Consequences

The fallback generates the stb_sprintf implementation in the build tree
and needs ongoing alignment with workspace flags. Offline builds supply
source overrides. Blaze retains explicit OpenBLAS selection under Blaze
`docs/adr/0016-optional-openblas-backend`. Neither Nexus nor OpenBLAS
is downloaded automatically for Blaze.

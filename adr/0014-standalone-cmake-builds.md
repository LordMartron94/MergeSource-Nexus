# 0014. Standalone CMake builds

## Status
*Proposed*

## Context and Problem Statement

Nexus and Blaze are public repositories, but their build files require targets
defined only in the private MergeSource checkout. A user cannot build the
public sources without reconstructing the compiler policy and third-party
targets. The vendored dependency heads also contain local commits that are
not available from their upstream repositories.

## Decision Drivers

- Public source checkouts must build without private infrastructure.
- Keep the existing compiler flags and dependency code.
- Reuse parent-provided targets in MergeSource and other embedding projects.
- Permit offline builds with caller-provided dependency source directories.

## Considered Options

1. Add standalone fallbacks and pinned upstream downloads.
2. Document a wrapper project that users maintain themselves.
3. Keep the public sources readable but dependent on MergeSource to build.

## Decision Outcome

Mr. Hoorn selected option 1. Nexus owns the fallback compiler policy and
FetchContent declarations for stb and xxHash. It pins the exact upstream
bases of the vendored copies, and generates the two-line stb_sprintf
implementation in the build directory. Parent-provided targets take
precedence over every fallback.

Blaze builds a sibling Nexus source checkout when `Nexus::Nexus` is absent;
`BLAZE_NEXUS_SOURCE_DIR` allows another location. Its optional OpenBLAS
backend continues to accept an explicit source checkout or installed
libraries. No dependency is fetched for the native backend beyond Nexus's
existing stb and xxHash requirements.

### Pros and Cons of the Options

1. Standalone fallbacks give users ordinary CMake commands and keep dependency
   versions fixed. A first online configure downloads the dependencies, and
   the fallback compiler flags must track the workspace policy.
2. A documented wrapper avoids build changes but makes every user reproduce
   private build details and maintain them when targets change.
3. Keeping the status quo adds no maintenance, but the public libraries
   remain unusable without access to the private workspace.

## Consequences

Both projects work as top-level builds or as source subdirectories. Offline
consumers supply FetchContent source overrides. CMake package installation
and automatic acquisition of Nexus or OpenBLAS are outside this change.
Validation must cover separate source checkouts and the existing workspace.
stb's MIT/public-domain choice and xxHash's BSD 2-Clause licence remain with
their downloaded source trees.

## Related Decisions

Blaze `adr/0016-optional-openblas-backend` defines the unchanged backend
selection and licensing boundary used by the standalone Blaze build.

# Shuffle with a caller-owned generator

To preserve replay across index widths, use descending Fisher–Yates with
unbiased 64-bit bounded draws from a borrowed `NexusRandomGenerator`.
Following [ADR 0009](./0009-separate-entropy-and-random-generation.md),
the caller chooses the algorithm, seed and stream position. Empty and
single-element sequences consume no draws.

## Considered Options

An internal generator would impose a policy and lose stream position.
A general random source would allow callbacks, but the selected contract
specifically requires an initialized generator.

## Consequences

Array views shuffle their entire range. Containers shuffle live elements
only, using logical indices for circular storage and reference swaps for
[slabbed identity under ADR 0008](./0008-slabbed-containers-preserve-element-identity.md).
Intrusive lists borrow a pointer per node to avoid hidden allocation and
quadratic traversal. Links change only after success.

On exhaustion, indexed sequences retain completed swaps and remain valid
permutations. Rejected draws may consume additional bytes. No failure rolls
back the generator. Keep it separate from shuffled storage and synchronize
shared access.

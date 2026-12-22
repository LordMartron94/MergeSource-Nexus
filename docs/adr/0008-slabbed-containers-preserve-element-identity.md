# Keep surviving elements stable in slabbed containers

Growth, sorting, queue repacking and heap adjustments can move inline
payloads while references remain in use. Slabbed lists, stacks, queues,
priority queues and hash maps store payloads in reusable batches and move
only references when ordering or indexing changes. This preserves the
identity of every surviving element, including hash keys, as in
[Boost’s stable vector](https://www.boost.org/doc/libs/1_92_0/doc/html/doxygen/boost_container_header_reference/classboost_1_1container_1_1stable__vector.html).

## Considered Options

Slabbing inline arrays alone preserves addresses during growth but still
moves elements during reorder. Contiguous variants remain available for
compact scans.

## Consequences

Removal, clear and destruction invalidate affected pointers even if the
slot is reused. Map values can be replaced in place, keys must remain
immutable, and structural changes still invalidate enumeration cursors.
Callers synchronize access and preserve heap ordering fields.

Slabs retain peak storage until destruction. Dead slots hold free links,
and separate reference directories cost space and locality. A zero slab
capacity selects batches of 64 slots. Reservation covers sequence storage,
but hash table tombstone cleanup may still allocate metadata.

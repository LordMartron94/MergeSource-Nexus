# nexus_hijack.h

Generated from the public headers; do not edit.

opt-in alternative to nexus.h's default poisoning of malloc/calloc/realloc/free/memset/
memcpy -- include this BEFORE \<nexus.h> in a translation unit to redirect those identifiers to
Nexus's own tracked implementations instead of refusing to compile on any use of them. Modeled
on Eskil Steenberg's Forge (forge.h's FORGE_MEMORY_DEBUG malloc/realloc/free redirect -- see
nexus.h's own credit to Forge at its top).

### `NEXUS_MEMORY_HIJACK`

```c
#define NEXUS_MEMORY_HIJACK /* tells nexus.h's poison block to skip malloc/calloc/realloc/free/memset/memcpy for this translation unit */
```

### `malloc`, `free`, `realloc`

```c
#define malloc(size)           nexus_memory_allocate(size)
#define free(pointer)          nexus_memory_deallocate(pointer)
#define realloc(pointer, size) nexus_memory_reallocate((pointer), (size))
```

### `calloc`

calloc has no Nexus-native equivalent by design (see nexus.h's own no-calloc-equivalent
comment) -- \_nexus_memory_hijack_calloc exists specifically to back this redirect, not as a
general convenience; see its own doc comment in nexus.h. 

```c
#define calloc(count, size) _nexus_memory_hijack_calloc((count), (size), __FILE__, __LINE__)
```

### `memset`, `memcpy`

```c
#define memset(pointer, value, size)      nexus_memory_bytes_set((pointer), (size), (value))
#define memcpy(destination, source, size) nexus_memory_bytes_copy((source), (destination), (size))
```

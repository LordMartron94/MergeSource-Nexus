# nexus.h

Generated from the public headers; do not edit.

## GLOBAL DEFINES

### `NEXUS_PLATFORMS`

```c
#define NEXUS_PLATFORMS
```

### `NEXUS_PLATFORM_WINDOWS`, `NEXUS_PLATFORM_ANDROID`, `NEXUS_PLATFORM_IOS`, `NEXUS_PLATFORM_MACOS` and 9 more

```c
#define NEXUS_PLATFORM_WINDOWS 1
#define NEXUS_PLATFORM_ANDROID 1
#define NEXUS_PLATFORM_IOS 1
#define NEXUS_PLATFORM_MACOS 1
#define NEXUS_PLATFORM_FREEBSD 1
#define NEXUS_PLATFORM_BSD     1
#define NEXUS_PLATFORM_NETBSD 1
#define NEXUS_PLATFORM_OPENBSD 1
#define NEXUS_PLATFORM_DRAGONFLY 1
#define NEXUS_PLATFORM_BSDI 1
#define NEXUS_PLATFORM_LINUX 1
#define NEXUS_PLATFORM_UNIX 1
#define NEXUS_PLATFORM_UNKNOWN 1
```

### `NEXUS_PLATFORM_POSIX`

```c
#define NEXUS_PLATFORM_POSIX 1
```

### `NEXUS_PLATFORM_POSIX_API`

NEXUS_PLATFORM_POSIX_API: the platform offers the POSIX file, directory, time and thread functions Nexus's portable-enough code
uses. True on POSIX systems and on MinGW-w64 (Windows), which implements them over the Win32 API.

```c
#define NEXUS_PLATFORM_POSIX_API 1
```

### `NEXUS_ARCHITECTURES`

```c
#define NEXUS_ARCHITECTURES
```

### `NEXUS_ARCH_UNKNOWN`

```c
#define NEXUS_ARCH_UNKNOWN (-1)
```

### `NEXUS_ARCH_X86_64`, `NEXUS_ARCH_X86_32`

```c
#define NEXUS_ARCH_X86_64 1
#define NEXUS_ARCH_X86_32 2
```

### `NEXUS_ARCH_ARM2`, `NEXUS_ARCH_ARM3`, `NEXUS_ARCH_ARM4T`, `NEXUS_ARCH_ARM5` and 7 more

```c
#define NEXUS_ARCH_ARM2   3
#define NEXUS_ARCH_ARM3   4
#define NEXUS_ARCH_ARM4T  5
#define NEXUS_ARCH_ARM5   6
#define NEXUS_ARCH_ARM6T2 7
#define NEXUS_ARCH_ARM7   8
#define NEXUS_ARCH_ARM7A  9
#define NEXUS_ARCH_ARM7R  10
#define NEXUS_ARCH_ARM7M  11
#define NEXUS_ARCH_ARM7S  12
#define NEXUS_ARCH_ARM64  13
```

### `NEXUS_ARCH_MIPS`, `NEXUS_ARCH_SUPERH`, `NEXUS_ARCH_POWERPC`, `NEXUS_ARCH_POWERPC64` and 2 more

```c
#define NEXUS_ARCH_MIPS      14
#define NEXUS_ARCH_SUPERH    15
#define NEXUS_ARCH_POWERPC   16
#define NEXUS_ARCH_POWERPC64 17
#define NEXUS_ARCH_SPARC     18
#define NEXUS_ARCH_M68K      19
```

### `NEXUS_ARCH_RISCV32`, `NEXUS_ARCH_RISCV64`

```c
#define NEXUS_ARCH_RISCV32 20
#define NEXUS_ARCH_RISCV64 21
```

### `NEXUS_ARCH_BIG_ENDIAN`

1 when the target stores the most significant byte of a number first.

```c
#define NEXUS_ARCH_BIG_ENDIAN 1
```

### `NEXUS_ARCH`

```c
#define NEXUS_ARCH NEXUS_ARCH_X86_64
```

### `NULL`

```c
#define NULL 0 /* Defines NULL in C++*/
```

### `TRUE`

```c
#define TRUE 1
```

### `FALSE`

```c
#define FALSE 0
```

### `uint8`, `uint16`, `uint32`

```c
typedef unsigned char  uint8;
typedef unsigned short uint16;
typedef unsigned int   uint32;
```

the fixed-width primitive types -- 8/16/32-bit ints, 32/64-bit floats, byte, boolean.

boolean holds TRUE (1) or FALSE (0); byte is an alias for uint8.

### `int8`, `int16`, `int32`

```c
typedef signed char  int8;
typedef signed short int16;
typedef signed int   int32;
```

### `real32`, `real64`

```c
typedef float  real32;
typedef double real64;
```

### `byte`

```c
typedef uint8 byte;
```

### `boolean`

```c
typedef unsigned char boolean;
```

## PLATFORM SUPPORT

terminate when an unavailable platform-dependent operation is reached.

Keeping the failure at the call site lets the rest of Nexus compile while
a new port is developed. The operation string should identify the missing
implementation; the macro supplies the source location.

### `NEXUS_PLATFORM_UNSUPPORTED_RAISE`

```c
#define NEXUS_PLATFORM_UNSUPPORTED_RAISE(operation) _nexus_platform_unsupported_raise(operation, __FILE__, (uint32)__LINE__)
```

### `NEXUS_THREAD_LOCAL`

```c
#define NEXUS_THREAD_LOCAL __declspec(thread)
```

one object per OS thread, without a managed NexusThread.

storage isolation only -- it does not make shared objects atomic and runs no per-thread destructors.

### `NEXUS_MAYBE_UNUSED`

```c
#define NEXUS_MAYBE_UNUSED __attribute__((unused))
```

mark a header-defined definition a translation unit need not call.

For a variable, a parameter or a function of one source file that is not used
in every build. A function defined in a header takes NEXUS_INLINE.

### `NEXUS_INLINE`

```c
#define NEXUS_INLINE __inline__ __attribute__((unused))
```

mark a static function defined in a header, so that a translation unit which does not call it does not compile it.

Written after static: static NEXUS_INLINE int32 f(void). At -O0 a plain static
function is compiled by every translation unit that includes it, called or
not. Stands in for NEXUS_MAYBE_UNUSED on functions, whose warning it silences
too; variables and parameters take that one, since they cannot be inline.

### `NEXUS_FORCE_INLINE`

```c
#define NEXUS_FORCE_INLINE __forceinline
```

inline a static function at every call site, overriding the compiler's size heuristics.

Written after static: static NEXUS_FORCE_INLINE int32 f(void). Reserve it for
hot paths where a measurement shows the compiler's own choice is slower.
Expands to nothing on other compilers, so correctness must not depend on it.

### `NEXUS_NODISCARD`

```c
#define NEXUS_NODISCARD __attribute__((warn_unused_result))
```

mark a function's return value as one the caller must not silently discard.

Predates (and stands in for) C23's \[\[nodiscard\]\], which isn't available under the C89 target.

### `int64`, `uint64`

```c
typedef signed __int64   int64;
typedef unsigned __int64 uint64;
```

fixed-width 64-bit integers (compiler extensions; Dependable C).

Always exactly 64 bits wide, independent of CPU word size. Used for
nanosecond durations, epoch arithmetic, and the uint64 / int64 primitives.

### `NEXUS_ARCHITECTURE_BITS_NATIVE`

```c
#define NEXUS_ARCHITECTURE_BITS_NATIVE 64
```

architecture word width (pointer size) -- distinguishes 32-bit from 64-bit address spaces.

Used when behavior must follow allocatable object size rather than fixed
64-bit width. NEXUS_ARCHITECTURE_BITS_NATIVE is the detected host width;
NEXUS_ARCHITECTURE_BITS is the effective width (may be forced to 32);
NEXUS_ARCHITECTURE_FORCED_32_BIT is TRUE when NEXUS_FORCE_32_BIT is active.
Define NEXUS_FORCE_32_BIT before including this header to simulate a 32-bit
address space on a 64-bit host (uint_large / int_large become 32-bit;
timestamp / int64 / uint64 are unchanged).

### `NEXUS_ARCHITECTURE_BITS`, `NEXUS_ARCHITECTURE_FORCED_32_BIT`

```c
#define NEXUS_ARCHITECTURE_BITS          32
#define NEXUS_ARCHITECTURE_FORCED_32_BIT TRUE
```

### `NEXUS_ARCHITECTURE_IS_32_BIT`, `NEXUS_ARCHITECTURE_IS_64_BIT`

```c
#define NEXUS_ARCHITECTURE_IS_32_BIT (NEXUS_ARCHITECTURE_BITS == 32)
#define NEXUS_ARCHITECTURE_IS_64_BIT (NEXUS_ARCHITECTURE_BITS == 64)
```

### `int_large`, `uint_large`

```c
typedef int64  int_large;
typedef uint64 uint_large;
```

native word-sized integers -- counts, lengths, indices, buffer sizes.

Must fit any single allocatable object on this architecture. On 32-bit
builds this is 32 bits even when the compiler also provides fixed-width
64-bit types.

### `NEXUS_SIZEOF_POINTER`, `NEXUS_EFFECTIVE_POINTER_SIZE_BYTES`

```c
#define NEXUS_SIZEOF_POINTER               ((uint_large)sizeof(void *)) /* Actual pointer size independent of simulated configuration. */
#define NEXUS_EFFECTIVE_POINTER_SIZE_BYTES ((uint_large)(NEXUS_ARCHITECTURE_BITS / 8)) /* Simulated pointer size. */
```

### `timestamp`

```c
typedef uint64 timestamp;
```

absolute time as unsigned nanoseconds since an epoch.

uint64 on all targets so epoch math is full-range on 32-bit and 64-bit
CPUs -- uint_large is not used because address width does not limit time
span.

### `uint128`

```c
typedef struct uint128 {
  uint64 lo;
  uint64 hi;
} uint128;
```

a 128-bit unsigned integer stored as two 64-bit words.

lo is the least significant 64 bits, hi the most significant; arithmetic wraps modulo 2^128.

### `nexus_uint128_make`, `nexus_uint128_zero`

```c
extern uint128 nexus_uint128_make(uint64 lo, uint64 hi);
extern uint128 nexus_uint128_zero(void);
```

construct a 128-bit value from low and high words; a zero value.

### `nexus_uint128_add`, `nexus_uint128_xor`, `nexus_uint128_mul`

```c
extern uint128 nexus_uint128_add(uint128 left, uint128 right);
extern uint128 nexus_uint128_xor(uint128 left, uint128 right);
extern uint128 nexus_uint128_mul(uint128 left, uint128 right);
```

128-bit arithmetic, all modulo 2^128.

add is left + right, mul is left \* right, xor is the bitwise exclusive OR.

### `nexus_uint128_shift_right`

```c
extern uint128 nexus_uint128_shift_right(uint128 value, uint32 shift);
```

logical right shift by shift bits; shifts of 128 or more return zero.

### `nexus_uint128_fold_to_uint64`

```c
extern uint64 nexus_uint128_fold_to_uint64(uint128 value);
```

fold a 128-bit value to 64 bits via hi ^ lo.

### `nexus_uint128_bytes_little_endian_write`, `nexus_uint128_bytes_little_endian_read`, `nexus_uint128_bytes_big_endian_write`, `nexus_uint128_bytes_big_endian_read`

```c
extern void    nexus_uint128_bytes_little_endian_write(uint128 value, byte out_bytes[16]);
extern uint128 nexus_uint128_bytes_little_endian_read(const byte in_bytes[16]);
extern void    nexus_uint128_bytes_big_endian_write(uint128 value, byte out_bytes[16]);
extern uint128 nexus_uint128_bytes_big_endian_read(const byte in_bytes[16]);
```

serialize / deserialize a uint128 to and from 16 bytes in the named order.

### `nexus_uint128_compare`

```c
static NEXUS_INLINE boolean nexus_uint128_compare(uint128 value_a, uint128 value_b);
```

### `nexus_int64_magnitude`

Summary: nexus_int64_magnitude gives the size of a value without its sign, INT64_MIN_VAL's included.

```c
static NEXUS_MAYBE_UNUSED uint64 nexus_int64_magnitude(int64 value);
```

### `NexusInt128`

```c
typedef struct NexusInt128 {
  uint64 lo; /* least significant 64 bits of the two's complement value */
  uint64 hi; /* most significant 64 bits; the top bit is the sign */
} NexusInt128;
```

a signed 128-bit integer stored as two's complement in two 64-bit words.

The range is -2^127 through 2^127 - 1. lo is the least significant 64 bits,
hi the most significant, and the top bit of hi is the sign. Unlike uint128,
nothing wraps: every nexus_int128 operation whose exact result lies outside
the range reports failure and leaves its output untouched, so a caller that
needs exact arithmetic can treat a failure as "not representable".

### `NEXUS_INT128_TEXT_CAPACITY`

```c
#define NEXUS_INT128_TEXT_CAPACITY 41U
```

bytes that hold any NexusInt128 as text in base 10 or base 16, with its NUL.

base 10 needs up to 40 characters ("-170141183460469231731687303715884105728").

### `nexus_int128_make`, `nexus_int128_from_int64`, `nexus_int128_from_uint64`

```c
extern NexusInt128 nexus_int128_make(uint64 lo, uint64 hi);
extern NexusInt128 nexus_int128_from_int64(int64 value);
extern NexusInt128 nexus_int128_from_uint64(uint64 value);
```

construct a value from its two's complement words, or from a 64-bit integer.

from_int64 sign-extends; from_uint64 zero-extends. Neither can fail.

### `nexus_int128_to_int64`, `nexus_int128_to_uint64`

```c
extern NEXUS_NODISCARD boolean nexus_int128_to_int64(NexusInt128 value, int64 *out_value);
extern NEXUS_NODISCARD boolean nexus_int128_to_uint64(NexusInt128 value, uint64 *out_value);
```

convert to a 64-bit integer when the value fits it exactly.

**Params:**

- `out_value` out; written only on success

**Returns:** TRUE when value is within the target type's range, otherwise FALSE.

**Errors:** a NULL out_value is a programmer error (asserts).

### `nexus_int128_add`, `nexus_int128_subtract`, `nexus_int128_multiply`, `nexus_int128_negate`

```c
extern NEXUS_NODISCARD boolean nexus_int128_add(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result);
extern NEXUS_NODISCARD boolean nexus_int128_subtract(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result);
extern NEXUS_NODISCARD boolean nexus_int128_multiply(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result);
extern NEXUS_NODISCARD boolean nexus_int128_negate(NexusInt128 value, NexusInt128 *out_result);
```

exact add, subtract, multiply and negate.

**Params:**

- `out_result` out; written only on success

**Returns:** TRUE with the exact result, FALSE when it lies outside the range.

**Errors:**

a NULL out_result is a programmer error (asserts). Negating -2^127 is
the one failing negation.

### `nexus_int128_divide_modulo`, `nexus_int128_divide`, `nexus_int128_modulo`

```c
extern NEXUS_NODISCARD boolean nexus_int128_divide_modulo(NexusInt128 left, NexusInt128 right, NexusInt128 *out_quotient, NexusInt128 *out_remainder);
extern NEXUS_NODISCARD boolean nexus_int128_divide(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result);
extern NEXUS_NODISCARD boolean nexus_int128_modulo(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result);
```

exact division and remainder, truncating toward zero as C does.

The quotient is rounded toward zero and the remainder takes the sign of the
dividend, so left == quotient \* right + remainder. divide_modulo computes both;
divide and modulo return one of them.

**Params:**

- `out_quotient, out_remainder, out_result` out; written only on success

**Returns:**

FALSE when right is zero, and for divide and divide_modulo when the quotient
is not representable (-2^127 / -1). modulo of -2^127 by -1 is the exact
remainder zero and succeeds.

**Errors:** a NULL out parameter is a programmer error (asserts).

**Complexity:** O(1); at most 64 shift-and-subtract steps when right needs more than 64 bits.

### `nexus_int128_shift_left`, `nexus_int128_shift_right`

```c
extern NEXUS_NODISCARD boolean nexus_int128_shift_left(NexusInt128 value, uint32 shift, NexusInt128 *out_result);
extern NEXUS_NODISCARD boolean nexus_int128_shift_right(NexusInt128 value, uint32 shift, NexusInt128 *out_result);
```

shift by a bit count from 0 to 127.

shift_left multiplies by 2^shift exactly and fails when the product leaves the
range. shift_right is arithmetic: it divides by 2^shift rounding toward
negative infinity, so -1 >> n is -1.

**Returns:** FALSE for a shift of 128 or more, and for shift_left when the product is not representable.

**Errors:** a NULL out_result is a programmer error (asserts).

### `nexus_int128_and`, `nexus_int128_or`, `nexus_int128_xor`

```c
extern NexusInt128 nexus_int128_and(NexusInt128 left, NexusInt128 right);
extern NexusInt128 nexus_int128_or(NexusInt128 left, NexusInt128 right);
extern NexusInt128 nexus_int128_xor(NexusInt128 left, NexusInt128 right);
```

bitwise and, or and exclusive or over the 128-bit two's complement patterns.

always representable, so these cannot fail.

### `nexus_int128_compare`

```c
extern int32 nexus_int128_compare(NexusInt128 left, NexusInt128 right);
```

signed three-way comparison.

**Returns:** \-1 when left is less than right, 0 when equal, 1 when greater.

### `nexus_int128_parse`

```c
extern NEXUS_NODISCARD boolean nexus_int128_parse(const char *text, uint_large length, uint32 base, NexusInt128 *out_value);
```

parse text in base 10 or 16 into an exact value.

Accepts an optional leading '-' or '+' followed by at least one digit. Base
16 digits are 0-9 and a-f in either case; there is no "0x" prefix. Anything
else, including spaces, separators, a prefix, an embedded NUL or an empty
digit sequence, fails, as does a value outside the range. Leading zeros are
allowed and unbounded.

**Params:**

- `text` borrowed, length bytes, not required to be NUL terminated
- `out_value` out; written only on success

**Returns:** TRUE on success, FALSE for malformed text or an unrepresentable value.

**Errors:**

a NULL text with a nonzero length, a NULL out_value, or a base other
than 10 or 16 is a programmer error (asserts).

**Complexity:** O(length).

### `nexus_int128_write`

```c
extern NEXUS_NODISCARD boolean nexus_int128_write(NexusInt128 value, uint32 base, char *out_text, uint_large capacity, uint_large *out_length);
```

write a value as NUL-terminated text in base 10 or 16.

Negative values start with '-'; base 16 uses lower-case digits and no prefix.
The text is the shortest that reads back through nexus_int128_parse.

**Params:**

- `out_text` caller-owned; capacity bytes; written only on success
- `out_length` out, may be NULL; the text length without the NUL

**Returns:** TRUE on success, FALSE when capacity is too small; NEXUS_INT128_TEXT_CAPACITY always suffices.

**Errors:** a NULL out_text or a base other than 10 or 16 is a programmer error (asserts).

### `NEXUS_FLOAT_DOUBLE_PRECISION`

```c
#define NEXUS_FLOAT_DOUBLE_PRECISION                                                                                                               \
    TRUE /* if NEXUS_FLOAT_DOUBLE_PRECISION is turned on, the type "f_real" is defined as double otherwise it will be defined as                     \
    float. This is very useful if you want to write an application that can be compiled to use either 32 or 64 bit                                   \
    floating point math.                                                                                                                             \
    */
```

### `f_real`

```c
typedef double f_real;
```

### `INT8_MAX_VAL`, `INT8_MIN_VAL`, `UINT8_MAX_VAL`

```c
#define INT8_MAX_VAL  SCHAR_MAX
#define INT8_MIN_VAL  SCHAR_MIN
#define UINT8_MAX_VAL UCHAR_MAX
```

### `INT16_MAX_VAL`, `INT16_MIN_VAL`, `UINT16_MAX_VAL`

```c
#define INT16_MAX_VAL  SHRT_MAX
#define INT16_MIN_VAL  SHRT_MIN
#define UINT16_MAX_VAL USHRT_MAX
```

### `INT32_MAX_VAL`, `INT32_MIN_VAL`, `UINT32_MAX_VAL`

```c
#define INT32_MAX_VAL  INT_MAX
#define INT32_MIN_VAL  INT_MIN
#define UINT32_MAX_VAL UINT_MAX
```

### `INT64_MAX_VAL`, `INT64_MIN_VAL`, `UINT64_MAX_VAL`

64-bit bounds (available on all supported targets).

```c
#define INT64_MAX_VAL  _I64_MAX
#define INT64_MIN_VAL  _I64_MIN
#define UINT64_MAX_VAL _UI64_MAX
```

### `nexus_int64_add`

Summary: nexus_int64_add adds into out_sum; FALSE, leaving it alone, for a sum outside int64.

```c
static NEXUS_INLINE boolean nexus_int64_add(int64 left, int64 right, int64 *out_sum);
```

### `TIMESTAMP_MAX_VAL`

```c
#define TIMESTAMP_MAX_VAL UINT64_MAX_VAL
```

### `UINT_LARGE_MAX_VAL`, `INT_LARGE_MAX_VAL`, `INT_LARGE_MIN_VAL`

```c
#define UINT_LARGE_MAX_VAL UINT64_MAX_VAL
#define INT_LARGE_MAX_VAL  INT64_MAX_VAL
#define INT_LARGE_MIN_VAL  INT64_MIN_VAL
```

### `REAL32_MAX_VAL`, `REAL32_MIN_VAL`, `REAL32_EPSILON`

```c
#define REAL32_MAX_VAL FLT_MAX
#define REAL32_MIN_VAL FLT_MIN
#define REAL32_EPSILON FLT_EPSILON
```

### `REAL64_MAX_VAL`, `REAL64_MIN_VAL`, `REAL64_EPSILON`

```c
#define REAL64_MAX_VAL DBL_MAX
#define REAL64_MIN_VAL DBL_MIN
#define REAL64_EPSILON DBL_EPSILON
```

### `F_REAL_MAX`, `F_REAL_MIN`, `F_REAL_EPSILON`

```c
#define F_REAL_MAX     REAL64_MAX_VAL
#define F_REAL_MIN     REAL64_MIN_VAL
#define F_REAL_EPSILON REAL64_EPSILON
```

## CORE MEMORY/TYPE HELPERS

### `NEXUS_MEMORY_BYTE_SIZE`, `NEXUS_MEMORY_KILOBYTE_SIZE`, `NEXUS_MEMORY_MEGABYTE_SIZE`, `NEXUS_MEMORY_GIGABYTE_SIZE`

```c
#define NEXUS_MEMORY_BYTE_SIZE     ((uint64)1U)
#define NEXUS_MEMORY_KILOBYTE_SIZE (NEXUS_MEMORY_BYTE_SIZE * 1024)
#define NEXUS_MEMORY_MEGABYTE_SIZE (NEXUS_MEMORY_KILOBYTE_SIZE * 1024)
#define NEXUS_MEMORY_GIGABYTE_SIZE (NEXUS_MEMORY_MEGABYTE_SIZE * 1024)
```

the unit constants, unsigned 64-bit. A cast, not a ULL suffix, which C89 does not have; so none of them can be used in #if.

### `NEXUS_SIZEOF`, `NEXUS_OFFSETOF`, `NEXUS_ARRAY_SIZE_BYTES`, `NEXUS_ARRAY_SIZE_ELEMENTS` and 1 more

```c
#define NEXUS_SIZEOF(type)                             ((size_t)sizeof(type))
#define NEXUS_OFFSETOF(type, field)                    ((size_t)offsetof(type, field))
#define NEXUS_ARRAY_SIZE_BYTES(array)                  (NEXUS_SIZEOF(array))
#define NEXUS_ARRAY_SIZE_ELEMENTS(array)               ((uint64)NEXUS_SIZEOF(array) / (uint64)NEXUS_SIZEOF((array)[0]))
#define NEXUS_MEMORY_OFFSET(base_pointer, byte_offset) ((void *)((byte *)(base_pointer) + (size_t)(byte_offset)))
```

### `NEXUS_SIZEOF_OR_ZERO`

```c
#define NEXUS_SIZEOF_OR_ZERO(type) (NexusSizeofOrZero_<type>::value)
```

sizeof(type), or zero when type is void, which sizeof does not accept. A constant expression.

for macros that are handed any type, such as a function's return type. GCC, Clang and C++ only.

### `NEXUS_ALIGNOF`

```c
#define NEXUS_ALIGNOF(type) ...
```

## INDEX FLATTENING

### `NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR`

```c
#define NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR(x, y, width) ((uint_large)(x) + ((uint_large)(width) * (uint_large)(y)))
```

NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR maps (x, y) to a flat element index.

Uses x-fastest row-major order, matching array\[y\]\[x\]: x + width \* y.
All arguments are evaluated once, in unspecified order, and converted to
uint_large before arithmetic. Constant arguments give a constant expression.

**Params:**

- `x/y` zero-based coordinates within the caller's array extents
- `width` positive number of elements along x

**Returns:** a uint_large element index, not a byte offset.

**Errors:**

unchecked; arguments must be nonnegative integers representable as
uint_large, coordinates must be in bounds, and the index must fit uint_large.

**Complexity:** O(1) time; no allocation or function calls.

**Example:**

```c
pixels[NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR(x, y, width)]
```

### `NEXUS_INDEX_FLATTEN_3D_ROW_MAJOR`

```c
#define NEXUS_INDEX_FLATTEN_3D_ROW_MAJOR(x, y, z, width, height) ...
```

NEXUS_INDEX_FLATTEN_3D_ROW_MAJOR maps (x, y, z) to a flat element index.

x-fastest row-major order, matching volume\[z\]\[y\]\[x\].
Argument evaluation, conversions, and unchecked bounds follow the 2D macro.

**Params:**

- `width` positive number of elements along x
- `height` positive number of elements along y

**Returns:** a uint_large element index, not a byte offset.

**Errors:** unchecked; coordinates and dimensions must meet the 2D contract.

**See:** NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR

### `NEXUS_INDEX_FLATTEN_4D_ROW_MAJOR`

```c
#define NEXUS_INDEX_FLATTEN_4D_ROW_MAJOR(x, y, z, w, width, height, depth) ...
```

NEXUS_INDEX_FLATTEN_4D_ROW_MAJOR maps (x, y, z, w) to a flat element index.

x-fastest row-major order, matching frames\[w\]\[z\]\[y\]\[x\].
Argument evaluation, conversions, and unchecked bounds follow the 2D macro.

**Params:**

- `width` positive number of elements along x
- `height` positive number of elements along y
- `depth` positive number of elements along z

**Returns:** a uint_large element index, not a byte offset.

**Errors:** unchecked; coordinates and dimensions must meet the 2D contract.

**See:** NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR

### `NEXUS_INDEX_FLATTEN_2D_COLUMN_MAJOR`

```c
#define NEXUS_INDEX_FLATTEN_2D_COLUMN_MAJOR(x, y, height) ((uint_large)(y) + ((uint_large)(height) * (uint_large)(x)))
```

NEXUS_INDEX_FLATTEN_2D_COLUMN_MAJOR maps (x, y) to a flat index.

Uses y-fastest column-major order for array\[y\]\[x\]: y + height \* x.
Argument evaluation, conversions, and unchecked bounds follow the row-major
macros; only the storage order and required extents differ.

**Params:**

- `height` positive number of elements along y

**Returns:** a uint_large element index, not a byte offset.

**Errors:** unchecked; coordinates and dimensions must meet the common contract.

**See:** NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR

### `NEXUS_INDEX_FLATTEN_3D_COLUMN_MAJOR`

```c
#define NEXUS_INDEX_FLATTEN_3D_COLUMN_MAJOR(x, y, z, height, depth) ...
```

NEXUS_INDEX_FLATTEN_3D_COLUMN_MAJOR maps (x, y, z) to a flat index.

Uses z-fastest column-major order for volume\[z\]\[y\]\[x\]. Argument evaluation,
conversions, and unchecked bounds follow the row-major macros.

**Params:**

- `height` positive number of elements along y
- `depth` positive number of elements along z

**Returns:** a uint_large element index, not a byte offset.

**Errors:** unchecked; coordinates and dimensions must meet the common contract.

**See:** NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR

### `NEXUS_INDEX_FLATTEN_4D_COLUMN_MAJOR`

```c
#define NEXUS_INDEX_FLATTEN_4D_COLUMN_MAJOR(x, y, z, w, height, depth, w_count) ...
```

NEXUS_INDEX_FLATTEN_4D_COLUMN_MAJOR maps (x, y, z, w) to a flat index.

Uses w-fastest column-major order for frames\[w\]\[z\]\[y\]\[x\]. Argument
evaluation, conversions, and unchecked bounds follow the row-major macros.

**Params:**

- `height` positive number of elements along y
- `depth` positive number of elements along z
- `w_count` positive number of elements along w

**Returns:** a uint_large element index, not a byte offset.

**Errors:** unchecked; coordinates and dimensions must meet the common contract.

**See:** NEXUS_INDEX_FLATTEN_2D_ROW_MAJOR

## CONTEXT / STACK FRAME

### `NEXUS_PROGRAM_CONTEXT_MAX_STACK_SIZE`

```c
#define NEXUS_PROGRAM_CONTEXT_MAX_STACK_SIZE 64
```

### `NEXUS_PROGRAM_CONTEXT_PUSH`, `NEXUS_PROGRAM_CONTEXT_POP`

```c
#define NEXUS_PROGRAM_CONTEXT_PUSH(label) ...
#define NEXUS_PROGRAM_CONTEXT_POP() ...
```

### `NexusProgramContextStackFrame`

```c
typedef struct NexusProgramContextStackFrame {
  const char *label;
  const char *file;
  uint32      line;
} NexusProgramContextStackFrame;
```

one NEXUS_PROGRAM_CONTEXT_PUSH label captured for the diagnostic call stack.

**Fields:**

- `label` the pushed label, or NULL/empty if the caller passed none
- `file` the pushing site's \_\_FILE\_\_
- `line` the pushing site's \_\_LINE\_\_

### `NexusProgramContextSnapshot`

```c
typedef struct NexusProgramContextSnapshot {
  NexusProgramContextStackFrame frames[NEXUS_PROGRAM_CONTEXT_MAX_STACK_SIZE];
  uint32                        frame_count;
} NexusProgramContextSnapshot;
```

a copyable snapshot of the calling OS thread's whole diagnostic call
stack, for a caller that itself multiplexes several logical call chains
onto one OS thread (see \_nexus_program_context_snapshot_save/\_restore).

**Fields:**

- `frames` pushed frames, innermost at frames\[frame_count - 1\]
- `frame_count` how many of frames is live

copies the calling OS thread's entire current diagnostic call stack into \*out_snapshot.

for a cooperative scheduler that runs several logical call
chains (e.g. coroutines) on one OS thread: NEXUS_PROGRAM_CONTEXT_PUSH/POP
are scoped per OS thread, so without this, one chain's suspended-but-still-
open frames would be silently overwritten by another chain's pushes on the
same thread, corrupting both traces. Save the currently-active chain's
stack before switching away from it, and restore it when switching back.

**Params:**

- `out_snapshot` out; overwritten with the current frames and frame_count

**Thread-safety:** reads only the calling thread's own diagnostic stack.

replaces the calling OS thread's entire current diagnostic call stack with \*snapshot.

**Params:**

- `snapshot` borrowed; see \_nexus_program_context_snapshot_save

**Thread-safety:** writes only the calling thread's own diagnostic stack.

## ERRORS

### `NEXUS_PROGRAM_ERROR_POOL_SLAB_SIZE`

```c
#define NEXUS_PROGRAM_ERROR_POOL_SLAB_SIZE 64
```

number of NexusError slots per pool slab, overridable before including this header.

the pool grows by whole slabs (see nexus_program_errors_pool_slabs_add) --
this constant is the slab's fixed capacity, not the pool's total capacity.

### `NEXUS_PROGRAM_ERROR_MESSAGE_MAX_SIZE`

```c
#define NEXUS_PROGRAM_ERROR_MESSAGE_MAX_SIZE 300
```

max bytes (including the terminator) a formatted NexusError message may occupy.

enforced by \_nexus_program_errors_failure_create as a programmer-error
precondition -- a format+args combination that would need more than this is a
caller bug, not a runtime condition, and is never silently truncated in
NEXUS_DEVELOPER_MODE.

### `NEXUS_PROGRAM_PANIC_ERROR_MESSAGE_MAX_SIZE`

```c
#define NEXUS_PROGRAM_PANIC_ERROR_MESSAGE_MAX_SIZE 10000
```

size of the stack buffer NEXUS_PROGRAM_PANIC_ERROR renders an error trace into.

NexusErrorCode's bit layout -- version, library, facility, category, local code.

```text
VVVV LLLLLLLLLLLLLLLLLLLL FFFFFFFFFFFFFFFFFFFF CCCCCCCC NNNNNNNNNNNN
 4           20                   20               8           12
Each field is validated at compile time where it is assembled (see
NEXUS_INTERNAL_ERROR_IDENTIFIER_VALIDATE_PACKED) rather than at read time.
```

**See:** nexus/adr/0001-nexus-error-representation.md

### `NexusErrorIdentifier`

```c
typedef uint32 NexusErrorIdentifier;
```

a library or facility's packed 4-character tag, before it is placed into a NexusErrorCode.

### `NexusErrorCode`

```c
typedef uint64 NexusErrorCode;
```

a fully assembled Nexus error code (version + library + facility + category + local code).

opaque scalar -- decode with \_nexus_program_error_code_unpack, never by
hand-shifting, since the bit layout is an implementation detail this typedef exists
to hide.

### `NexusError`

```c
typedef struct NexusError {
  const char *file;
  uint32      line;

  NexusErrorCode code;
  const char    *message;

  struct NexusError *contained_error;
} NexusError;
```

the return-value type of the whole Nexus failure-path system.

a stable pointer into pool-resident storage (\_nexus_program_errors_failure_create
and friends), never a value the caller copies around -- see nexus/adr/0001 for why. Comparing
two NexusError values for "the same failure" means comparing ->code, not comparing pointers.

**Fields:**

- `message` non-owning; NULL means "no message", not an error (see \_nexus_program_errors_failure_create)
- `contained_error` the next-older cause in the chain, or NULL at the root; never owned/freed
  by the caller, walked read-only via nexus_program_errors_error_print

**See:** nexus/adr/0001-nexus-error-representation.md

### `NEXUS_INTERNAL_ERROR_SCHEMA_VERSION`

```c
#define NEXUS_INTERNAL_ERROR_SCHEMA_VERSION 1
```

the schema version embedded in every NexusErrorCode's top 4 bits.

lets a future incompatible repacking of the layout be told apart
from today's codes at read time; not currently interpreted anywhere.

### `NEXUS_PROGRAM_ERROR_NONE`

```c
#define NEXUS_PROGRAM_ERROR_NONE ((NexusErrorCode)0)
```

the all-zero NexusErrorCode -- version 0, no library/facility/local code.

distinct from nexus_program_errors_success, which is a real, fully-formed
success value; this is only ever a sentinel for "no code at all".

### `NEXUS_INTERNAL_ERROR_IDENTIFIER_VALIDATE_UNPACKED`

```c
#define NEXUS_INTERNAL_ERROR_IDENTIFIER_VALIDATE_UNPACKED(c1, c2, c3, c4) ...
```

compile-time assert that four characters are each 'A'-'Z'; not for direct use.

folds to 0 when the check passes and fails the build (illegal bitfield
width) otherwise -- see the walkthrough in nexus/adr/0001's history for why this
idiom, not a runtime check, is used here. Used by NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE.

### `NEXUS_INTERNAL_ERROR_IDENTIFIER_VALIDATE_PACKED`

```c
#define NEXUS_INTERNAL_ERROR_IDENTIFIER_VALIDATE_PACKED(identifier, max) ...
```

compile-time assert that identifier fits in 0..max; not for direct use.

same fold-to-0-or-fail-the-build idiom as
NEXUS_INTERNAL_ERROR_IDENTIFIER_VALIDATE_UNPACKED, generalized to an arbitrary bound
so one macro serves every packed field width (library/facility/local code all
validate against 2^20-1 via this, category and local code inside NEXUS_ERROR_LOCAL
against their own narrower bounds).

### `NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE`

```c
#define NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE(c1, c2, c3, c4) ...
```

packs four A-Z characters into a 20-bit NexusErrorIdentifier; shared by the library/facility macros below.

each character is reduced to a 0-25 code (c - 'A') and placed at a fixed
5-bit slot (c1 highest, c4 lowest) so the four letters read back in the same order
they were written in. Out-of-range characters fail to compile rather than silently
corrupting a neighboring slot. See NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE /
NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE for the public entry points.

### `NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE`

```c
#define NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE(c1, c2, c3, c4) NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE((c1), (c2), (c3), (c4))
```

mints a library's 4-character identifier, e.g. NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE('N','E','X','S').

one call per library, usually bound to a NEXUS_ERROR_LIBRARY_IDENTIFIER-style
constant near the top of that library's header. Each argument must be a compile-time
'A'-'Z' character literal -- see NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE for the packing.

### `NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE`

```c
#define NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE(c1, c2, c3, c4) NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE((c1), (c2), (c3), (c4))
```

mints a facility's 4-character identifier; same packing and constraints as
NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE, one call per facility a library defines.

### `NEXUS_ERROR_LOCAL`

```c
#define NEXUS_ERROR_LOCAL(category, code) ...
```

packs a category (0-255) and a local code (0-4095) into one 20-bit local identity.

used as an enumerator's value inside a NEXUS_ERROR_FACILITY_DEFINE list so
category and code are stated exactly once, at the point an error is named, rather than
again wherever its global NexusErrorCode gets assembled. Out-of-range category or code
fails to compile rather than silently corrupting the other field.

**Params:**

- `category` 0-255; a coarser grouping within one facility (see e.g. NexusProgramAssertionErrorCategory)
- `code` 0-4095; the specific error within that category

### `NEXUS_PROGRAM_ERROR_CODE_MAKE`

```c
#define NEXUS_PROGRAM_ERROR_CODE_MAKE(library, facility, local) ...
```

assembles a full 64-bit NexusErrorCode from a library, a facility, and a local identity.

local is expected to already be a NEXUS_ERROR_LOCAL(category, code) value (or an
enumerator whose value is one) -- category and code are never passed separately here, so
they are never restated a second time beyond where NEXUS_ERROR_LOCAL first combined them.
See the layout comment above NexusErrorCode's typedef for where each argument lands.

**Params:**

- `library` a NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE value
- `facility` a NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE value
- `local` a NEXUS_ERROR_LOCAL(category, code) value

### `NexusInternalUnpackedErrorCode`

```c
typedef struct NexusInternalUnpackedErrorCode {
  char   library[4];
  char   facility[4];
  uint8  category;
  uint16 local_code;
} NexusInternalUnpackedErrorCode;
```

a NexusErrorCode's fields, decoded back to human-readable form by \_nexus_program_error_code_unpack.

**Fields:**

- `library, facility` exactly 4 characters, NOT nul-terminated -- print with "%.4s", never "%s"

decodes a NexusErrorCode into its library/facility/category/local code fields.

the inverse of NEXUS_PROGRAM_ERROR_CODE_MAKE + NEXUS_INTERNAL_ERROR_IDENTIFIER_CREATE --
every shift here is "bits below the field, from bit 0" (identical to the shift used to pack
it, just applied right instead of left), never "bits above"; see nexus/adr/0001's history for
the worked-through reasoning if this needs re-deriving later.

**Params:**

- `unpacked` out-parameter; fully overwritten, no fields read on entry

### `NEXUS_PROGRAM_ERROR_SUCCESS`

```c
#define NEXUS_PROGRAM_ERROR_SUCCESS() (&nexus_program_errors_success)
```

the canonical "no failure" NexusError -- a real, fully-formed success value, not NULL.

check for success/failure by comparing ->code (or via
nexus_program_errors_is_error), never by comparing pointers against this macro's expansion.

### `NEXUS_PROGRAM_ERROR_FAILURE`

```c
#define NEXUS_PROGRAM_ERROR_FAILURE(code, ...) _nexus_program_errors_failure_create((code), __FILE__, __LINE__, __VA_ARGS__)
```

constructs a NexusError, supplying \_\_FILE\_\_/\_\_LINE\_\_ automatically -- the only public entry point for \_nexus_program_errors_failure_create.

everything after code is the message: a printf-style format string (or NULL for
no message) followed by its arguments. The format belongs to the variadic part, so a call
with no arguments still passes one, and no comma-elision extension is needed. Variadic
macros themselves are a C99 feature, a deliberate exception to the C89 target accepted
because every mainstream compiler supports them. The same applies to every variadic macro
in the PANICS and ASSERTIONS sections below. Those sections also forward a received va_list
through a second function call without va_copy in one place
(\_nexus_program_assert_or_error's pool-capacity retry), which C99 7.15p3 allows because no
function has walked the list with va_arg by then (see its own Description).

**See:** \_nexus_program_errors_failure_create for the full contract (Params/Returns/Ownership/Errors/Thread-safety)

### `NEXUS_ERROR_LIBRARY_IDENTIFIER`

```c
#define NEXUS_ERROR_LIBRARY_IDENTIFIER NEXUS_PROGRAM_ERROR_LIBRARY_IDENTIFIER_CREATE('N', 'E', 'X', 'S')
```

Nexus's own library identifier ('NEXS'), used by every facility this header defines.

### `NEXUS_ERROR_X_AS_LOCAL`

```c
#define NEXUS_ERROR_X_AS_LOCAL(name, category, code, library, facility) name = NEXUS_ERROR_LOCAL((category), (code)),
```

internal -- the X-macro callback NEXUS_ERROR_FACILITY_DEFINE passes to expand a facility's error list into its local enum. Not invoked directly.

### `NEXUS_ERROR_X_AS_GLOBAL`

```c
#define NEXUS_ERROR_X_AS_GLOBAL(name, category, code, library, facility) ...
```

internal -- the X-macro callback NEXUS_ERROR_FACILITY_DEFINE passes to expand a facility's error list into its GLOBAL\_\* constants. Not invoked directly.

### `NEXUS_ERROR_FACILITY_DEFINE`

```c
#define NEXUS_ERROR_FACILITY_DEFINE(EnumName, library, facility, list_macro) ...
```

defines one facility's whole error surface -- a local enum plus matching global codes -- from a single list.

list_macro must have the shape "#define MY_LIST(X, library, facility) X(name,
category, code, library, facility) ...", one X(...) row per error; this macro expands
that same list twice, once into EnumName's enumerators (via NEXUS_ERROR_X_AS_LOCAL) and
once into a "static const NexusErrorCode GLOBAL_name = ..." per error (via
NEXUS_ERROR_X_AS_GLOBAL) -- category and code are stated once, in the list, never restated.
A client library follows the same pattern with its own list_macro, library, and facility.

**Params:**

- `EnumName` the generated local-identity enum's tag and typedef name
- `list_macro` see Description -- see NEXUS_ERROR_ERROR_LIST below for a worked example

**See:** NEXUS_ERROR_ERROR_LIST (below), NexusProgramAssertionError's NEXUS_ASSERTION_ERROR_LIST

**Example:**

```c
#define MY_ERROR_LIST(X, library, facility) \
  X(MY_ERROR_TIMEOUT, MY_CATEGORY_IO, 1, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(MyError, MY_LIBRARY_IDENTIFIER, MY_FACILITY_IDENTIFIER, MY_ERROR_LIST)
-- generates enum MyError { MY_ERROR_TIMEOUT = ... }; and
   static const NexusErrorCode GLOBAL_MY_ERROR_TIMEOUT = ...;
```

### `nexus_program_errors_pool_slabs_get`

```c
extern uint64 nexus_program_errors_pool_slabs_get(void);
```

current total capacity (in NexusError slots, across every slab) of the error pool.

### `nexus_program_errors_pool_slabs_add`

```c
extern void nexus_program_errors_pool_slabs_add(uint64 slabs);
```

grows the error pool by \`slabs\` more slabs, appended after whatever's already linked.

existing slabs are never moved, resized, or invalidated by this call -- pointers
returned by \_nexus_program_errors_failure_create before a grow stay valid after it. Growth
is entirely caller-triggered; nothing in this header grows the pool automatically beyond
its compile-time initial slab.

**Errors:**

NEXUS_PROGRAM_PANIC (not a NexusError) if the underlying allocation fails -- out of
memory while growing the pool is treated as unrecoverable, deliberately never routed
through the error system whose own storage it would be growing (see nexus/adr/0001).

**Thread-safety:**

pool metadata is serialized when NEXUS_THREAD_SAFE is enabled;
otherwise callers must serialize pool operations.

### `nexus_program_errors_pool_reset`

```c
extern void nexus_program_errors_pool_reset(void);
```

marks every slab's slots as free again and rewinds the fill cursor to the first slab.

does not shrink the pool (slabs stay allocated) and does not zero slot contents --
only safe to call once nothing still holds a NexusError pointer from before the reset, since
the next \_nexus_program_errors_failure_create call may hand out and overwrite that same slot.

**Errors:** a retained pool hold is a programmer error and asserts in all builds.

**Thread-safety:**

serialized when NEXUS_THREAD_SAFE is enabled. A reset still
requires exclusive ownership of all unheld error-pointer lifetimes.

### `nexus_program_errors_pool_hold`

```c
extern void nexus_program_errors_pool_hold(void);
```

prevents pool reset while an asynchronous owner may retain errors.

holds are reference-counted and may be released on another thread.

**Ownership:** each hold requires one matching nexus_program_errors_pool_release.

**Errors:** hold-count overflow asserts in all builds.

**Thread-safety:** serialized when NEXUS_THREAD_SAFE is enabled.

### `nexus_program_errors_pool_release`

```c
extern void nexus_program_errors_pool_release(void);
```

releases one reset-prevention hold on the error pool.

**Ownership:** consumes one hold; does not release or invalidate any error pointer.

**Errors:** releasing without a hold asserts in all builds.

**Thread-safety:** serialized when NEXUS_THREAD_SAFE is enabled.

### `nexus_program_errors_pool_try_reset`

```c
extern boolean nexus_program_errors_pool_try_reset(void);
```

resets pool storage only when no reset-prevention holds remain.

**Returns:** TRUE after resetting, FALSE without mutation when any hold remains.

**Ownership:** a successful reset invalidates all previously pooled error pointers.

**Thread-safety:**

serialized when NEXUS_THREAD_SAFE is enabled; the caller must
still ensure no unheld error pointer is in use.

### `NEXUS_ERROR_ERROR_FACILITY`

```c
#define NEXUS_ERROR_ERROR_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('E', 'R', 'R', 'O')
```

the facility identifier for errors the error subsystem itself raises (see NexusProgramErrorError below).

### `NexusProgramErrorErrorCategory`

```c
typedef enum NexusProgramErrorErrorCategory {
  NPEEC_GENERIC,
  NPEEC_ERROR_POOL,

  NPEEC_COUNT
} NexusProgramErrorErrorCategory;
```

categories within NexusProgramErrorError -- NPEEC_GENERIC for the forward marker, NPEEC_ERROR_POOL for pool-exhaustion errors.

### `NEXUS_ERROR_ERROR_LIST`

```c
#define NEXUS_ERROR_ERROR_LIST(X, library, facility)                                                                                                 \
  X(NEXUS_ERROR_SUCCESS, NPEEC_GENERIC, 1, library, facility)                                                                                        \
  X(NEXUS_ERROR_FORWARD, NPEEC_GENERIC, 2, library, facility)                                                                                        \
  X(NEXUS_ERROR_POOL_CAPACITY_REACHED, NPEEC_ERROR_POOL, 1, library, facility)
```

the error subsystem's own error list, defining NexusProgramErrorError via NEXUS_ERROR_FACILITY_DEFINE below.

### `NexusProgramErrorError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusProgramErrorError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_ERROR_FACILITY, NEXUS_ERROR_ERROR_LIST)
```

### `nexus_program_errors_success`

```c
extern NexusError nexus_program_errors_success;
```

the statically-allocated "no failure" sentinel -- see NEXUS_PROGRAM_ERROR_SUCCESS().

not part of the dynamic pool; always valid, never invalidated by
nexus_program_errors_pool_reset.

### `nexus_program_errors_pool_capacity_reached`

```c
extern NexusError nexus_program_errors_pool_capacity_reached;
```

the statically-allocated sentinel \_nexus_program_errors_failure_create returns when the pool is exhausted with nowhere left to grow.

not part of the dynamic pool, for the same reason nexus_program_errors_success
isn't -- an error reporting "the pool is full" cannot itself depend on there being a free
pool slot.

constructs a NexusError from a code and an optional printf-style format+args, allocating from the shared pool.

the message is rendered immediately (eagerly), not deferred to report time --
a deliberate simplicity-over-raw-speed call while the pool is new; see nexus/adr/0001's
history for the measured cost of the deferred alternative if this ever needs revisiting.
format is genuinely optional: NULL means "no message" and skips formatting entirely,
rather than being treated as a caller error.

**Params:**

- `format` nullable -- NULL means no message; otherwise a printf-style format string, variadic
  args following it exactly as with stbsp_vsnprintf

**Returns:** (see Errors) a pointer into pool-resident storage, or nexus_program_errors_pool_capacity_reached

**Ownership:**

the returned pointer refers to pool storage the caller never frees; it stays valid
until nexus_program_errors_pool_reset is called, not tied to this call's own stack frame.

**Errors:**

```text
NEXUS_PROGRAM_PRECONDITION: format's rendered length must be under
  NEXUS_PROGRAM_ERROR_MESSAGE_MAX_SIZE -- a message that would need truncating is a
  programmer error (wrong format string / max size too small), not a runtime condition.
Returns nexus_program_errors_pool_capacity_reached (not an assert) when every slab is full
  and none is linked to grow into -- see nexus_program_errors_pool_slabs_add.
```

**Thread-safety:**

allocation is serialized when NEXUS_THREAD_SAFE is enabled.
Retain a pool hold across asynchronous error use to exclude reset; returned
chains must not be mutated concurrently.

the va_list-accepting core behind \_nexus_program_errors_failure_create -- exists so a caller that itself received "..." (e.g. \_nexus_program_assert_or_error) can forward it here without redeclaring the whole pool-allocation body.

same contract as \_nexus_program_errors_failure_create in every other respect.
args must come from a va_start (or va_copy) the caller still owns -- this function does not
va_end it, matching every other va_list-accepting function in the standard library.

**See:** \_nexus_program_errors_failure_create for the full contract.

### `nexus_program_errors_wrap`

```c
extern void nexus_program_errors_wrap(NexusError *current, NexusError *internal);
```

links internal as current's cause -- current.contained_error = internal.

mutates current in place through the pointer, so the link is visible to
anyone else holding the same pointer (e.g. nexus_program_errors_error_print walking it
later) -- there is no separate "commit" step.

**Ownership:**

both arguments must already be valid NexusError pointers (pool-resident or one
of the static sentinels); this call does not allocate, free, or take ownership of either.

### `NEXUS_PROGRAM_ERRORS_WRAP`

```c
#define NEXUS_PROGRAM_ERRORS_WRAP(internal, code, ...) _nexus_program_errors_wrap((internal), (code), __FILE__, __LINE__, __VA_ARGS__)
```

constructs an outer error from code and format, linking internal as its cause.

captures this call site's file and line. Evaluates each argument once,
formats immediately, and consumes one error-pool slot without growing the pool.
Uses the same variadic-macro extensions as NEXUS_PROGRAM_ERROR_FAILURE.

**Params:**

- `internal` borrowed, non-NULL cause; its existing chain is preserved
- `code` the new outer error's code
- `format` nullable printf-style format followed by matching arguments

**Returns:** a new pooled outer error, or the unchanged pool-capacity sentinel on exhaustion.

**Ownership:**

neither frees nor modifies internal. The result and any pooled cause
remain valid until nexus_program_errors_pool_reset; callers never free them.

**Errors:**

NULL internal asserts. Formatting and capacity follow
\_nexus_program_errors_failure_create's contract. On exhaustion no cause is linked.

**Thread-safety:**

follows the error pool's synchronization policy; do not reset the
pool or mutate the borrowed cause while constructing or using its chain.

**Example:**

```c
return NEXUS_PROGRAM_ERRORS_WRAP(error, code, "opening %s", path);
```

internal implementation of NEXUS_PROGRAM_ERRORS_WRAP with explicit source location.

**See:** NEXUS_PROGRAM_ERRORS_WRAP for the full contract.

internal -- creates a "forwarding" marker error wrapping forwarded; call through NEXUS_PROGRAM_ERRORS_FORWARD, not directly, so file/line are captured at the real call site.

the marker's own code is GLOBAL_NEXUS_ERROR_FORWARD, printed by
nexus_program_errors_error_print as "(forwarded)" rather than unpacked/shown as a real
library:facility error -- it exists purely to put an intermediate function's file:line
into the causal chain when that function opts in, per the caller-policy design in
nexus/adr/0001 (a bare "return error;" stays invisible in the trace; calling this doesn't).

**Errors:**

may itself return nexus_program_errors_pool_capacity_reached, exactly like
\_nexus_program_errors_failure_create (which it calls internally) -- checked before forwarded
is linked in, so a capacity-reached result never has a stale contained_error.

### `nexus_program_errors_is_error`

```c
static NEXUS_INLINE boolean nexus_program_errors_is_error(NexusError *error, NexusErrorCode code);
```

true if error->code equals code.

### `NEXUS_PROGRAM_ERRORS_FORWARD`

```c
#define NEXUS_PROGRAM_ERRORS_FORWARD(forwarded) _nexus_program_errors_forward((forwarded), __FILE__, __LINE__)
```

wraps forwarded in a forwarding marker, capturing \_\_FILE\_\_/\_\_LINE\_\_ at this call site -- see \_nexus_program_errors_forward.

### `nexus_program_errors_error_print`

```c
extern NEXUS_NODISCARD uint_large nexus_program_errors_error_print(NexusError *error, char *buffer, uint_large buffer_size);
```

renders error's whole causal chain (see NexusError.contained_error) into buffer as a Java-style "Caused by:" trace.

each line is one error, most-recent/outermost first, indented one level deeper
per cause, root cause last -- global code shown in both decimal and hex, plus the
library/facility/category/local code from \_nexus_program_error_code_unpack, except for
forwarding markers which print only their file:line. Never writes past buffer_size (a
destination of NULL is used internally once the real buffer is exhausted, matching
stbsp_vsnprintf's own documented count-only mode -- see the inline comment at this
function's definition for why a zero-capacity non-NULL pointer is avoided instead).

**Params:**

- `buffer` may receive fewer bytes than Returns reports, if buffer_size is too small
- `buffer_size` capacity of buffer, including room for the nul terminator

**Returns:**

how many bytes the full, untruncated trace would need -- compare against
buffer_size to detect truncation, the same contract as stbsp_vsnprintf's return value.

**Errors:**

NEXUS_PROGRAM_PRECONDITION: error must not be NULL.
NEXUS_PROGRAM_PRECONDITION: buffer must not be NULL.

## PANICS

logs message with a stack trace to stderr; does not abort by itself -- call through NEXUS_PROGRAM_PANIC, which aborts.

logs error's full causal chain plus a stack trace to stderr; does not abort by itself -- call through NEXUS_PROGRAM_PANIC_ERROR, which aborts.

renders via nexus_program_errors_error_print into a
NEXUS_PROGRAM_PANIC_ERROR_MESSAGE_MAX_SIZE stack buffer first -- a chain long enough to
need more than that truncates (a NEXUS_PROGRAM_PRECONDITION on the untruncated length
catches this in NEXUS_DEVELOPER_MODE).

### `NEXUS_PROGRAM_PANIC`

```c
#define NEXUS_PROGRAM_PANIC(...) ...
```

logs message and a stack trace, then aborts. Never returns.

message is a printf-style format string; trailing variadic args format into it
exactly as with NEXUS_PROGRAM_ERROR_FAILURE (see its Description for the disclosed C99
exception this relies on).

### `NEXUS_PROGRAM_PANIC_ERROR`

```c
#define NEXUS_PROGRAM_PANIC_ERROR(error) ...
```

logs error's causal chain and a stack trace, then aborts. Never returns.

the trace reads outermost/most-recent cause first, root cause last -- see
nexus_program_errors_error_print for the format.

### `NEXUS_PROGRAM_CHECK`

```c
#define NEXUS_PROGRAM_CHECK(error) ...
```

panics with an error's causal chain unless it is success. For programs and examples that
have no way to go on; a library returns the error instead.

evaluates error once.

## ASSERTIONS

### `NEXUS_ERROR_ASSERTION_FACILITY`

```c
#define NEXUS_ERROR_ASSERTION_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('A', 'S', 'R', 'T')
```

the facility identifier for assertion/precondition/postcondition/invariant violations (see NexusProgramAssertionError below).

### `NPAEC_GENERIC`

```c
typedef enum NexusProgramAssertionErrorCategory {
  NPAEC_GENERIC = 0,

  NPAEC_COUNT
} NexusProgramAssertionErrorCategory;
```

categories within NexusProgramAssertionError; currently just NPAEC_GENERIC, room for finer-grained categories later.

### `NEXUS_ASSERTION_ERROR_LIST`

```c
#define NEXUS_ASSERTION_ERROR_LIST(X, library, facility)                                                                                             \
  X(NEXUS_ASSERTION_VIOLATION, NPAEC_GENERIC, 1, library, facility)                                                                                  \
  X(NEXUS_PRECONDITION_VIOLATION, NPAEC_GENERIC, 2, library, facility)                                                                               \
  X(NEXUS_POSTCONDITION_VIOLATION, NPAEC_GENERIC, 3, library, facility)                                                                              \
  X(NEXUS_INVARIANT_VIOLATION, NPAEC_GENERIC, 4, library, facility)                                                                                  \
  X(NEXUS_PANIC_VIOLATION, NPAEC_GENERIC, 5, library, facility)
```

the assertion subsystem's error list, defining NexusProgramAssertionError via NEXUS_ERROR_FACILITY_DEFINE below.

### `NexusProgramAssertionError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusProgramAssertionError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_ASSERTION_FACILITY, NEXUS_ASSERTION_ERROR_LIST)
```

logs a violation_type + message to stderr with a stack trace; does not abort itself -- called by the NEXUS_PROGRAM_ASSERT-family macros, which do.

message is a printf-style format string; trailing variadic args format into it,
same disclosed exceptions as NEXUS_PROGRAM_ERROR_FAILURE.

### `nexus_program_diagnostic_function_set`

```c
extern void nexus_program_diagnostic_function_set(NexusProgramDiagnosticFunction *function, void *user_data);
```

installs or clears the process-wide observer notified before Nexus writes a program diagnostic to stderr.

notified for every assertion-family violation and every panic (NEXUS_PROGRAM_PANIC and
NEXUS_PROGRAM_PANIC_ERROR), whether or not a recovery point is armed. The process normally aborts
as soon as the observer returns, so an observer that hands the diagnostic to an asynchronous
consumer must also drain that consumer before returning.

**Thread-safety:** install before starting worker threads and clear only after diagnostic-producing threads have quiesced.

the va_list-accepting core behind \_nexus_program_assert -- see \_nexus_program_errors_failure_create_v for why this sibling exists.

does not call va_end on args -- same ownership contract as
\_nexus_program_errors_failure_create_v. code identifies which violation this is (see
NEXUS_ASSERTION_ERROR_LIST) -- used only if a recovery point is armed (see
nexus_program_recovery_arm) to construct the NexusError a recovered caller reads back via
nexus_program_recovery_last_error_get; otherwise unused beyond that.

### `NEXUS_DEVELOPER_MODE`

```c
#define NEXUS_DEVELOPER_MODE FALSE
```

the shared implementation behind every NEXUS_PROGRAM\_\*\_OR_ERROR macro -- report+abort in NEXUS_DEVELOPER_MODE, or construct+return a NexusError otherwise.

**Returns:**

NEXUS_PROGRAM_ERROR_SUCCESS() if condition held; otherwise a pointer from
\_nexus_program_errors_failure_create_v (see its own Errors/Ownership).

### `NEXUS_PROGRAM_ASSERT`

```c
#define NEXUS_PROGRAM_ASSERT(condition, ...) ...
```

### `NEXUS_PROGRAM_PRECONDITION`

```c
#define NEXUS_PROGRAM_PRECONDITION(condition, ...) ...
```

### `NEXUS_PROGRAM_POSTCONDITION`

```c
#define NEXUS_PROGRAM_POSTCONDITION(condition, ...) ...
```

### `NEXUS_PROGRAM_INVARIANT`

```c
#define NEXUS_PROGRAM_INVARIANT(condition, ...) ...
```

### `NEXUS_PROGRAM_ASSERT_OR_ERROR`, `NEXUS_PROGRAM_ASSERT_ALWAYS`

```c
#define NEXUS_PROGRAM_ASSERT_OR_ERROR(condition, ...) ...
#define NEXUS_PROGRAM_ASSERT_ALWAYS(condition, ...) ...
```

like NEXUS_PROGRAM_ASSERT, but returns a NexusError instead of aborting outside NEXUS_DEVELOPER_MODE -- see \_nexus_program_assert_or_error.

### `NEXUS_PROGRAM_PRECONDITION_OR_ERROR`, `NEXUS_PROGRAM_PRECONDITION_ALWAYS`

```c
#define NEXUS_PROGRAM_PRECONDITION_OR_ERROR(condition, ...) ...
#define NEXUS_PROGRAM_PRECONDITION_ALWAYS(condition, ...) ...
```

like NEXUS_PROGRAM_PRECONDITION, but returns a NexusError instead of aborting outside NEXUS_DEVELOPER_MODE -- see \_nexus_program_assert_or_error.

### `NEXUS_PROGRAM_POSTCONDITION_OR_ERROR`, `NEXUS_PROGRAM_POSTCONDITION_ALWAYS`

```c
#define NEXUS_PROGRAM_POSTCONDITION_OR_ERROR(condition, ...) ...
#define NEXUS_PROGRAM_POSTCONDITION_ALWAYS(condition, ...) ...
```

like NEXUS_PROGRAM_POSTCONDITION, but returns a NexusError instead of aborting outside NEXUS_DEVELOPER_MODE -- see \_nexus_program_assert_or_error.

### `NEXUS_PROGRAM_INVARIANT_OR_ERROR`, `NEXUS_PROGRAM_INVARIANT_ALWAYS`

```c
#define NEXUS_PROGRAM_INVARIANT_OR_ERROR(condition, ...) ...
#define NEXUS_PROGRAM_INVARIANT_ALWAYS(condition, ...) ...
```

like NEXUS_PROGRAM_INVARIANT, but returns a NexusError instead of aborting outside NEXUS_DEVELOPER_MODE -- see \_nexus_program_assert_or_error.

## RECOVERY

### `nexus_program_recovery_arm`

```c
extern void nexus_program_recovery_arm(jmp_buf *recovery_point);
```

arms this thread's recovery point -- a subsequent NEXUS_PROGRAM_ASSERT/PRECONDITION/
POSTCONDITION/INVARIANT (plain or \_ALWAYS) or NEXUS_PROGRAM_PANIC/PANIC_ERROR failure, on this
thread only, longjmps to \*recovery_point instead of aborting.

```text
setjmp's saved state is only valid for the exact stack frame that calls it directly,
so this cannot be a plain "arm and setjmp for you" function -- the caller calls setjmp(*recovery_point)
itself, at its own call site. Arm only from setjmp's direct-return branch, after the recovery
point contains a valid saved environment. The intended shape:
  jmp_buf recovery_point;
  if (setjmp(recovery_point) == 0) {
    nexus_program_recovery_arm(&recovery_point);
    risky_call();               // may fail via a Nexus assertion/panic deep inside
    nexus_program_recovery_disarm();
  } else {
    nexus_program_recovery_disarm();  // idempotent; recovery also disarms before longjmp
    NexusError *error = nexus_program_recovery_last_error_get();  // what failed
  }
Thread-local, not global: a background thread this process spawns (Nexus has its own threading
module) that hits a failure while this thread has recovery armed still aborts the normal way --
a longjmp can only ever unwind within the thread that called the matching setjmp, so a
cross-thread "recovery" would be nonsensical even if attempted.
Scope: this only ever intercepts Nexus's own explicit assertion/panic checks -- an
"if (!condition)" that calls into this failure path. It cannot and does not catch a real
SIGSEGV/hardware trap from a wild pointer write, which is a signal delivered by the OS, bypassing
this mechanism (and every other piece of ordinary C control flow) entirely. A caller that needs
to survive a real crash, not just a controlled failure, still needs process-level isolation --
see nexus/adr/0004's NEXUS_PROCESS_EXIT_SIGNALED, unchanged by this mechanism.
```

**Params:**

- `recovery_point` borrowed; must remain a live stack frame (still inside its own setjmp
  call's enclosing function) for as long as recovery stays armed -- disarm before that frame
  returns.

**Errors:** a NULL recovery_point is a programmer error (asserts).

**Thread-safety:** affects only the calling thread's own recovery state.

**See:** nexus/adr/0005

### `nexus_program_recovery_disarm`

```c
extern void nexus_program_recovery_disarm(void);
```

disarms this thread's recovery point -- a subsequent assertion/panic failure aborts
again, same as if nexus_program_recovery_arm had never been called.

idempotent -- disarming when nothing is armed is a no-op, not an error, so a caller
can always safely disarm unconditionally after a guarded call resolves (see
nexus_program_recovery_arm's Description), regardless of which branch it took.

**Thread-safety:** affects only the calling thread's own recovery state.

### `nexus_program_recovery_last_error_get`

```c
extern NexusError *nexus_program_recovery_last_error_get(void);
```

the NexusError a recovered (longjmp'd-to) failure left behind -- call only from the
setjmp-nonzero branch immediately after a recovery fires.

reuses the same pool-resident NexusError machinery every other Nexus failure path
uses (see nexus_program_errors_error_print) -- not a second, parallel failure-detail channel.
Recovery disarms itself before longjmp, so the handler may retrieve and format this error
without a second Nexus failure recursively jumping into the same handler.
Reading this when no recovery has fired since the last arm is meaningless (returns whatever the
last recovery on this thread left, or NULL if none ever has) -- only call it right after a
setjmp call you armed returns nonzero.

**Ownership:**

the returned pointer is pool storage, never freed by the caller -- same ownership as
any other NexusError this codebase hands back.

**Thread-safety:** reads only the calling thread's own recovery state.

## OS ERRORS

### `NEXUS_ERROR_OS_FACILITY`

```c
#define NEXUS_ERROR_OS_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('O', 'S', 'E', 'R')
```

the facility identifier for errno-derived errors raised via NEXUS_PROGRAM_ERROR_FROM_ERRNO.

unlike NexusProgramErrorError/NexusProgramAssertionError, this facility has no
NEXUS_ERROR_FACILITY_DEFINE list -- its local code is the raw platform errno value itself
(passthrough), not a curated set of named errors, since the point is representing whatever
errno a syscall happens to set without maintaining a mapping table for it. See
\_nexus_program_errors_from_errno_create's Description for why that's gated to
NEXUS_PLATFORM_LINUX specifically rather than the broader NEXUS_PLATFORM_POSIX.

### `NexusProgramOsErrorCategory`

```c
typedef enum NexusProgramOsErrorCategory {
  NPOEC_ERRNO,

  NPOEC_COUNT
} NexusProgramOsErrorCategory;
```

NexusProgramOsError's one category -- passthrough has nothing to subdivide by, but NEXUS_ERROR_LOCAL's layout always carries a category alongside the local code.

constructs a NexusError from an already-captured errno value and an optional printf-style format+args -- the only public entry point for \_nexus_program_errors_from_errno_create.

reads errno at NEXUS_PROGRAM_ERROR_FROM_ERRNO's own expansion site, not inside this
function -- any intervening call, even one that succeeds, may overwrite errno, so nothing may
run between the failing call and that macro. The resulting message is strerror(errno_value)'s
text alone if format is NULL, or "\<rendered format>: \<strerror text>" otherwise -- format is
optional exactly as with NEXUS_PROGRAM_ERROR_FAILURE.
NEXUS_ERROR_LOCAL and NEXUS_PROGRAM_ERROR_CODE_MAKE both validate their arguments with a
bitfield-width trick that requires a compile-time constant expression -- correct for a
facility's fixed, compile-time error list, but it will not compile against a runtime int like
errno. This packs the code by hand instead, with a runtime bounds check
(NEXUS_PROGRAM_PRECONDITION_ALWAYS, not compiled away in any build) standing in for the
compile-time one -- matching nexus/adr/0001's stance that failing to represent an error
correctly is fatal, not silently truncated into a neighboring bit field.
Linux-only for now: POSIX standardizes errno's \*names\*, not their numeric values, and
Linux/macOS/BSD diverge above roughly errno 34 -- passthrough would silently bake that
divergence into a NexusErrorCode the moment Nexus targets a second POSIX platform. Gated to
NEXUS_PLATFORM_LINUX rather than NEXUS_PLATFORM_POSIX so that never happens quietly; revisit
(a real per-platform mapping, or a decoded semantic layer alongside the raw passthrough, the
way Rust's std::io::ErrorKind sits alongside its raw OS error code) if/when it's needed.

**Params:**

- `errno_value` the errno to convert -- must already be captured by the caller (see
  NEXUS_PROGRAM_ERROR_FROM_ERRNO), 0-4095
- `format` nullable -- NULL means no additional message beyond strerror's text; otherwise a
  printf-style format string, variadic args following it exactly as with
  stbsp_vsnprintf

**Returns:** (see Errors) a pointer into pool-resident storage, or nexus_program_errors_pool_capacity_reached

**Ownership:** same as \_nexus_program_errors_failure_create -- pool-resident, caller never frees.

**Errors:**

NEXUS_PROGRAM_PRECONDITION_ALWAYS: errno_value must fit in 0-4095 (every build, not compiled away).
NEXUS_PROGRAM_PRECONDITION: same message-length contract as \_nexus_program_errors_failure_create.
Returns nexus_program_errors_pool_capacity_reached (not an assert) when the pool is exhausted.

**Thread-safety:**

pool allocation and Nexus errno-text copying are serialized when
NEXUS_THREAD_SAFE is enabled. Other code must not concurrently mutate a
non-thread-safe libc strerror buffer outside Nexus.

**Platform:** NEXUS_PLATFORM_UNSUPPORTED_RAISE outside NEXUS_PLATFORM_LINUX.

### `NEXUS_PROGRAM_ERROR_FROM_ERRNO`

```c
#define NEXUS_PROGRAM_ERROR_FROM_ERRNO(...) _nexus_program_errors_from_errno_create(errno, __FILE__, __LINE__, __VA_ARGS__)
```

constructs a NexusError from the current errno, supplying \_\_FILE\_\_/\_\_LINE\_\_ automatically -- see \_nexus_program_errors_from_errno_create for the full contract.

errno is read here, at this macro's own expansion site -- see
\_nexus_program_errors_from_errno_create's Description for why that matters. Same disclosed
C99 exception as NEXUS_PROGRAM_ERROR_FAILURE (variadic macros).

## MEMORY

### `NexusFileHandle`

```c
typedef void NexusFileHandle;
```

an open file connection -- opaque; always a FILE\* underneath, cast at the boundary in
n_filesystem.c. Not exposed by default; nexus_filesystem_file_descriptor_get is the one
deliberate escape hatch, for a caller (e.g. a library wrapping a third-party API that needs a
raw descriptor, such as sharing an anonymous file's fd with another process) that genuinely
needs it.

forward-declared here, ahead of the FILESYSTEM section below where the rest of its
API lives, because nexus_memory_map (immediately following) needs it -- MEMORY comes before
FILESYSTEM in this file's ordering, and nothing about that ordering was worth disturbing for
one typedef.

### `C_POISON`

```c
#define C_POISON(identifier) C_PRAGMA_(GCC poison identifier)
```

### `NEXUS_MEMORY_PRE_PADDING_SIZE`

```c
#define NEXUS_MEMORY_PRE_PADDING_SIZE 128
```

### `NEXUS_MEMORY_POST_PADDING_SIZE`

```c
#define NEXUS_MEMORY_POST_PADDING_SIZE 128
```

### `NEXUS_MEMORY_FREE_QUARANTINE_CAPACITY_ALLOCS`

```c
#define NEXUS_MEMORY_FREE_QUARANTINE_CAPACITY_ALLOCS 1024
```

### `NEXUS_MEMORY_DEBUG_MODE`

```c
#define NEXUS_MEMORY_DEBUG_MODE FALSE
```

### `NEXUS_MEMORY_TRACING`

```c
#define NEXUS_MEMORY_TRACING FALSE
```

### `NEXUS_MEMORY_MAGIC_NUMBER`

```c
#define NEXUS_MEMORY_MAGIC_NUMBER 0xCF
```

### `NEXUS_MEMORY_INITIALIZATION`

```c
#define NEXUS_MEMORY_INITIALIZATION 0xCD
```

### `NEXUS_MEMORY_FREED`

```c
#define NEXUS_MEMORY_FREED 0xCE
```

the signature a caller-supplied memory-operation tracer must implement.

message is a printf-style format string; trailing variadic args format into it
exactly as with NEXUS_PROGRAM_ERROR_FAILURE (see its Description for the disclosed C99
exception this relies on). Called once per traced operation, after that operation has
completed -- see nexus_memory_trace_function_set.

### `nexus_memory_trace_function_set`

```c
extern void nexus_memory_trace_function_set(NexusMemoryTraceFn *function);
```

installs function as the receiver for every traced memory operation, or disables tracing.

has no effect unless NEXUS_MEMORY_TRACING is set -- outside it, none of the call
sites that would invoke the tracer are compiled in at all, independent of
NEXUS_MEMORY_DEBUG_MODE in both directions (trace without paying for guards, checksums, and
the quarantine ring, or run debug mode silently). NULL disables tracing.

**Params:**

- `function` NULL to disable tracing, or a function matching NexusMemoryTraceFn to receive it

**Thread-safety:** not thread-safe -- the stored function pointer is plain static storage with no locking.

### `nexus_memory_retention_set`

```c
extern void nexus_memory_retention_set(uint_large bytes);
```

tells the allocator to keep up to \`bytes\` of freed memory in the process and to serve blocks of up to \`bytes\` (at most 32 MiB) from its heap
rather than mapping every large block anew and unmapping it on free.

a program that builds and drops large structures over and over (a syntax tree per edit, say) otherwise pays a page fault for every page of
every structure, which on a virtual machine costs more than the work that fills them. Memory the program has freed stays mapped up to \`bytes\`
and is reused. A value of 0 restores the allocator's defaults. Applies to the glibc allocator in a build without NEXUS_MEMORY_DEBUG_MODE; elsewhere
it does nothing.

**Params:**

- `bytes` the amount of freed memory the process may hold; values above 2 GiB are treated as 2 GiB

**Errors:** none.

**Thread-safety:** call it once at start-up, before threads allocate; the allocator itself is thread-safe.

allocates size bytes, tracked and guarded in NEXUS_MEMORY_DEBUG_MODE.

in debug mode, seeds the returned region with NEXUS_MEMORY_INITIALIZATION so a
read of never-written memory is loud and recognizable rather than silently plausible.

**Params:**

- `size` must be greater than zero

**Errors:**

```text
NEXUS_PROGRAM_PRECONDITION: size must be greater than 0.
NEXUS_PROGRAM_POSTCONDITION_ALWAYS: aborts (every build, not compiled away) if the
  underlying allocator returns NULL -- this function itself never returns NULL.
```

**Thread-safety:**

debug bookkeeping is serialized when NEXUS_THREAD_SAFE is TRUE
(the default); otherwise callers must serialize memory operations. Release
allocation delegates to the platform allocator. Configure tracing callbacks
only while memory operations are quiescent; callbacks may run concurrently.

resizes the allocation at ptr to new_size, tracked and guarded in NEXUS_MEMORY_DEBUG_MODE.

never actually calls libc's realloc in debug mode -- the inline header and
guards move with the block, so it is always a fresh allocate, copy, and quarantine of the
old pointer instead. Copies min(old size, new size) bytes and seeds any newly grown tail
with NEXUS_MEMORY_INITIALIZATION; a shrinking call poisons nothing new. The comment and
persistent flag carry forward, since a reallocated block is still the same logical
allocation.

**Params:**

- `ptr` must be an address nexus_memory_allocate/reallocate previously returned, still live
- `new_size` must be greater than zero

**Errors:**

```text
NEXUS_PROGRAM_PRECONDITION: ptr must not be NULL -- call nexus_memory_allocate for a first
  allocation instead of relying on realloc's NULL-behaves-like-malloc fallback.
NEXUS_PROGRAM_PRECONDITION: new_size must be greater than 0 -- realloc with a size of zero
  is undefined behavior as of C23 (WG14 N2464), regardless of ptr.
NEXUS_PROGRAM_PANIC: ptr is not exactly a live or quarantined Nexus allocation -- reports
  whether it lies strictly inside one (an interior pointer) or matches nothing at all.
NEXUS_PROGRAM_PANIC: ptr was already freed (use-after-free).
NEXUS_PROGRAM_ASSERT_ALWAYS: the allocation's header, or a neighbor's, is corrupted, or its
  guard bytes were overrun or underrun.
NEXUS_PROGRAM_POSTCONDITION_ALWAYS: aborts (every build, not compiled away) if the
  underlying allocator returns NULL -- this function itself never returns NULL.
```

**Thread-safety:**

debug bookkeeping is serialized when NEXUS_THREAD_SAFE is TRUE
(the default); otherwise callers must serialize memory operations. Access to
the same allocation still requires caller synchronization. Configure tracing
callbacks only while memory operations are quiescent; callbacks may run
concurrently after the bookkeeping lock is released.

frees the allocation at ptr, tracked and guarded in NEXUS_MEMORY_DEBUG_MODE.

never actually calls libc's free in debug mode -- the block is poisoned with
NEXUS_MEMORY_FREED and moved into a bounded quarantine ring instead, so a dangling pointer
used shortly after this call lands on a recognizable pattern rather than memory that still
looks live, and a second free of the same pointer is caught rather than corrupting the heap.

**Params:**

- `ptr` must be an address nexus_memory_allocate/reallocate previously returned, still live

**Errors:**

```text
NEXUS_PROGRAM_PRECONDITION: ptr must not be NULL.
NEXUS_PROGRAM_PANIC: ptr is not exactly a live or quarantined Nexus allocation -- reports
  whether it lies strictly inside one (an interior pointer) or matches nothing at all.
NEXUS_PROGRAM_PANIC: ptr was already freed (double-free).
NEXUS_PROGRAM_ASSERT_ALWAYS: the allocation's header, or a neighbor's, is corrupted, or its
  guard bytes were overrun or underrun.
```

**Thread-safety:**

debug bookkeeping is serialized when NEXUS_THREAD_SAFE is TRUE
(the default); otherwise callers must serialize memory operations. Access to
the same allocation still requires caller synchronization. Configure tracing
callbacks only while memory operations are quiescent; callbacks may run
concurrently after the bookkeeping lock is released.

### `nexus_memory_foreign_free`

```c
extern void nexus_memory_foreign_free(void *ptr);
```

frees ptr via the real, unpoisoned, unhijacked libc free -- the one sanctioned way to
release memory a pre-built third-party library allocated and owns the allocator contract for
(e.g. an XCB reply struct), which nexus_memory_deallocate cannot safely accept (it validates
every pointer against Nexus's own tracked-allocation list and panics on anything else) and
which nexus_hijack.h cannot reach (that only redirects allocation calls made as source compiled
into this build, not calls already compiled into a linked .so/.a -- see its own doc comment).

NULL is not an error (mirrors libc free(NULL) being a no-op, and
nexus_filesystem_file_close's same contract). Works identically whether the calling translation
unit has the default poisoning active or has opted into nexus_hijack.h -- this is a normal
function, not the token \`free\`, so neither mechanism touches a call to it.

**Params:**

- `ptr` must be an address a foreign (non-Nexus) allocator returned, still live by that
  allocator's own contract -- never a pointer nexus_memory_allocate/reallocate returned. Passing
  a Nexus-tracked pointer here instead of to nexus_memory_deallocate skips Nexus's own tracking
  entirely and frees at the wrong address (Nexus-tracked pointers are offset from the real
  malloc'd base by a header Nexus itself manages) -- undefined behavior, not a caught error, the
  same way calling libc free twice on one pointer is.

fills size bytes at ptr with value.

a thin, checked wrapper over memset -- does not itself validate ptr against the
tracked allocation (that happens on the next operation that recovers ptr's header, such as
a free or realloc). nexus_memory_bytes_clear is this with value fixed to 0.

**Params:**

- `ptr` must not be NULL

**Errors:** NEXUS_PROGRAM_PRECONDITION: ptr must not be NULL.

copies size bytes from src_ptr to dest_ptr.

a thin, checked wrapper over memcpy -- does not itself validate either pointer
against its tracked allocation, and does not handle overlapping regions (memcpy's own
contract applies unchanged).

**Params:**

- `src_ptr` must not be NULL
- `dest_ptr` must not be NULL

**Errors:**

NEXUS_PROGRAM_PRECONDITION: src_ptr must not be NULL.
NEXUS_PROGRAM_PRECONDITION: dest_ptr must not be NULL.

moves size bytes from src_ptr to dest_ptr, permitting overlapping regions.

a checked, traced wrapper over memmove. Does not validate pointers
against tracked allocation bounds. Source and destination must both be non-NULL,
including for zero size. Identical regions are valid; no allocation is performed.

**Errors:** NULL source/destination asserts in developer mode.

like nexus_memory_bytes_copy, but never reports to the installed memory trace hook.

for internal bookkeeping copies that move an already-accounted-for, fixed-size
element and aren't a new application-visible allocation event -- e.g. NexusChannel's ring-buffer
slot writes/reads. Tracing those is just noise, and for a trace hook that itself logs through a
channel built on this same copy, it turns every message into another traced copy to report.
Still asserts src_ptr/dest_ptr non-NULL; only the trace call is skipped.

**Params:**

- `src_ptr` must not be NULL
- `dest_ptr` must not be NULL

**Errors:**

NEXUS_PROGRAM_PRECONDITION: src_ptr must not be NULL.
NEXUS_PROGRAM_PRECONDITION: dest_ptr must not be NULL.

compares size bytes at left_ptr and right_ptr for equality.

compares raw bytes, including embedded zeros. Zero size returns
true. Identical and overlapping regions are allowed. Does not allocate or
invoke the memory trace hook; comparison time may depend on the contents.

**Params:**

- `left_ptr` borrowed readable region of at least size bytes; never NULL
- `right_ptr` borrowed readable region of at least size bytes; never NULL

**Returns:** true when every compared byte is equal, false otherwise.

**Ownership:** both regions remain caller-owned; neither is modified or retained.

**Errors:**

NULL left_ptr or right_ptr is a programmer error (asserts), even
when size is zero.

**Thread-safety:** safe for concurrent reads; callers synchronize writes.

**Complexity:** O(size) worst-case time, O(1) space.

### `nexus_memory_ranges_overlap`

```c
static NEXUS_INLINE boolean nexus_memory_ranges_overlap(const void *first, size_t first_bytes, const void *second, size_t second_bytes);
```

tells whether two byte ranges share at least one byte.

**Params:**

- `first` borrowed; compared as an address and never read
- `second` borrowed; compared as an address and never read

**Returns:** false when either length is zero.

**Thread-safety:** safe from any thread; touches no memory.

**Complexity:** O(1).

### `nexus_memory_span_validate`

```c
static NEXUS_INLINE boolean nexus_memory_span_validate(const void *elements, size_t count, size_t element_size, size_t *out_bytes);
```

accepts an array of count elements whose byte span is representable.

**Params:**

- `elements` borrowed; compared as an address and never read
- `out_bytes` out; count times element_size

**Returns:**

true when count is zero or elements is non-NULL, and neither the size
nor the end address wraps. False leaves \*out_bytes unspecified.

**Errors:** NULL out_bytes or zero element_size is a programmer error (asserts).

**Thread-safety:** safe from any thread; touches no memory.

**Complexity:** O(1).

excludes ptr from nexus_memory_leak_report without unlinking it from the live list.

for state deliberately kept for the program's entire lifetime (the error pool,
program_context) that must never be reported as a leak. The block still counts toward
nexus_memory_summary_report's current/peak/total stats, and its guards and checksum are
still validated on every operation that touches it -- only the leak report skips it. A
no-op outside NEXUS_MEMORY_DEBUG_MODE, since there is no header to mark.

**Params:**

- `ptr` must be an address nexus_memory_allocate/reallocate previously returned, still live

**Errors:**

```text
NEXUS_PROGRAM_PRECONDITION: ptr must not be NULL.
NEXUS_PROGRAM_PANIC: ptr is not exactly a live or quarantined Nexus allocation, or was
  already freed.
NEXUS_PROGRAM_ASSERT_ALWAYS: the allocation's header is corrupted, or its guard bytes were
  overrun or underrun.
```

**Thread-safety:**

bookkeeping is serialized when NEXUS_THREAD_SAFE is TRUE
(the default); otherwise callers must serialize memory operations. Callers
still synchronize allocation lifetimes and access to shared output buffers.

attaches a human-readable comment to the allocation at ptr, shown by nexus_memory_leak_report.

comment is stored by pointer, never copied -- like file, it must be a string
literal or otherwise outlive the allocation. Passing NULL clears a previously set comment.
Carried forward across nexus_memory_reallocate, since a reallocated block is still the
same logical allocation. A no-op outside NEXUS_MEMORY_DEBUG_MODE, since there is no header
to attach it to.

**Params:**

- `ptr` must be an address nexus_memory_allocate/reallocate previously returned, still live
- `comment` a string literal or otherwise-persistent string, or NULL to clear

**Errors:**

```text
NEXUS_PROGRAM_PRECONDITION: ptr must not be NULL.
NEXUS_PROGRAM_PANIC: ptr is not exactly a live or quarantined Nexus allocation, or was
  already freed.
NEXUS_PROGRAM_ASSERT_ALWAYS: the allocation's header is corrupted, or its guard bytes were
  overrun or underrun.
```

**Thread-safety:**

bookkeeping is serialized when NEXUS_THREAD_SAFE is TRUE
(the default); otherwise callers must serialize memory operations. Callers
still synchronize allocation lifetimes and access to shared output buffers.

the tracked, zero-filling allocation nexus_hijack.h's calloc(...) redirect resolves
to -- not a general-purpose calloc equivalent (see the no-calloc-equivalent rationale directly
above; that reasoning is unchanged and still governs Nexus-native code). This exists only so
nexus_hijack.h's redirect has something faithful to send a third party's calloc() call to when
that third party's own source is compiled under the hijack, without patching it -- Nexus-native
code should keep writing nexus_memory_allocate + nexus_memory_bytes_clear explicitly, same as
always; this function is not part of that pattern and not meant to be called by name directly.

**Errors:**

NEXUS_PROGRAM_PRECONDITION: count and size must each be > 0; count \* size must not
overflow uint_large.

### `nexus_memory_allocate`, `nexus_memory_reallocate`, `nexus_memory_deallocate`

```c
#define nexus_memory_allocate(size)            _nexus_memory_allocate((size), __FILE__, __LINE__)
#define nexus_memory_reallocate(ptr, new_size) _nexus_memory_reallocate((ptr), (new_size), __FILE__, __LINE__)
#define nexus_memory_deallocate(ptr)           _nexus_memory_deallocate((ptr), __FILE__, __LINE__)
```

### `nexus_memory_bytes_find`

```c
extern uint_large nexus_memory_bytes_find(const void *bytes, uint_large size, byte value);
```

the index of the first byte equal to value, or size when there is none.

**Returns:** that index, from 0.

**Ownership:** borrows bytes for the call.

**Errors:** NULL bytes with a size above 0 assert.

**Complexity:** O(size).

### `nexus_memory_bytes_set`, `nexus_memory_bytes_clear`, `nexus_memory_bytes_copy`, `nexus_memory_bytes_move` and 2 more

```c
#define nexus_memory_bytes_set(ptr, size, value)                  _nexus_memory_bytes_set((ptr), (size), (value), __FILE__, __LINE__)
#define nexus_memory_bytes_clear(ptr, size)                       _nexus_memory_bytes_set((ptr), (size), 0, __FILE__, __LINE__)
#define nexus_memory_bytes_copy(src_ptr, dest_ptr, size)          _nexus_memory_bytes_copy((src_ptr), (dest_ptr), (size), __FILE__, __LINE__)
#define nexus_memory_bytes_move(src_ptr, dest_ptr, size)          _nexus_memory_bytes_move((src_ptr), (dest_ptr), (size), __FILE__, __LINE__)
#define nexus_memory_bytes_copy_untraced(src_ptr, dest_ptr, size) _nexus_memory_bytes_copy_untraced((src_ptr), (dest_ptr), (size), __FILE__, __LINE__)
#define nexus_memory_bytes_equal(left_ptr, right_ptr, size)       _nexus_memory_bytes_equal((left_ptr), (right_ptr), (size), __FILE__, __LINE__)
```

### `nexus_memory_object_clear`

```c
#define nexus_memory_object_clear(object) nexus_memory_bytes_clear((void *)&(object), NEXUS_SIZEOF(object))
```

zeroes a whole object in place -- nexus_memory_bytes_clear over the object's own address and size.

object must be an lvalue naming the object itself (a struct or array variable), not a
pointer to it: given a pointer variable this clears the pointer. Meant for stack structs that
must start fully zeroed (e.g. API info structs whose unset fields are read by the callee), where
no brace initializer is warning-clean under -Wc++-compat and -Wmissing-field-initializers.

**Errors:** none beyond nexus_memory_bytes_clear's own.

### `nexus_memory_mark_persistent`, `nexus_memory_comment_set`

```c
#define nexus_memory_mark_persistent(ptr)      _nexus_memory_mark_persistent((ptr), __FILE__, __LINE__)
#define nexus_memory_comment_set(ptr, comment) _nexus_memory_comment_set((ptr), (comment), __FILE__, __LINE__)
```

### `NMP_NONE`

```c
typedef enum NexusMemoryProtection {
  NMP_NONE  = 0,
  NMP_READ  = 1 << 0,
  NMP_WRITE = 1 << 1,
  NMP_EXEC  = 1 << 2,

  NMP_READ_WRITE = NMP_READ | NMP_WRITE
} NexusMemoryProtection;
```

page protection for nexus_memory_map/protect -- a bitwise OR of what the mapped/protected pages may be used for.

### `NexusMemorySharing`

```c
typedef enum NexusMemorySharing {
  NMS_PRIVATE,
  NMS_SHARED,
  NMS_PRIVATE_UNRESERVED
} NexusMemorySharing;
```

whether a mapping's pages are private to this mapping (NMS_PRIVATE, copy-on-write --
the default that makes sense for an anonymous mapping only this process will ever see) or
shared with every other mapping of the same file_handle, in this process or another
(NMS_SHARED -- required for a mapping meant to be handed to, or exchanged with, something else
that maps the same underlying file, such as a Wayland compositor mapping a client's shared
buffer). NMS_PRIVATE_UNRESERVED is private with no memory or swap set aside up front: a
mapping far larger than memory succeeds and only written pages take memory, but running out
then stops the program instead of failing the call.

### `nexus_memory_large_pages_advise`

```c
extern void nexus_memory_large_pages_advise(void *pointer, uint_large size);
```

asks for large pages behind a mapping, which makes reaching far apart places in it cheaper.

**Params:**

- `pointer` the start of a mapping from nexus_memory_map; size  its usable length

Advice only: where the system has no large pages to give, the mapping is
unchanged. Nothing is reported, as no caller can act on a refusal.

### `nexus_memory_page_size_get`

```c
extern NEXUS_NODISCARD uint_large nexus_memory_page_size_get(void);
```

the OS page size used to align mapping and protection addresses.

### `nexus_memory_map`

```c
extern NEXUS_NODISCARD NexusError *nexus_memory_map(NexusFileHandle *file_handle, uint_large size, NexusMemoryProtection protection,
                                                    NexusMemorySharing sharing, void **out_pointer, uint_large *out_mapped_size);
```

maps size usable bytes, anonymously or from file offset zero.

A NULL file_handle creates zero-filled anonymous memory. Otherwise maps
the file from offset zero, independently of its stream position. The file
must already contain at least size bytes; this call never resizes it.
Flush buffered writes first. Use nexus_filesystem_file_size_get to query
its OS-visible size and nexus_filesystem_file_resize to grow it explicitly.
size need not be page-aligned. The OS covers whole pages internally, but
bytes beyond size are outside this API's usable range, including the tail
of a file's final page. Use the returned size unchanged for unmap/protect.
Shared writes update the file; private writes do not. Unmapping is not a
durability barrier for shared writes.

**Params:**

- `file_handle` nullable borrowed handle; may be closed after mapping succeeds
- `out_pointer` out; page-aligned base on success, NULL on returned failure
- `out_mapped_size` out; exactly size on success, zero on returned failure;
  usable byte length, not the OS's page-rounded address-space extent

**Ownership:** caller owns the mapping; release with nexus_memory_unmap.

**Errors:**

Zero size, size exceeding size_t, or NULL output pointers assert.
Returns NEXUS_FILESYSTEM_ERROR_FILE_TOO_SMALL when size exceeds EOF,
file-size query errors, or an OS error when mmap fails.

**Thread-safety:**

Caller must synchronize buffered I/O and file resizing with mapping and
use. The EOF check is a snapshot: later truncation can still cause SIGBUS.

**See:** adr/0011-explicit-file-sizing-for-memory-maps

### `nexus_memory_descriptor_map`

```c
extern NEXUS_NODISCARD NexusError *nexus_memory_descriptor_map(int32 descriptor, uint_large size, void **out_pointer, uint_large *out_mapped_size);
```

maps the first size bytes of a native descriptor, read-only and private.

For a file another library or process hands over as a descriptor, such as a
keymap. The descriptor may be closed once mapped.

**Params:**

- `descriptor` borrowed open descriptor
- `size` bytes to map; the file must hold at least that many
- `out_pointer` out; NULL on failure
- `out_mapped_size` out; size on success, 0 on failure

**Ownership:** caller owns the mapping; release with nexus_memory_unmap.

**Errors:**

A negative descriptor, a zero size or NULL outputs assert. Returns
NEXUS_FILESYSTEM_ERROR_FILE_TOO_SMALL for a shorter file, or an OS errno error.

**Thread-safety:** the file must not shrink while it is mapped.

### `nexus_memory_unmap`

```c
extern NEXUS_NODISCARD NexusError *nexus_memory_unmap(void *pointer, uint_large size);
```

unmaps a region previously returned by nexus_memory_map.

pass the returned base and byte length unchanged. The starting
address must be page-aligned; size need not be. Every intersecting page
is unmapped, so a partial unmap also affects its final page in full.

**Ownership:** on success releases the specified pages; their pointers are invalid.

**Errors:**

NULL pointer, zero size, or size exceeding size_t assert.
Returns an OS error on munmap failure, including an unaligned address.

**Thread-safety:** caller must quiesce access to the pages being unmapped.

### `nexus_memory_protect`

```c
extern NEXUS_NODISCARD NexusError *nexus_memory_protect(void *pointer, uint_large size, NexusMemoryProtection protection);
```

changes access protection for pages intersecting a mapped byte range.

pointer must be page-aligned; size need not be. Every page
intersecting the range changes protection, including its final page.

**Ownership:** borrows the mapping; does not release or enlarge its usable range.

**Errors:**

NULL pointer, zero size, or size exceeding size_t assert.
Returns an OS error on mprotect failure, including an unaligned address.

**Thread-safety:** caller must synchronize access with protection changes.

### `NexusStack`

```c
typedef struct NexusStack {
  void      *base;
  void      *usable;
  uint_large usable_size;
  uint_large mapped_size;
} NexusStack;
```

an mmap-backed stack with a guard page at its overflow end -- see nexus_stack_create.

**Fields:**

- `usable` start of the writable region -- this is what a ucontext-style stack_t's ss_sp
  (or equivalent) expects; the guard page sits immediately below it
- `usable_size` size of the writable region, page-aligned (rounded up from what was requested)
- `base, mapped_size` the whole mapping (guard page + usable region) -- only nexus_stack_destroy needs these

### `nexus_stack_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_stack_create(uint_large usable_size, NexusStack *out_stack);
```

allocates a stack of at least usable_size bytes (rounded up to a whole page), with one PROT_NONE guard page immediately below the usable region.

stacks on every architecture this runs on grow downward, so the guard page goes
at the low-address end -- the direction an overflowing stack actually writes into. Overflow
and use-after-destroy both become an immediate SEGV (an unmapped/PROT_NONE page faults on any
access) rather than silent corruption -- stronger than the heap allocator's own software
guard bytes above, for free, because a real stack's overflow direction is known in advance
and its lifetime is explicit (destroy unmaps outright, it doesn't quarantine-and-poison).
No pooling/reuse here -- create/destroy are the raw primitive; a scheduler that wants to
recycle stacks across coroutines owns that policy itself (same posture as
nexus/adr/0003 on environment-variable caching: Nexus gives you the correct primitive,
not a cache it would have to guess the right invalidation rule for).

**Errors:**

a NULL out_stack, zero usable_size, or a size whose page rounding plus
guard page cannot be represented by uint_large is a programmer error (always
asserts).

### `nexus_stack_destroy`

```c
extern void nexus_stack_destroy(NexusStack *stack);
```

unmaps stack's entire region (guard page + usable). Safe to call on an already-destroyed (zeroed) NexusStack.

### `nexus_memory_leak_report`

```c
extern NEXUS_NODISCARD uint_large nexus_memory_leak_report(char *buffer, uint_large buffer_size);
```

renders a report of every non-persistent allocation still live into buffer, one line per leak plus a totals line.

skips any allocation marked via nexus_memory_mark_persistent -- it is still live,
still validated on every operation, just never counted or listed here. Each entry includes
the comment set via nexus_memory_comment_set, if any. Byte counts are rendered in the
largest unit (B/KiB/MiB/GiB/TiB) for which the value is still at least 1, not raw byte
counts. Only ever reports anything when NEXUS_MEMORY_DEBUG_MODE tracking is active -- in a
release build no allocation is ever tracked, so the report is always empty. Never writes
past buffer_size (a destination of NULL is used internally once the real buffer is
exhausted, the same stbsp_vsnprintf count-only convention as
nexus_program_errors_error_print).

**Params:**

- `buffer` may receive fewer bytes than Returns reports, if buffer_size is too small
- `buffer_size` capacity of buffer, including room for the nul terminator

**Returns:**

how many bytes the full, untruncated report would need -- compare against
buffer_size to detect truncation, the same contract as stbsp_vsnprintf's return value.

**Errors:** NEXUS_PROGRAM_PRECONDITION: buffer must not be NULL.

**Thread-safety:**

bookkeeping is serialized when NEXUS_THREAD_SAFE is TRUE
(the default); otherwise callers must serialize memory operations. Callers
still synchronize allocation lifetimes and access to shared output buffers.

### `nexus_memory_summary_report`

```c
extern NEXUS_NODISCARD uint_large nexus_memory_summary_report(char *buffer, uint_large buffer_size, uint_large hotspot_min_allocations);
```

renders current/peak/total allocation stats plus a per-call-site hotspot list into buffer.

a hotspot is any call site (a single nexus_memory_allocate/reallocate call, or a
realloc call site inside a loop) whose lifetime allocation count reaches
hotspot_min_allocations -- exactly the pattern worth checking for hoisting or buffer reuse.
Reported in first-seen order, not sorted by count. Byte counts are rendered in the largest
unit (B/KiB/MiB/GiB/TiB) for which the value is still at least 1, not raw byte counts. Only
ever reports anything when NEXUS_MEMORY_DEBUG_MODE tracking is active -- in a release build
nothing is ever tracked, so the report always shows all zeros and no hotspots. Never writes
past buffer_size (a destination of NULL is used internally once the real buffer is
exhausted, the same stbsp_vsnprintf count-only convention as
nexus_program_errors_error_print).

**Params:**

- `buffer` may receive fewer bytes than Returns reports, if buffer_size is too small
- `buffer_size` capacity of buffer, including room for the nul terminator
- `hotspot_min_allocations` a call site is listed once its lifetime allocation count reaches this

**Returns:**

how many bytes the full, untruncated report would need -- compare against
buffer_size to detect truncation, the same contract as stbsp_vsnprintf's return value.

**Errors:** NEXUS_PROGRAM_PRECONDITION: buffer must not be NULL.

**Thread-safety:**

reporting holds the bookkeeping lock when NEXUS_THREAD_SAFE is
TRUE (the default); otherwise callers must serialize memory operations.
Callers still synchronize access to shared output buffers.

### `NexusMemoryCheckpoint`

```c
typedef struct NexusMemoryCheckpoint NexusMemoryCheckpoint;
```

### `nexus_memory_checkpoint_create`

```c
extern NEXUS_NODISCARD NexusMemoryCheckpoint *nexus_memory_checkpoint_create(void);
```

### `nexus_memory_checkpoint_destroy`

```c
extern void nexus_memory_checkpoint_destroy(NexusMemoryCheckpoint *checkpoint);
```

### `nexus_memory_leak_report_since`

```c
extern NEXUS_NODISCARD uint_large nexus_memory_leak_report_since(const NexusMemoryCheckpoint *checkpoint, char *buffer, uint_large buffer_size);
```

### `nexus_memory_summary_report_since`

```c
extern NEXUS_NODISCARD uint_large nexus_memory_summary_report_since(const NexusMemoryCheckpoint *checkpoint, char *buffer, uint_large buffer_size,
                                                                    uint_large hotspot_min_allocations);
```

## ENTROPY

### `NEXUS_ERROR_ENTROPY_FACILITY`, `NexusEntropyErrorCategory`, `NEXUS_ENTROPY_ERROR_LIST`, `NexusEntropyError`

```c
#define NEXUS_ERROR_ENTROPY_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('E', 'N', 'T', 'R')
typedef enum NexusEntropyErrorCategory {
  NEEC_SOURCE,
  NEEC_COUNT
} NexusEntropyErrorCategory;
#define NEXUS_ENTROPY_ERROR_LIST(X, library, facility) X(NEXUS_ENTROPY_ERROR_SOURCE_FAILED, NEEC_SOURCE, 1, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusEntropyError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_ENTROPY_FACILITY, NEXUS_ENTROPY_ERROR_LIST)
```

entropy acquisition errors.

### `nexus_entropy_system_fill`

```c
extern NEXUS_NODISCARD NexusError *nexus_entropy_system_fill(byte *out_bytes, uint_large byte_count);
```

acquires unpredictable bytes from the operating system.

uses getrandom, getentropy, or BCryptGenRandom; no deterministic
fallback. May wait for OS random initialization. Zero bytes succeeds.

**Params:**

- `out_bytes` out; exactly byte_count bytes written on success

**Ownership:** output storage is borrowed for the duration of the call.

**Errors:**

NULL output with nonzero count asserts. Returns
NEXUS_ENTROPY_ERROR_SOURCE_FAILED on OS failure or unsupported platforms;
discard the entire output buffer after failure.

**Thread-safety:** safe to call concurrently.

**Complexity:** O(byte_count) time, O(1) space, no allocation.

## RANDOM

### `NEXUS_ERROR_RANDOM_FACILITY`, `NexusRandomErrorCategory`, `NEXUS_RANDOM_ERROR_LIST`, `NexusRandomError`

```c
#define NEXUS_ERROR_RANDOM_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('R', 'A', 'N', 'D')
typedef enum NexusRandomErrorCategory {
  NREC_GENERATOR,
  NREC_COUNT
} NexusRandomErrorCategory;
#define NEXUS_RANDOM_ERROR_LIST(X, library, facility)                                                                                                \
  X(NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED, NREC_GENERATOR, 1, library, facility)                                                                         \
  X(NEXUS_RANDOM_ERROR_STREAM_EXHAUSTED, NREC_GENERATOR, 2, library, facility)                                                                       \
  X(NEXUS_RANDOM_ERROR_CHECKPOINT, NREC_GENERATOR, 3, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusRandomError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_RANDOM_FACILITY, NEXUS_RANDOM_ERROR_LIST)
```

random generator errors.

### `NEXUS_RANDOM_SEQUENCE_VERSION`

```c
#define NEXUS_RANDOM_SEQUENCE_VERSION 1
```

version of the stable random byte-stream and scalar-draw contract.

**See:** adr/0009-separate-entropy-and-random-generation

fills a caller buffer with bytes from a random source.

**Params:**

- `state` source-specific borrowed state; nullable when the source needs none
- `out_bytes` out; exactly byte_count bytes are written on success

**Errors:**

A NULL out_bytes with nonzero byte_count is a programmer error.
Returns a source-specific NexusError when bytes cannot be produced.

### `NexusRandomSource`

```c
typedef struct NexusRandomSource {
  void                    *state;
  NexusRandomFillFunction *fill;
} NexusRandomSource;
```

a borrowed random source consisting of state plus its fill operation.

Sources are capability objects. They do not imply cryptographic security:
nexus_random_system_source_get is cryptographically secure, while generator
sources are deterministic and intended for simulation, testing, or explicit
pseudorandom workloads. Sampling retains the source's quality; a counter or
tape is a test fixture, not a statistically uniform generator.
Fallible random operations return Nexus error chains; source/exhaustion
reasons may be nested in contained_error behind forwarding markers. Error
pool exhaustion can replace the original reason with a pool-capacity error.
Draws, from a source or a generator, push no program context frame so they can
sit on hot paths: a panic's call stack lists their callers, and the failed
check reports its own file and line.

**Ownership:** state remains owned by the caller and must outlive every source use.

### `NexusRandomAlgorithm`

```c
typedef enum NexusRandomAlgorithm {
  NRA_LCG64,
  NRA_SPLITMIX64,
  NRA_XOROSHIRO128,
  NRA_PCG32,
  NRA_CHACHA20,
  NRA_TAPE,
  NRA_COUNTER
} NexusRandomAlgorithm;
```

deterministic algorithms supported by NexusRandomGenerator.

**Values:**

- `NRA_LCG64` small compatibility generator; not statistically strong
- `NRA_SPLITMIX64` fast seed expansion and independent lightweight streams
- `NRA_XOROSHIRO128` fast general simulation generator
- `NRA_PCG32` PCG-XSH-RR 64/32 output with a 63-bit stream selector
- `NRA_CHACHA20` deterministic cryptographic stream generator
- `NRA_TAPE` replay caller-provided bytes exactly once
- `NRA_COUNTER` predictable diagnostic sequence

### `NEXUS_RANDOM_GENERATOR_STATE_WORDS`

```c
#define NEXUS_RANDOM_GENERATOR_STATE_WORDS 40
```

fixed working-storage size; not configurable or a serialized format.

### `NexusRandomGenerator`

```c
typedef struct NexusRandomGenerator {
  NexusRandomAlgorithm algorithm;
  uint32               word_index;
  uint64               state[NEXUS_RANDOM_GENERATOR_STATE_WORDS];
  const byte          *tape;
  uint_large           tape_length;
  uint_large           tape_offset;
} NexusRandomGenerator;
```

caller-owned state for one deterministic random generator.

Initialize with exactly one nexus_random_generator_initialize\_\* function.
The storage is public only so generators can live inline or on the stack;
clients must not interpret or modify it directly. Initialization never
acquires entropy. No implicit global generator exists. The named algorithms
retain identical output across library versions and architectures under
NEXUS_RANDOM_SEQUENCE_VERSION. Integer draws decode successive little-endian
bytes; mixing draw widths or splitting fills consumes the same byte stream.
State memory is not a portable serialization format.
xoroshiro128+ uses the original (55, 14, 36) transition; a zero seed maps to
lo=0x9e3779b97f4a7c15, hi=0x6a09e667f3bcc909. PCG32 emits low word first
when combining two outputs. Only ChaCha20 has a cryptographic construction;
its key must be secret and unpredictable and its stream positions unique.
Do not use LCG64, SplitMix64, xoroshiro128+, or PCG32 for secrets.

**Ownership:**

The generator owns no allocation. A tape generator borrows its tape bytes.
Generating and sampling from built-in generators never allocates.

**Thread-safety:** one generator may be used by only one thread at a time.

**See:** adr/0009-separate-entropy-and-random-generation

### `nexus_random_system_source_get`

```c
extern NexusRandomSource nexus_random_system_source_get(void);
```

returns the operating system's cryptographically secure random source.

Use for secrets, unpredictable HashMap seeds, UUIDv4, and UUIDv7 random
fields. The source has no caller-owned state and may be copied freely.

**Returns:** a stateless source backed by nexus_random_system_fill; it is safe to copy.

### `nexus_random_system_fill`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_system_fill(void *state, byte *out_bytes, uint_large byte_count);
```

fills out_bytes from the operating system cryptographic random source.

**Params:**

- `state` ignored; present for NexusRandomFillFunction compatibility
- `out_bytes` out; exactly byte_count bytes are written on success

**Errors:**

A NULL out_bytes with nonzero byte_count is a programmer error.
Returns NEXUS_ENTROPY_ERROR_SOURCE_FAILED when the operating system source
fails; no partially filled buffer should be consumed after failure.

**Thread-safety:** safe to call concurrently.

### `nexus_random_seed_fill`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_seed_fill(byte *out_seed, uint_large seed_size);
```

draws seed_size bytes of seed material from the secure OS source.

supports arbitrary seed widths, including 32-byte ChaCha20 keys.
Does not initialize or mutate a generator. Zero bytes succeeds. All byte
patterns are permitted; this does not enforce algorithm-specific seed rules.

**Params:**

- `out_seed` out; exactly seed_size bytes written on success

**Ownership:** caller owns the borrowed output storage; it is never retained.

**Errors:**

NULL output with nonzero seed_size asserts. Returns an OS entropy
error on failure; discard the entire seed buffer after failure.

**Thread-safety:** safe to call concurrently for distinct output storage.

**Complexity:** O(seed_size) time, O(1) space, no allocation.

### `nexus_random_seed_uint32_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_seed_uint32_get(uint32 *out_seed);
```

draws a 32-bit seed from the secure OS source.

accepts every bit pattern, including zero. Does not seed a
generator automatically; record the returned value for later replay.

**Params:**

- `out_seed` out; assigned only on success

**Ownership:** caller owns the borrowed output storage; it is never retained.

**Errors:** NULL output asserts. Returns an OS entropy error chain on failure.

**Thread-safety:** safe to call concurrently for distinct output storage.

**Complexity:** O(1) time and space, no allocation.

### `nexus_random_seed_uint64_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_seed_uint64_get(uint64 *out_seed);
```

draws a 64-bit seed from the secure OS source.

accepts every bit pattern, including zero. Does not seed a
generator automatically; record the returned value for later replay.

**Params:**

- `out_seed` out; assigned only on success

**Ownership:** caller owns the borrowed output storage; it is never retained.

**Errors:** NULL output asserts. Returns an OS entropy error chain on failure.

**Thread-safety:** safe to call concurrently for distinct output storage.

**Complexity:** O(1) time and space, no allocation.

### `nexus_random_seed_uint128_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_seed_uint128_get(uint128 *out_seed);
```

draws a 128-bit seed from the secure OS source.

decodes 16 random bytes little-endian, low limb first. Accepts
every bit pattern, including zero. Does not initialize a generator; record
both limbs for later replay rather than serializing native object memory.

**Params:**

- `out_seed` out; both limbs assigned only on success

**Ownership:** caller owns the borrowed output storage; it is never retained.

**Errors:** NULL output asserts. Returns an OS entropy error chain on failure.

**Thread-safety:** safe to call concurrently for distinct output storage.

**Complexity:** O(1) time and space, no allocation.

### `nexus_random_source_fill`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_fill(NexusRandomSource source, byte *out_bytes, uint_large byte_count);
```

fills out_bytes through source.

**Params:**

- `source` borrowed and not retained
- `out_bytes` out; exactly byte_count bytes are written on success

**Errors:**

NULL source.fill or NULL out_bytes with nonzero byte_count is a programmer
error. Returns the source's error chain, wrapped with this call site. Discard output after failure.

**Thread-safety:** inherits the selected source's contract.

### `nexus_random_splitmix64_next`

```c
static NEXUS_INLINE uint64 nexus_random_splitmix64_next(uint64 *state);
```

advances a bare SplitMix64 state and returns its next word.

The inline form of the NRA_SPLITMIX64 stream: starting from state = seed, the
words equal successive uint64 draws of a generator initialized with
nexus_random_generator_initialize_splitmix64(seed), under
NEXUS_RANDOM_SEQUENCE_VERSION. For hot loops that open many short,
independently seeded streams and cannot pay for generator state, calls or
error returns. Not for secrets.

**Params:**

- `state` in/out; every value is a valid state

**Returns:** the next word.

**Ownership:** state is caller-owned.

**Errors:** NULL state asserts.

**Thread-safety:** one state may be advanced by only one thread at a time.

**Complexity:** O(1); no calls or allocation.

### `nexus_random_real64_from_uint64`

```c
static NEXUS_INLINE real64 nexus_random_real64_from_uint64(uint64 word);
```

maps a uniform word to \[0, 1) exactly as the real64 draws do.

the upper 53 bits scaled by 2^-53, so zero is included and one is not.

**Complexity:** O(1).

**See:** nexus_random_generator_real64_get

### `nexus_random_generator_initialize_lcg64`

```c
extern void nexus_random_generator_initialize_lcg64(NexusRandomGenerator *generator, uint64 seed);
```

initializes generator as a 64-bit linear congruential generator.

retained for compatibility and simple diagnostics; do not use for
security or statistical simulation where generator quality matters.

**Params:**

- `generator` caller-owned state; overwritten completely

**Errors:** a NULL generator is a programmer error (asserts).

### `nexus_random_generator_initialize_splitmix64`

```c
extern void nexus_random_generator_initialize_splitmix64(NexusRandomGenerator *generator, uint64 seed);
```

initializes generator as SplitMix64.

best used to expand a compact seed into other generator state or
for lightweight independent streams, not for security.

**Params:**

- `generator` caller-owned state; overwritten completely

**Errors:** a NULL generator is a programmer error (asserts).

### `nexus_random_generator_initialize_xoroshiro128`

```c
extern void nexus_random_generator_initialize_xoroshiro128(NexusRandomGenerator *generator, uint128 seed);
```

initializes generator as xoroshiro128+ from a 128-bit seed.

use for fast simulations that do not require cryptographic output.
An all-zero seed is deterministically remapped to a nonzero state.

**Params:**

- `generator` caller-owned state; overwritten completely

**Errors:** a NULL generator is a programmer error (asserts).

### `nexus_random_generator_initialize_pcg32`

```c
extern void nexus_random_generator_initialize_pcg32(NexusRandomGenerator *generator, uint64 seed, uint64 sequence);
```

initializes generator as PCG-XSH-RR with a selectable stream.

PCG-XSH-RR 64/32 with reference two-step seeding. Only the low
63 bits of sequence select the stream; selectors differing only in bit 63
select the same stream. Never uses operating-system entropy.

**Params:**

- `generator` caller-owned state; overwritten completely

**Errors:** a NULL generator is a programmer error (asserts).

### `NexusRandomPcg32Checkpoint`

```c
typedef struct NexusRandomPcg32Checkpoint {
  uint64 state;
  uint64 increment;

  byte   pending[8];
  uint32 next_byte;
} NexusRandomPcg32Checkpoint;
```

portable PCG32 state, including the unconsumed canonical byte buffer.

numeric fields and individual bytes may be serialized independently;
never serialize this structure's padding. Version with NEXUS_RANDOM_SEQUENCE_VERSION.

### `nexus_random_generator_pcg32_checkpoint_get`

```c
extern void nexus_random_generator_pcg32_checkpoint_get(const NexusRandomGenerator *generator, NexusRandomPcg32Checkpoint *out_checkpoint);
```

exports a PCG32 generator's exact next-byte state without advancing it.

**Errors:** NULL arguments or a non-PCG32 generator assert.

**Ownership:** writes an independent value with no borrowed storage.

### `nexus_random_generator_pcg32_checkpoint_set`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_pcg32_checkpoint_set(NexusRandomGenerator             *generator,
                                                                               const NexusRandomPcg32Checkpoint *checkpoint);
```

restores PCG32 state transactionally, independent of host byte order.

**Errors:**

NULL arguments assert; an even increment or invalid byte offset returns
NEXUS_RANDOM_ERROR_CHECKPOINT and leaves the generator unchanged.

### `nexus_random_generator_initialize_chacha20`

```c
extern void nexus_random_generator_initialize_chacha20(NexusRandomGenerator *generator, const byte key[32], const byte nonce[12], uint32 counter);
```

initializes generator as a ChaCha stream with a 256-bit key.

use when deterministic output must remain unpredictable without
the key. Uses RFC 8439's 20 rounds, 96-bit nonce, and 32-bit block counter.
Never reuse a key/nonce/counter position. No automatic seeding, reseeding,
or forward-secrecy guarantee. Fills beyond the remaining counter space fail
without modifying output or generator state.

**Params:**

- `key` borrowed 32-byte key, copied during initialization
- `nonce` borrowed 12-byte nonce, copied during initialization

**Errors:** a NULL generator, key, or nonce is a programmer error (asserts).

### `nexus_random_generator_initialize_tape`

```c
extern void nexus_random_generator_initialize_tape(NexusRandomGenerator *generator, const void *tape, uint_large tape_length);
```

initializes generator to replay a caller-provided byte tape.

use for exact regression reproduction. Reads never wrap.

**Ownership:** tape is borrowed and must outlive generator use.

**Errors:** a NULL generator, or NULL tape with nonzero tape_length, is a programmer error (asserts).

### `nexus_random_generator_initialize_counter`

```c
extern void nexus_random_generator_initialize_counter(NexusRandomGenerator *generator, uint64 start, uint64 step);
```

initializes generator as a predictable counter sequence.

each 64-bit draw yields the current value, then advances by step.
Use only for diagnostics and deterministic boundary tests.

**Params:**

- `generator` caller-owned state; overwritten completely

**Errors:** a NULL generator is a programmer error (asserts).

### `nexus_random_generator_source_get`

```c
extern NexusRandomSource nexus_random_generator_source_get(NexusRandomGenerator *generator);
```

returns a source borrowing generator.

**Returns:** a source whose state pointer is generator.

**Ownership:** generator must outlive use of the returned source.

**Thread-safety:** one generator may be advanced by only one thread at a time.

**Errors:** a NULL generator is a programmer error (asserts).

### `nexus_random_generator_fill`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_fill(void *generator, byte *out_bytes, uint_large byte_count);
```

fills out_bytes from generator and advances its state.

**Errors:**

NULL generator or NULL out_bytes with nonzero byte_count is a programmer
error. Returns NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED if a tape has too few
bytes, or NEXUS_RANDOM_ERROR_STREAM_EXHAUSTED before ChaCha20's counter
would wrap. Both leave state and output unchanged for that fill request.
An invalid algorithm asserts. A zero-byte fill succeeds for initialized state.

**Thread-safety:** one generator may be advanced by only one thread at a time.

### `nexus_random_generator_uint32_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_uint32_get(NexusRandomGenerator *generator, uint32 *out_value);
```

draws one 32-bit value from generator.

**Errors:**

NULL generator or out_value is a programmer error. Tape exhaustion is
returned as NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED; ChaCha20 exhaustion returns
NEXUS_RANDOM_ERROR_STREAM_EXHAUSTED. Invalid algorithms assert.

### `nexus_random_generator_uint64_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_uint64_get(NexusRandomGenerator *generator, uint64 *out_value);
```

draws one 64-bit value from generator.

**Errors:**

NULL generator or out_value is a programmer error. Tape exhaustion is
returned as NEXUS_RANDOM_ERROR_TAPE_EXHAUSTED; ChaCha20 exhaustion returns
NEXUS_RANDOM_ERROR_STREAM_EXHAUSTED. Invalid algorithms assert.

### `nexus_random_source_uint32_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_uint32_get(NexusRandomSource source, uint32 *out_value);
```

draws one little-endian integer from source.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** O(1) for built-in generators; inherits source costs otherwise.

### `nexus_random_source_uint64_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_uint64_get(NexusRandomSource source, uint64 *out_value);
```

draws one little-endian integer from source.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** O(1) for built-in generators; inherits source costs otherwise.

### `nexus_random_source_uint32_bounded_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_uint32_bounded_get(NexusRandomSource source, uint32 upper_bound, uint32 *out_value);
```

draws one unbiased integer in \[0, upper_bound) from source.

rejects draws below 2^width modulo upper_bound, then reduces
modulo upper_bound. Requires uniform input draws; may consume many draws.
A finite source may exhaust after consuming rejected draws.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output, or zero upper_bound asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

### `nexus_random_source_uint64_bounded_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_uint64_bounded_get(NexusRandomSource source, uint64 upper_bound, uint64 *out_value);
```

draws one unbiased integer in \[0, upper_bound) from source.

rejects draws below 2^width modulo upper_bound, then reduces
modulo upper_bound. Requires uniform input draws; may consume many draws.
A finite source may exhaust after consuming rejected draws.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output, or zero upper_bound asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

### `nexus_random_source_uint32_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_uint32_range_get(NexusRandomSource source, uint32 minimum, uint32 maximum, uint32 *out_value);
```

draws one unbiased integer in \[minimum, maximum) from source.

draws an unbiased offset below maximum - minimum, then adds
minimum. Requires uniform input draws; may consume multiple draws. A finite
source can exhaust after rejected draws; output remains unchanged on error.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output, or minimum >= maximum asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_source_uint32_bounded_get

### `nexus_random_source_uint64_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_uint64_range_get(NexusRandomSource source, uint64 minimum, uint64 maximum, uint64 *out_value);
```

draws one unbiased integer in \[minimum, maximum) from source.

draws an unbiased offset below maximum - minimum, then adds
minimum. Requires uniform input draws; may consume multiple draws. A finite
source can exhaust after rejected draws; output remains unchanged on error.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output, or minimum >= maximum asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_source_uint64_bounded_get

### `nexus_random_source_int32_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_int32_range_get(NexusRandomSource source, int32 minimum, int32 maximum, int32 *out_value);
```

draws one unbiased signed integer in \[minimum, maximum) from source.

supports negative bounds and intervals crossing zero, including
spans wider than INT32_MAX_VAL. Uses unsigned arithmetic for the span
and sampling; signed conversion never overflows or casts outside its range.
Requires uniform input draws. Rejected draws may consume source state.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output, or minimum >= maximum asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_source_uint32_range_get

### `nexus_random_source_int64_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_int64_range_get(NexusRandomSource source, int64 minimum, int64 maximum, int64 *out_value);
```

draws one unbiased signed integer in \[minimum, maximum) from source.

supports negative bounds and intervals crossing zero, including
spans wider than INT64_MAX_VAL. Uses unsigned arithmetic for the span
and sampling; signed conversion never overflows or casts outside its range.
Requires uniform input draws. Rejected draws may consume source state.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output, or minimum >= maximum asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_source_uint64_range_get

### `nexus_random_source_real32_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_real32_get(NexusRandomSource source, real32 *out_value);
```

draws one uniform value in \[0, 1) from source.

uses the upper 24 bits of a uint32 draw, scaled by 2^-24.
The fixed grid includes zero and excludes one; requires uniform input.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** O(1) for built-in generators; inherits source costs otherwise.

### `nexus_random_source_real64_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_real64_get(NexusRandomSource source, real64 *out_value);
```

draws one uniform value in \[0, 1) from source.

uses the upper 53 bits of a uint64 draw, scaled by 2^-53.
The fixed grid includes zero and excludes one; requires uniform input.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill, NULL output asserts.
Returns the selected source error chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** O(1) for built-in generators; inherits source costs otherwise.

### `nexus_random_source_real32_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_real32_range_get(NexusRandomSource source, real32 minimum, real32 maximum, real32 *out_value);
```

draws one real32 value in \[minimum, maximum) from source.

Scales the 24-bit uniform grid from real32_get into the interval.
Bounds must be finite and strictly increasing. Opposite-sign bounds use
weighted endpoints to avoid overflowing maximum - minimum. A rounded
result at maximum is rejected and redrawn, preserving the exclusive bound
even for adjacent representable bounds and subnormal intervals.
This is a scaled finite grid, not uniform over representable real values.
Rejected draws advance state and may exhaust a finite stream or tape.

**Params:**

- `minimum` inclusive finite lower bound
- `maximum` exclusive finite upper bound; must exceed minimum
- `out_value` out; assigned only on success; must not overlap source state

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill or NULL output asserts.
Non-finite bounds or minimum >= maximum asserts.
Returns a source error chain; output is unchanged on failure.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:**

expected O(1) draws, unbounded worst case; no workspace
allocation. Inherits source costs; failure forwarding uses the error pool.

**See:** nexus_random_source_real32_get

### `nexus_random_source_real64_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_source_real64_range_get(NexusRandomSource source, real64 minimum, real64 maximum, real64 *out_value);
```

draws one real64 value in \[minimum, maximum) from source.

Scales the 53-bit uniform grid from real64_get into the interval.
Bounds must be finite and strictly increasing. Opposite-sign bounds use
weighted endpoints to avoid overflowing maximum - minimum. A rounded
result at maximum is rejected and redrawn, preserving the exclusive bound
even for adjacent representable bounds and subnormal intervals.
This is a scaled finite grid, not uniform over representable real values.
Rejected draws advance state and may exhaust a finite stream or tape.

**Params:**

- `minimum` inclusive finite lower bound
- `maximum` exclusive finite upper bound; must exceed minimum
- `out_value` out; assigned only on success; must not overlap source state

**Ownership:** source and output storage are borrowed, never retained.

**Errors:**

NULL source.fill or NULL output asserts.
Non-finite bounds or minimum >= maximum asserts.
Returns a source error chain; output is unchanged on failure.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:**

expected O(1) draws, unbounded worst case; no workspace
allocation. Inherits source costs; failure forwarding uses the error pool.

**See:** nexus_random_source_real64_get

### `nexus_random_generator_uint32_bounded_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_uint32_bounded_get(NexusRandomGenerator *generator, uint32 upper_bound, uint32 *out_value);
```

draws one unbiased integer in \[0, upper_bound) from generator.

rejects draws below 2^width modulo upper_bound, then reduces
modulo upper_bound. Requires uniform input draws; may consume many draws.
A finite source may exhaust after consuming rejected draws.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output, or zero upper_bound asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

### `nexus_random_generator_uint64_bounded_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_uint64_bounded_get(NexusRandomGenerator *generator, uint64 upper_bound, uint64 *out_value);
```

draws one unbiased integer in \[0, upper_bound) from generator.

rejects draws below 2^width modulo upper_bound, then reduces
modulo upper_bound. Requires uniform input draws; may consume many draws.
A finite source may exhaust after consuming rejected draws.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output, or zero upper_bound asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

### `nexus_random_generator_uint32_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_uint32_range_get(NexusRandomGenerator *generator, uint32 minimum, uint32 maximum,
                                                                           uint32 *out_value);
```

draws one unbiased integer in \[minimum, maximum) from generator.

draws an unbiased offset below maximum - minimum, then adds
minimum. Requires uniform input draws; may consume multiple draws. A finite
source can exhaust after rejected draws; output remains unchanged on error.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output, or minimum >= maximum asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_generator_uint32_bounded_get

### `nexus_random_generator_uint64_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_uint64_range_get(NexusRandomGenerator *generator, uint64 minimum, uint64 maximum,
                                                                           uint64 *out_value);
```

draws one unbiased integer in \[minimum, maximum) from generator.

draws an unbiased offset below maximum - minimum, then adds
minimum. Requires uniform input draws; may consume multiple draws. A finite
source can exhaust after rejected draws; output remains unchanged on error.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output, or minimum >= maximum asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_generator_uint64_bounded_get

### `nexus_random_generator_int32_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_int32_range_get(NexusRandomGenerator *generator, int32 minimum, int32 maximum,
                                                                          int32 *out_value);
```

draws one unbiased signed integer in \[minimum, maximum) from generator.

supports negative bounds and intervals crossing zero, including
spans wider than INT32_MAX_VAL. Uses unsigned arithmetic for the span
and sampling; signed conversion never overflows or casts outside its range.
Requires uniform input draws. Rejected draws may consume source state.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output, or minimum >= maximum asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_generator_uint32_range_get

### `nexus_random_generator_int64_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_int64_range_get(NexusRandomGenerator *generator, int64 minimum, int64 maximum,
                                                                          int64 *out_value);
```

draws one unbiased signed integer in \[minimum, maximum) from generator.

supports negative bounds and intervals crossing zero, including
spans wider than INT64_MAX_VAL. Uses unsigned arithmetic for the span
and sampling; signed conversion never overflows or casts outside its range.
Requires uniform input draws. Rejected draws may consume source state.

**Params:**

- `minimum` inclusive lower bound
- `maximum` exclusive upper bound; must exceed minimum
- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output, or minimum >= maximum asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** expected O(1) draws, unbounded worst case; inherits source costs.

**See:** nexus_random_generator_uint64_range_get

### `nexus_random_generator_real32_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_real32_get(NexusRandomGenerator *generator, real32 *out_value);
```

draws one uniform value in \[0, 1) from generator.

uses the upper 24 bits of a uint32 draw, scaled by 2^-24.
The fixed grid includes zero and excludes one; requires uniform input.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** O(1) for built-in generators; inherits source costs otherwise.

### `nexus_random_generator_real64_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_real64_get(NexusRandomGenerator *generator, real64 *out_value);
```

draws one uniform value in \[0, 1) from generator.

uses the upper 53 bits of a uint64 draw, scaled by 2^-53.
The fixed grid includes zero and excludes one; requires uniform input.

**Params:**

- `out_value` out; assigned only on success

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator, NULL output asserts.
Invalid algorithms assert; returns a random tape/stream exhaustion chain.

**Thread-safety:** synchronize access to shared mutable source state.

**Complexity:** O(1) for built-in generators; inherits source costs otherwise.

### `nexus_random_generator_real32_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_real32_range_get(NexusRandomGenerator *generator, real32 minimum, real32 maximum,
                                                                           real32 *out_value);
```

draws one real32 value in \[minimum, maximum) from generator.

Scales the 24-bit uniform grid from real32_get into the interval.
Bounds must be finite and strictly increasing. Opposite-sign bounds use
weighted endpoints to avoid overflowing maximum - minimum. A rounded
result at maximum is rejected and redrawn, preserving the exclusive bound
even for adjacent representable bounds and subnormal intervals.
This is a scaled finite grid, not uniform over representable real values.
Rejected draws advance state and may exhaust a finite stream or tape.

**Params:**

- `minimum` inclusive finite lower bound
- `maximum` exclusive finite upper bound; must exceed minimum
- `out_value` out; assigned only on success; must not overlap generator state

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator or NULL output asserts; invalid algorithms assert.
Non-finite bounds or minimum >= maximum asserts.
Returns a random tape/stream exhaustion chain; output is unchanged on failure.

**Thread-safety:** synchronize access to shared mutable generator state.

**Complexity:**

expected O(1) draws, unbounded worst case; no workspace
allocation. Inherits source costs; failure forwarding uses the error pool.

**See:** nexus_random_generator_real32_get

### `nexus_random_generator_real64_range_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_random_generator_real64_range_get(NexusRandomGenerator *generator, real64 minimum, real64 maximum,
                                                                           real64 *out_value);
```

draws one real64 value in \[minimum, maximum) from generator.

Scales the 53-bit uniform grid from real64_get into the interval.
Bounds must be finite and strictly increasing. Opposite-sign bounds use
weighted endpoints to avoid overflowing maximum - minimum. A rounded
result at maximum is rejected and redrawn, preserving the exclusive bound
even for adjacent representable bounds and subnormal intervals.
This is a scaled finite grid, not uniform over representable real values.
Rejected draws advance state and may exhaust a finite stream or tape.

**Params:**

- `minimum` inclusive finite lower bound
- `maximum` exclusive finite upper bound; must exceed minimum
- `out_value` out; assigned only on success; must not overlap generator state

**Ownership:** generator and output storage are borrowed, never retained.

**Errors:**

NULL generator or NULL output asserts; invalid algorithms assert.
Non-finite bounds or minimum >= maximum asserts.
Returns a random tape/stream exhaustion chain; output is unchanged on failure.

**Thread-safety:** synchronize access to shared mutable generator state.

**Complexity:**

expected O(1) draws, unbounded worst case; no workspace
allocation. Inherits source costs; failure forwarding uses the error pool.

**See:** nexus_random_generator_real64_get

## HASHING

### `nexus_hash_fnv1a32_begin`

```c
extern uint32 nexus_hash_fnv1a32_begin(void);
```

returns the standard FNV-1a 32-bit offset basis.

### `nexus_hash_fnv1a32_update`

```c
extern uint32 nexus_hash_fnv1a32_update(uint32 hash, const void *data, uint_large byte_count);
```

continues a 32-bit FNV-1a hash over byte_count bytes.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the updated FNV-1a state.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_fnv1a32`

```c
extern uint32 nexus_hash_fnv1a32(const void *data, uint_large byte_count);
```

computes standard 32-bit FNV-1a over byte_count bytes.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the FNV-1a digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_fnv1a64_begin`

```c
extern uint64 nexus_hash_fnv1a64_begin(void);
```

returns the standard FNV-1a 64-bit offset basis.

### `nexus_hash_fnv1a64_update`

```c
extern uint64 nexus_hash_fnv1a64_update(uint64 hash, const void *data, uint_large byte_count);
```

continues a 64-bit FNV-1a hash over byte_count bytes.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the updated FNV-1a state.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_fnv1a64`

```c
extern uint64 nexus_hash_fnv1a64(const void *data, uint_large byte_count);
```

computes standard 64-bit FNV-1a over byte_count bytes.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the FNV-1a digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_fnv1a128_begin`

```c
extern uint128 nexus_hash_fnv1a128_begin(void);
```

returns the standard FNV-1a 128-bit offset basis.

### `nexus_hash_fnv1a128_update`

```c
extern uint128 nexus_hash_fnv1a128_update(uint128 hash, const void *data, uint_large byte_count);
```

continues a 128-bit FNV-1a hash over byte_count bytes.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the updated FNV-1a state.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_fnv1a128`

```c
extern uint128 nexus_hash_fnv1a128(const void *data, uint_large byte_count);
```

computes standard 128-bit FNV-1a over byte_count bytes.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the FNV-1a digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_siphash24`

```c
extern uint64 nexus_hash_siphash24(const void *data, uint_large byte_count, uint128 key);
```

computes SipHash-2-4 with a 128-bit secret key.

use for short, attacker-controlled HashMap keys when hash-flood
resistance matters. It is a keyed PRF, not a general password hash.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the keyed 64-bit digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_xxh3_64`

```c
extern uint64 nexus_hash_xxh3_64(const void *data, uint_large byte_count);
```

computes XXH3's 64-bit hash with seed zero.

use for fast non-cryptographic content hashing. XXH3 is wrapped
here so no client depends on xxHash headers or ABI.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the 64-bit digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_xxh3_64_seeded`

```c
extern uint64 nexus_hash_xxh3_64_seeded(const void *data, uint_large byte_count, uint64 seed);
```

computes XXH3's 64-bit seeded hash.

seed selects a deterministic hash family member; it does not turn
XXH3 into a cryptographic PRF.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the seeded 64-bit digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_xxh3_128`

```c
extern uint128 nexus_hash_xxh3_128(const void *data, uint_large byte_count);
```

computes XXH3's 128-bit hash with seed zero.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the 128-bit digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `nexus_hash_xxh3_128_seeded`

```c
extern uint128 nexus_hash_xxh3_128_seeded(const void *data, uint_large byte_count, uint64 seed);
```

computes XXH3's 128-bit seeded hash.

**Params:**

- `data` borrowed bytes; may be NULL only when byte_count is zero

**Returns:** the seeded 128-bit digest.

**Errors:** NULL data with nonzero byte_count is a programmer error (asserts).

### `NEXUS_ERROR_HASH_FACILITY`

Cryptographic hashes. Digests are canonical byte strings, not native integers.

```c
#define NEXUS_ERROR_HASH_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('H', 'A', 'S', 'H')
```

### `NexusHashErrorCategory`

```c
typedef enum NexusHashErrorCategory {
  NHEC_BACKEND,
  NHEC_INPUT,
  NHEC_COUNT
} NexusHashErrorCategory;
```

### `NEXUS_HASH_ERROR_LIST`, `NexusHashError`

```c
#define NEXUS_HASH_ERROR_LIST(X, library, facility)                                                                                                  \
  X(NEXUS_HASH_ERROR_BACKEND_FAILED, NHEC_BACKEND, 1, library, facility)                                                                             \
  X(NEXUS_HASH_ERROR_UNSUPPORTED, NHEC_BACKEND, 2, library, facility)                                                                                \
  X(NEXUS_HASH_ERROR_INPUT_TOO_LARGE, NHEC_INPUT, 1, library, facility)                                                                              \
  X(NEXUS_HASH_ERROR_PARAMETERS_INVALID, NHEC_INPUT, 2, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusHashError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_HASH_FACILITY, NEXUS_HASH_ERROR_LIST)
```

### `NEXUS_HASH_SHA256_SIZE`, `NEXUS_HASH_SHA512_SIZE`, `NEXUS_HASH_BLAKE2B512_SIZE`, `NEXUS_HASH_BLAKE2S256_SIZE` and 5 more

```c
#define NEXUS_HASH_SHA256_SIZE        32U
#define NEXUS_HASH_SHA512_SIZE        64U
#define NEXUS_HASH_BLAKE2B512_SIZE    64U
#define NEXUS_HASH_BLAKE2S256_SIZE    32U
#define NEXUS_HASH_BLAKE3_SIZE        32U
#define NEXUS_HASH_DIGEST_SIZE_MAX    64U
#define NEXUS_HASH_ARGON2ID_SALT_SIZE 16U
#define NEXUS_HASH_ARGON2ID_SIZE      32U
#define NEXUS_HASH_ARGON2ID_VERSION   0x13U
```

### `NexusHashAlgorithm`

```c
typedef enum NexusHashAlgorithm {
  NHA_SHA256,
  NHA_SHA512,
  NHA_BLAKE2B512,
  NHA_BLAKE2S256,
  NHA_BLAKE3,
  NHA_COUNT
} NexusHashAlgorithm;
```

### `NexusHashContext`

```c
typedef struct NexusHashContext NexusHashContext;
```

one owned streaming digest, independent of the backend representation.

**Ownership:** release with nexus_hash_context_destroy, even after an error.

**Thread-safety:**

exclusive access per context. Synchronize fallible operations
with Nexus's shared error pool and allocator, which are not thread-safe.

### `nexus_hash_digest_size_get`

```c
extern uint32 nexus_hash_digest_size_get(NexusHashAlgorithm algorithm);
```

returns the canonical digest size in bytes, even if a backend is disabled.

**Errors:** an unknown algorithm asserts in every build.

### `nexus_hash_context_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_context_create(NexusHashAlgorithm algorithm, NexusHashContext **out_context);
```

creates an active digest context; out_context is NULL on failure.

**Errors:**

NULL out_context or unknown algorithm asserts in every build. Returns
GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED for an explicitly disabled backend,
GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED on backend allocation or initialization
failure. Nexus context allocation itself aborts on exhaustion.

**Ownership:** caller destroys the returned context.

### `nexus_hash_context_update`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_context_update(NexusHashContext *context, const void *data, uint_large byte_count);
```

appends bytes to an active digest. NULL data is allowed for zero bytes.

**Errors:**

NULL/inactive context or NULL data with nonzero count asserts in every
build. Returns GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE if the cumulative byte
limit is exceeded, or GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED. On error the
context becomes inactive and must be destroyed.

### `nexus_hash_context_finalize`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_context_finalize(NexusHashContext *context, byte *out_digest, uint_large capacity);
```

writes exactly the algorithm's digest size; makes the context inactive.

**Params:**

- `out_digest` caller storage of at least capacity bytes

**Errors:**

NULL/inactive context, NULL output or insufficient capacity asserts in
every build. Returns GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED; output unchanged
on failure. Destroy the context after either outcome.

### `nexus_hash_context_destroy`

```c
extern void nexus_hash_context_destroy(NexusHashContext *context);
```

releases an active, completed or failed context.

**Errors:** NULL context asserts in every build.

### `nexus_hash_digest`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_digest(NexusHashAlgorithm algorithm, const void *data, uint_large byte_count, byte *out_digest,
                                                     uint_large capacity);
```

computes a complete digest in one call, with canonical byte order.

**Params:**

- `data` borrowed; NULL only with zero count
- `out_digest` caller-owned buffer of at least capacity bytes

**Errors:**

unknown algorithm, NULL data with nonzero count, NULL output or short
capacity asserts in every build. Returns the same errors as context create,
update and finalize. Output unchanged on failure.

**Thread-safety:** synchronize with the shared Nexus error pool and allocator.

### `nexus_hash_sha256`, `nexus_hash_sha512`, `nexus_hash_blake2b512`, `nexus_hash_blake2s256` and 1 more

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_sha256(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_SHA256_SIZE]);
extern NEXUS_NODISCARD NexusError *nexus_hash_sha512(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_SHA512_SIZE]);
extern NEXUS_NODISCARD NexusError *nexus_hash_blake2b512(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_BLAKE2B512_SIZE]);
extern NEXUS_NODISCARD NexusError *nexus_hash_blake2s256(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_BLAKE2S256_SIZE]);
extern NEXUS_NODISCARD NexusError *nexus_hash_blake3(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_BLAKE3_SIZE]);
```

named one-shot digest operations; identical contract to nexus_hash_digest.

**Params:**

- `out_digest` at least the named digest size in writable bytes

**Errors:** as nexus_hash_digest; caller supplies the full fixed-size output buffer.

### `nexus_hash_hmac_sha256`, `nexus_hash_hmac_sha512`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_hmac_sha256(const void *key, uint_large key_size, const void *data, uint_large byte_count,
                                                          byte out_tag[NEXUS_HASH_SHA256_SIZE]);
extern NEXUS_NODISCARD NexusError *nexus_hash_hmac_sha512(const void *key, uint_large key_size, const void *data, uint_large byte_count,
                                                          byte out_tag[NEXUS_HASH_SHA512_SIZE]);
```

computes HMAC using SHA-256 or SHA-512 (full-length tag).

**Params:**

- `key, data` borrowed; either may be NULL only if its length is zero
- `out_tag` writable buffer of the named digest size

**Errors:**

NULL nonempty input/key or NULL output asserts in every build. Returns
GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE or GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED.
Output unchanged on failure. Use a high-entropy secret key for authentication.

**Thread-safety:** synchronize with the shared Nexus error pool and allocator.

### `nexus_hash_equal_constant_time`

```c
extern boolean nexus_hash_equal_constant_time(const void *left, const void *right, uint_large byte_count);
```

compares equally sized byte strings in time independent of their contents.

**Errors:**

NULL input with nonzero byte_count asserts in every build. Zero bytes
compare equal. A count not representable as size_t asserts. Intended for comparing already validated full-length tags.

**Thread-safety:** safe to call concurrently.

### `NexusHashArgon2idConfiguration`

```c
typedef struct NexusHashArgon2idConfiguration {
  uint32 memory_kib;
  uint32 iterations;
  uint32 parallelism;
} NexusHashArgon2idConfiguration;
```

explicit Argon2id v1.3 costs. Memory is total KiB, not KiB per lane.

callers must bound all three costs against their resource policy
before hashing data from an untrusted credential record.

### `nexus_hash_argon2id_configuration_default`

Summary: RFC 9106 memory-constrained recommendation: 64 MiB, 3 passes, 4 lanes.

```c
extern NexusHashArgon2idConfiguration nexus_hash_argon2id_configuration_default(void);
```

### `nexus_hash_argon2id`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_argon2id(const void *password, uint_large password_size, const byte salt[NEXUS_HASH_ARGON2ID_SALT_SIZE],
                                                       const NexusHashArgon2idConfiguration *configuration,
                                                       byte                                  out_digest[NEXUS_HASH_ARGON2ID_SIZE]);
```

derives a 32-byte Argon2id v1.3 digest with a 16-byte salt.

generate a fresh unpredictable salt with nexus_entropy_system_fill
for each new password. Persist salt, costs, version and digest together.
The caller owns resource-policy validation and password-buffer erasure.

**Params:**

- `password` borrowed bytes; NULL only if password_size is zero
- `salt` 16 readable bytes; out_digest 32 writable bytes

**Errors:**

NULL configuration/salt/output or NULL nonempty password asserts in
every build. Returns GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID for invalid
costs, GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE for oversized passwords,
GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED if disabled, or
GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED. Output unchanged on failure.

**Thread-safety:** synchronize with the shared Nexus error pool and allocator.

### `nexus_hash_argon2id_verify`

```c
extern NEXUS_NODISCARD NexusError *nexus_hash_argon2id_verify(const void *password, uint_large password_size,
                                                              const byte                            salt[NEXUS_HASH_ARGON2ID_SALT_SIZE],
                                                              const NexusHashArgon2idConfiguration *configuration,
                                                              const byte expected_digest[NEXUS_HASH_ARGON2ID_SIZE], boolean *out_matches);
```

recomputes Argon2id and compares the full stored digest in constant time.

FALSE in out_matches on mismatch or failure. Mismatch is success,
not an error. Apply resource-policy bounds before calling with stored costs.

**Errors:**

as nexus_hash_argon2id; NULL expected_digest or out_matches also asserts
in every build.

### `NEXUS_HASH_HEX_STRING_LENGTH`, `NEXUS_HASH_HEX_BUFFER_SIZE`

```c
#define NEXUS_HASH_HEX_STRING_LENGTH(digest_size) ((digest_size) * 2U)
#define NEXUS_HASH_HEX_BUFFER_SIZE(digest_size)   (NEXUS_HASH_HEX_STRING_LENGTH(digest_size) + 1U)
```

### `nexus_hash_digest_format`

```c
extern void nexus_hash_digest_format(const void *digest, uint_large digest_size, char *out_string, uint_large out_capacity);
```

formats a binary digest as a lowercase hexadecimal string.

produces exactly two hexadecimal characters per digest byte,
preserving byte order and leading zeros, followed by a NUL terminator.

**Params:**

- `digest` borrowed; may be NULL only when digest_size is zero
- `digest_size` length of the binary digest in bytes
- `out_string` caller-owned destination buffer; must not overlap digest
- `out_capacity` destination capacity in bytes, including the NUL terminator

**Errors:**

invalid pointers or insufficient destination capacity assert
in every build configuration.

**Thread-safety:** reentrant; no shared mutable state.

### `nexus_hash_digest_parse`

```c
extern NEXUS_NODISCARD boolean nexus_hash_digest_parse(const char *string, void *out_digest, uint_large digest_size);
```

parses a hexadecimal string into a binary digest.

accepts uppercase and lowercase hexadecimal characters.
Requires exactly two characters per digest byte.
Prefixes, separators and whitespace are not accepted.

**Returns:**

TRUE on success, FALSE for malformed input.
Destination contents are unspecified on failure.

**Thread-safety:** reentrant; no shared mutable state.

## IDENTITY

### `NEXUS_UUID_STRING_LENGTH`, `NEXUS_UUID_STRING_BUFFER_SIZE`

```c
#define NEXUS_UUID_STRING_LENGTH      36
#define NEXUS_UUID_STRING_BUFFER_SIZE 37
```

### `NexusUUID`

```c
typedef uint128 NexusUUID;
```

an RFC 9562 UUID stored as Nexus's uint128 value.

Numeric order matches the RFC network-byte-order representation. Serialize
through nexus_identity_uuid_bytes_write or nexus_identity_uuid_format when
crossing a process or storage boundary.

### `NEXUS_ERROR_IDENTITY_FACILITY`

```c
#define NEXUS_ERROR_IDENTITY_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('I', 'D', 'E', 'N')
```

identity subsystem errors.

### `NexusIdentityErrorCategory`

```c
typedef enum NexusIdentityErrorCategory {
  NIEC_FORMAT,
  NIEC_TIME,

  NIEC_COUNT
} NexusIdentityErrorCategory;
```

### `NEXUS_IDENTITY_ERROR_LIST`

```c
#define NEXUS_IDENTITY_ERROR_LIST(X, library, facility)                                                                                              \
  X(NEXUS_IDENTITY_ERROR_INVALID_UUID, NIEC_FORMAT, 1, library, facility)                                                                            \
  X(NEXUS_IDENTITY_ERROR_TIMESTAMP_RANGE, NIEC_TIME, 1, library, facility)                                                                           \
  X(NEXUS_IDENTITY_ERROR_SEQUENCE_EXHAUSTED, NIEC_TIME, 2, library, facility)
```

### `NexusIdentityError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusIdentityError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_IDENTITY_FACILITY, NEXUS_IDENTITY_ERROR_LIST)
```

### `nexus_identity_uuid_nil`

```c
extern NexusUUID nexus_identity_uuid_nil(void);
```

returns the all-zero Nil UUID.

**Returns:** NexusUUID with every bit clear.

### `nexus_identity_uuid_max`

```c
extern NexusUUID nexus_identity_uuid_max(void);
```

returns the all-one Max UUID.

**Returns:** NexusUUID with every bit set.

### `nexus_identity_uuid_is_nil`

Summary: TRUE when uuid is the Nil UUID.

```c
static NEXUS_INLINE boolean nexus_identity_uuid_is_nil(NexusUUID uuid);
```

### `nexus_identity_uuid_precedes`

```c
static NEXUS_INLINE boolean nexus_identity_uuid_precedes(NexusUUID first, NexusUUID second);
```

TRUE when first comes before second in the order of the UUIDs' text, a total order that is the same
on every architecture, so it can break ties.

### `NEXUS_UUID_KEY_WORDS`

The words of a UUID as a NexusDataWordMap key.

```c
#define NEXUS_UUID_KEY_WORDS (128U / NEXUS_ARCHITECTURE_BITS)
```

### `nexus_identity_uuid_key_write`

```c
static NEXUS_INLINE void nexus_identity_uuid_key_write(NexusUUID uuid, uint_large out_key[NEXUS_UUID_KEY_WORDS]);
```

writes uuid as the key of a word map with NEXUS_UUID_KEY_WORDS key words.

**Params:**

- `out_key` out; equal for equal UUIDs only. The order of the words may
  differ between architectures, so do not store it.

### `nexus_identity_uuid_bytes_write`

```c
extern void nexus_identity_uuid_bytes_write(NexusUUID uuid, byte out_bytes[16]);
```

writes uuid as 16 network-byte-order bytes.

**Params:**

- `out_bytes` out; exactly 16 bytes are written

**Errors:** NULL out_bytes is a programmer error (asserts).

### `nexus_identity_uuid_bytes_read`

```c
extern NexusUUID nexus_identity_uuid_bytes_read(const byte bytes[16]);
```

reads a UUID from 16 network-byte-order bytes.

**Params:**

- `bytes` borrowed; exactly 16 bytes are read

**Returns:** the UUID represented by the bytes.

**Errors:** NULL bytes is a programmer error (asserts).

### `nexus_identity_uuid_format`

```c
extern void nexus_identity_uuid_format(NexusUUID uuid, char out_string[NEXUS_UUID_STRING_BUFFER_SIZE]);
```

writes the lowercase canonical 8-4-4-4-12 UUID representation.

**Params:**

- `out_string` out; must have NEXUS_UUID_STRING_BUFFER_SIZE bytes

**Errors:** NULL out_string is a programmer error (asserts).

### `nexus_identity_uuid_parse`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_parse(const char *string, NexusUUID *out_uuid);
```

parses one 8-4-4-4-12 UUID representation, its hexadecimal digits in either case.

**Errors:**

NULL string/out_uuid is a programmer error. Returns
NEXUS_IDENTITY_ERROR_INVALID_UUID for malformed text.

### `nexus_identity_uuid_is_canonical`

```c
extern boolean nexus_identity_uuid_is_canonical(const char *text);
```

TRUE when text is a UUID in the one spelling nexus_identity_uuid_format writes: 36 characters, 8-4-4-4-12, lowercase. Uppercase digits, which nexus_identity_uuid_parse accepts, give FALSE.

**Params:**

- `text` NUL-terminated, not NULL

**Errors:** NULL text is a programmer error (asserts). Any other text only gives FALSE; no NexusError is made.

### `nexus_identity_uuid_version_get`

```c
extern uint8 nexus_identity_uuid_version_get(NexusUUID uuid);
```

returns uuid's RFC version nibble, or 0 for Nil/reserved values.

**Returns:** the four-bit version field.

### `nexus_identity_uuid_v1_generate`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v1_generate(NexusUUID *out_uuid);
```

generates an RFC 9562 UUIDv1 from wall time and process-local state.

UUIDv1 exists for legacy time-based interoperability. It exposes creation
time and a pseudorandom node identifier; prefer UUIDv7 for new sortable
identifiers and UUIDv4 when time disclosure is undesirable.

**Errors:**

NULL out_uuid is a programmer error (asserts). Returns an entropy error during first process initialization, or
NEXUS_IDENTITY_ERROR_TIMESTAMP_RANGE if the Gregorian timestamp overflows.

**Thread-safety:** safe to call concurrently; process-local state is locked.

### `nexus_identity_uuid_v1_build`

```c
extern void nexus_identity_uuid_v1_build(uint64 timestamp, uint16 clock_sequence, uint64 node, NexusUUID *out_uuid);
```

deterministically builds UUIDv1 from its RFC fields.

use for protocol interop and test vectors, not as a uniqueness
service. timestamp is 100-nanosecond ticks since 1582-10-15.

**Params:**

- `timestamp` 60-bit Gregorian timestamp in 100-nanosecond ticks
- `clock_sequence` 14-bit clock sequence
- `node` 48-bit node identifier
- `out_uuid` out; receives the encoded UUID

**Errors:** NULL out_uuid or out-of-range clock_sequence/node is a programmer error (asserts).

### `nexus_identity_uuid_v3_generate`

```c
extern void nexus_identity_uuid_v3_generate(NexusUUID namespace_uuid, const void *name, uint_large name_size, NexusUUID *out_uuid);
```

generates legacy name-based UUIDv3 using MD5.

deterministic for canonical name bytes and namespace. Use only
where UUIDv3 interoperability is required; prefer UUIDv5 otherwise.

**Params:**

- `name` borrowed name bytes; may be NULL only when name_size is zero
- `out_uuid` out; receives the generated UUID

**Errors:** NULL name with nonzero name_size or NULL out_uuid is a programmer error (asserts).

### `nexus_identity_uuid_v4_generate`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v4_generate(NexusUUID *out_uuid);
```

generates random RFC 9562 UUIDv4 from the secure system random source.

use for general opaque identifiers and security-sensitive contexts
where embedded time/order is undesirable.

**Errors:** NULL out_uuid is a programmer error. Returns an operating-system entropy error.

**Thread-safety:** safe to call concurrently.

### `nexus_identity_uuid_v4_generate_with_random`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v4_generate_with_random(NexusRandomSource source, NexusUUID *out_uuid);
```

generates UUIDv4 from an injected random source.

chiefly for deterministic tests and controlled random-source ownership.

**Errors:** NULL out_uuid or source.fill is a programmer error. Returns the source error.

### `nexus_identity_uuid_v5_generate`

```c
extern void nexus_identity_uuid_v5_generate(NexusUUID namespace_uuid, const void *name, uint_large name_size, NexusUUID *out_uuid);
```

generates name-based RFC 9562 UUIDv5 using SHA-1.

use when the same canonical name and namespace must always produce
the same UUID. Canonicalization of the name itself belongs to the caller.

**Params:**

- `name` borrowed name bytes; may be NULL only when name_size is zero
- `out_uuid` out; receives the generated UUID

**Errors:** NULL name with nonzero name_size or NULL out_uuid is a programmer error (asserts).

### `nexus_identity_uuid_v6_generate`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v6_generate(NexusUUID *out_uuid);
```

generates an RFC 9562 UUIDv6 from wall time and process-local state.

UUIDv6 reorders UUIDv1 for database locality. Use only when a
UUIDv1-compatible field model is required; prefer UUIDv7 for new systems.

**Errors:** same as nexus_identity_uuid_v1_generate.

**Thread-safety:** safe to call concurrently; process-local state is locked.

### `nexus_identity_uuid_v6_build`

```c
extern void nexus_identity_uuid_v6_build(uint64 timestamp, uint16 clock_sequence, uint64 node, NexusUUID *out_uuid);
```

deterministically builds UUIDv6 from its RFC fields.

use for protocol interop and test vectors, not as a uniqueness service.

**Params:**

fields have the same timestamp, clock_sequence, node contracts as UUIDv1.

**Errors:** NULL out_uuid or out-of-range clock_sequence/node is a programmer error (asserts).

### `nexus_identity_uuid_v7_generate`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v7_generate(NexusUUID *out_uuid);
```

generates a process-monotonic RFC 9562 UUIDv7.

Use as the default sortable UUID. The 48-bit Unix-millisecond prefix orders
values by creation time; a 74-bit random field is incremented during equal or
regressed clock ticks. State is process-local and reset safely after fork.

**Errors:** NULL out_uuid is a programmer error (asserts). Returns entropy or timestamp errors.

**Thread-safety:** safe to call concurrently; process-local state is locked.

### `nexus_identity_uuid_v7_generate_random`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v7_generate_random(NexusUUID *out_uuid);
```

generates a stateless random-field UUIDv7.

timestamp order is preserved, but UUIDs produced in the same
millisecond are not guaranteed to follow generation order.

**Errors:** NULL out_uuid is a programmer error (asserts). Returns entropy or timestamp errors.

**Thread-safety:** safe to call concurrently.

### `nexus_identity_uuid_v7_generate_with_random`

```c
extern NEXUS_NODISCARD NexusError *nexus_identity_uuid_v7_generate_with_random(NexusRandomSource source, NexusUUID *out_uuid);
```

generates stateless UUIDv7 with an injected random source.

**Errors:**

NULL out_uuid or source.fill is a programmer error. Returns the source
error or NEXUS_IDENTITY_ERROR_TIMESTAMP_RANGE.

### `nexus_identity_uuid_v8_build`

```c
extern NexusUUID nexus_identity_uuid_v8_build(const byte custom_bytes[16]);
```

builds UUIDv8 from 16 application-defined bytes and fixes version/variant bits.

UUIDv8 is a container for a documented application-specific layout, not a
uniqueness algorithm. Callers own collision, privacy, and ordering semantics.

**Params:**

- `custom_bytes` borrowed 16-byte application payload

**Returns:** a UUIDv8 containing the payload with RFC version and variant bits set.

**Errors:** NULL custom_bytes is a programmer error (asserts).

## BITS

### `nexus_bits_uint32_from_real32`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_from_real32(real32 value);
```

### `nexus_bits_real32_from_uint32`

```c
static NEXUS_INLINE real32 nexus_bits_real32_from_uint32(uint32 bits);
```

### `nexus_bits_uint64_from_real64`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_from_real64(real64 value);
```

### `nexus_bits_real64_from_uint64`

```c
static NEXUS_INLINE real64 nexus_bits_real64_from_uint64(uint64 bits);
```

### `nexus_bits_uint32_from_f_real`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_from_f_real(f_real value);
```

### `nexus_bits_uint64_from_f_real`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_from_f_real(f_real value);
```

### `nexus_bits_f_real_from_uint32`

```c
static NEXUS_INLINE f_real nexus_bits_f_real_from_uint32(uint32 bits);
```

### `nexus_bits_f_real_from_uint64`

```c
static NEXUS_INLINE f_real nexus_bits_f_real_from_uint64(uint64 bits);
```

### `nexus_bits_uint16_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint16_to_bytes_lsb(byte *out, uint16 value);
```

### `nexus_bits_uint32_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint32_to_bytes_lsb(byte *out, uint32 value);
```

### `nexus_bits_uint64_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint64_to_bytes_lsb(byte *out, uint64 value);
```

### `nexus_bits_int16_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_int16_to_bytes_lsb(byte *out, int16 value);
```

### `nexus_bits_int32_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_int32_to_bytes_lsb(byte *out, int32 value);
```

### `nexus_bits_int64_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_int64_to_bytes_lsb(byte *out, int64 value);
```

### `nexus_bits_real32_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_real32_to_bytes_lsb(byte *out, real32 value);
```

### `nexus_bits_real64_to_bytes_lsb`

```c
static NEXUS_INLINE void nexus_bits_real64_to_bytes_lsb(byte *out, real64 value);
```

### `nexus_bits_uint16_from_bytes_lsb`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_uint32_from_bytes_lsb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_uint64_from_bytes_lsb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_int16_from_bytes_lsb`

```c
static NEXUS_INLINE int16 nexus_bits_int16_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_int32_from_bytes_lsb`

```c
static NEXUS_INLINE int32 nexus_bits_int32_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_int64_from_bytes_lsb`

```c
static NEXUS_INLINE int64 nexus_bits_int64_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_real32_from_bytes_lsb`

```c
static NEXUS_INLINE real32 nexus_bits_real32_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_real64_from_bytes_lsb`

```c
static NEXUS_INLINE real64 nexus_bits_real64_from_bytes_lsb(const byte *bytes);
```

### `nexus_bits_uint16_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_uint16_to_bytes_msb(byte *out, uint16 value);
```

### `nexus_bits_uint32_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_uint32_to_bytes_msb(byte *out, uint32 value);
```

### `nexus_bits_uint64_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_uint64_to_bytes_msb(byte *out, uint64 value);
```

### `nexus_bits_int16_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_int16_to_bytes_msb(byte *out, int16 value);
```

### `nexus_bits_int32_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_int32_to_bytes_msb(byte *out, int32 value);
```

### `nexus_bits_int64_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_int64_to_bytes_msb(byte *out, int64 value);
```

### `nexus_bits_real32_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_real32_to_bytes_msb(byte *out, real32 value);
```

### `nexus_bits_real64_to_bytes_msb`

```c
static NEXUS_INLINE void nexus_bits_real64_to_bytes_msb(byte *out, real64 value);
```

### `nexus_bits_uint16_from_bytes_msb`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_uint32_from_bytes_msb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_uint64_from_bytes_msb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_int16_from_bytes_msb`

```c
static NEXUS_INLINE int16 nexus_bits_int16_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_int32_from_bytes_msb`

```c
static NEXUS_INLINE int32 nexus_bits_int32_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_int64_from_bytes_msb`

```c
static NEXUS_INLINE int64 nexus_bits_int64_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_real32_from_bytes_msb`

```c
static NEXUS_INLINE real32 nexus_bits_real32_from_bytes_msb(const byte *bytes);
```

### `nexus_bits_real64_from_bytes_msb`

```c
static NEXUS_INLINE real64 nexus_bits_real64_from_bytes_msb(const byte *bytes);
```

## CONFIGURED BYTE READER

### `NexusByteOrder`

```c
typedef enum NexusByteOrder {
  NBO_LSB, /* Least significant byte first (little-endian). */
  NBO_MSB  /* Most significant byte first (big-endian). */
} NexusByteOrder;
```

byte order used to decode packed binary data.

### `NexusByteReader`

```c
typedef struct NexusByteReader {
  NexusByteOrder _byte_order;
} NexusByteReader;
```

caller-owned byte-reader configuration without a buffer or cursor.

Initialize with nexus_bits_reader_initialize before reading. Each read
borrows a new byte pointer and reads exactly sizeof(result type) bytes;
the caller supplies enough readable bytes, with no alignment requirement.
Reads never modify the reader or advance the byte pointer. NULL reader
or bytes pointers and an invalid byte order are programmer errors (asserts).
Fields are private by convention; use initialization to set the order.

**Ownership:** no allocation or retained byte storage; copying the reader is safe.

**Thread-safety:**

initialized readers may be shared for concurrent reads;
initialization requires exclusive access. Byte storage must remain stable.

**Example:**

```c
NexusByteReader reader;
nexus_bits_reader_initialize(&reader, NBO_MSB);
value = nexus_bits_reader_uint32_read(&reader, bytes + offset);
```

### `nexus_bits_reader_initialize`

```c
static NEXUS_INLINE void nexus_bits_reader_initialize(NexusByteReader *reader, NexusByteOrder byte_order);
```

initialize a byte reader with the byte order used by all its reads.

### `nexus_bits_reader_uint16_read`

```c
static NEXUS_INLINE uint16 nexus_bits_reader_uint16_read(const NexusByteReader *reader, const byte *bytes);
```

read a uint16 using the reader's configured byte order.

### `nexus_bits_reader_uint32_read`

```c
static NEXUS_INLINE uint32 nexus_bits_reader_uint32_read(const NexusByteReader *reader, const byte *bytes);
```

read a uint32 using the reader's configured byte order.

### `nexus_bits_reader_uint64_read`

```c
static NEXUS_INLINE uint64 nexus_bits_reader_uint64_read(const NexusByteReader *reader, const byte *bytes);
```

read a uint64 using the reader's configured byte order.

### `nexus_bits_reader_int16_read`

```c
static NEXUS_INLINE int16 nexus_bits_reader_int16_read(const NexusByteReader *reader, const byte *bytes);
```

read a int16 using the reader's configured byte order.

### `nexus_bits_reader_int32_read`

```c
static NEXUS_INLINE int32 nexus_bits_reader_int32_read(const NexusByteReader *reader, const byte *bytes);
```

read a int32 using the reader's configured byte order.

### `nexus_bits_reader_int64_read`

```c
static NEXUS_INLINE int64 nexus_bits_reader_int64_read(const NexusByteReader *reader, const byte *bytes);
```

read a int64 using the reader's configured byte order.

### `nexus_bits_reader_real32_read`

```c
static NEXUS_INLINE real32 nexus_bits_reader_real32_read(const NexusByteReader *reader, const byte *bytes);
```

read a real32 using the reader's configured byte order.

### `nexus_bits_reader_real64_read`

```c
static NEXUS_INLINE real64 nexus_bits_reader_real64_read(const NexusByteReader *reader, const byte *bytes);
```

read a real64 using the reader's configured byte order.

### `nexus_bits_uint8_get_lsb`

```c
static NEXUS_INLINE boolean nexus_bits_uint8_get_lsb(uint8 value, uint32 bit_index);
```

read a uint8 bit; index 0 is the LSB.

### `nexus_bits_uint8_set_lsb`

```c
static NEXUS_INLINE uint8 nexus_bits_uint8_set_lsb(uint8 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint8 bit; index 0 is the LSB.

### `nexus_bits_uint16_get_lsb`

```c
static NEXUS_INLINE boolean nexus_bits_uint16_get_lsb(uint16 value, uint32 bit_index);
```

read a uint16 bit; index 0 is the LSB.

### `nexus_bits_uint16_set_lsb`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_set_lsb(uint16 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint16 bit; index 0 is the LSB.

### `nexus_bits_uint32_get_lsb`

```c
static NEXUS_INLINE boolean nexus_bits_uint32_get_lsb(uint32 value, uint32 bit_index);
```

read a uint32 bit; index 0 is the LSB.

### `nexus_bits_uint32_set_lsb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_set_lsb(uint32 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint32 bit; index 0 is the LSB.

### `nexus_bits_uint64_get_lsb`

```c
static NEXUS_INLINE boolean nexus_bits_uint64_get_lsb(uint64 value, uint32 bit_index);
```

read a uint64 bit; index 0 is the LSB.

### `nexus_bits_uint64_set_lsb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_set_lsb(uint64 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint64 bit; index 0 is the LSB.

### `nexus_bits_uint_large_get_lsb`

```c
static NEXUS_INLINE boolean nexus_bits_uint_large_get_lsb(uint_large value, uint32 bit_index);
```

read a uint_large bit; index 0 is the LSB.

### `nexus_bits_uint_large_set_lsb`

```c
static NEXUS_INLINE uint_large nexus_bits_uint_large_set_lsb(uint_large value, uint32 bit_index, boolean bit_value);
```

set or clear a uint_large bit; index 0 is the LSB.

### `nexus_bits_uint8_get_msb`

```c
static NEXUS_INLINE boolean nexus_bits_uint8_get_msb(uint8 value, uint32 bit_index);
```

read a uint8 bit; index 0 is the MSB.

### `nexus_bits_uint8_set_msb`

```c
static NEXUS_INLINE uint8 nexus_bits_uint8_set_msb(uint8 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint8 bit; index 0 is the MSB.

### `nexus_bits_uint16_get_msb`

```c
static NEXUS_INLINE boolean nexus_bits_uint16_get_msb(uint16 value, uint32 bit_index);
```

read a uint16 bit; index 0 is the MSB.

### `nexus_bits_uint16_set_msb`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_set_msb(uint16 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint16 bit; index 0 is the MSB.

### `nexus_bits_uint32_get_msb`

```c
static NEXUS_INLINE boolean nexus_bits_uint32_get_msb(uint32 value, uint32 bit_index);
```

read a uint32 bit; index 0 is the MSB.

### `nexus_bits_uint32_set_msb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_set_msb(uint32 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint32 bit; index 0 is the MSB.

### `nexus_bits_uint64_get_msb`

```c
static NEXUS_INLINE boolean nexus_bits_uint64_get_msb(uint64 value, uint32 bit_index);
```

read a uint64 bit; index 0 is the MSB.

### `nexus_bits_uint64_set_msb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_set_msb(uint64 value, uint32 bit_index, boolean bit_value);
```

set or clear a uint64 bit; index 0 is the MSB.

### `nexus_bits_uint_large_get_msb`

```c
static NEXUS_INLINE boolean nexus_bits_uint_large_get_msb(uint_large value, uint32 bit_index);
```

read a uint_large bit; index 0 is the MSB.

### `nexus_bits_uint_large_set_msb`

```c
static NEXUS_INLINE uint_large nexus_bits_uint_large_set_msb(uint_large value, uint32 bit_index, boolean bit_value);
```

set or clear a uint_large bit; index 0 is the MSB.

## SUB-WORD PACKING & UNPACKING

### `nexus_bits_uint16_lo_u8`

```c
static NEXUS_INLINE uint8 nexus_bits_uint16_lo_u8(uint16 value);
```

### `nexus_bits_uint16_hi_u8`

```c
static NEXUS_INLINE uint8 nexus_bits_uint16_hi_u8(uint16 value);
```

### `nexus_bits_uint32_lo_u16`

```c
static NEXUS_INLINE uint16 nexus_bits_uint32_lo_u16(uint32 value);
```

### `nexus_bits_uint32_hi_u16`

```c
static NEXUS_INLINE uint16 nexus_bits_uint32_hi_u16(uint32 value);
```

### `nexus_bits_uint64_lo_u32`

```c
static NEXUS_INLINE uint32 nexus_bits_uint64_lo_u32(uint64 value);
```

### `nexus_bits_uint64_hi_u32`

```c
static NEXUS_INLINE uint32 nexus_bits_uint64_hi_u32(uint64 value);
```

### `nexus_bits_uint16_pack_2u8_lsb`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_pack_2u8_lsb(uint8 b0, uint8 b1);
```

### `nexus_bits_uint16_pack_2u8_msb`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_pack_2u8_msb(uint8 b0, uint8 b1);
```

### `nexus_bits_uint16_unpack_2u8_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint16_unpack_2u8_lsb(uint16 value, uint8 *out_b0, uint8 *out_b1);
```

### `nexus_bits_uint16_unpack_2u8_msb`

```c
static NEXUS_INLINE void nexus_bits_uint16_unpack_2u8_msb(uint16 value, uint8 *out_b0, uint8 *out_b1);
```

### `nexus_bits_uint32_pack_2u16_lsb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_pack_2u16_lsb(uint16 w0, uint16 w1);
```

### `nexus_bits_uint32_pack_2u16_msb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_pack_2u16_msb(uint16 w0, uint16 w1);
```

### `nexus_bits_uint32_unpack_2u16_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint32_unpack_2u16_lsb(uint32 value, uint16 *out_w0, uint16 *out_w1);
```

### `nexus_bits_uint32_unpack_2u16_msb`

```c
static NEXUS_INLINE void nexus_bits_uint32_unpack_2u16_msb(uint32 value, uint16 *out_w0, uint16 *out_w1);
```

### `nexus_bits_uint32_pack_4u8_lsb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_pack_4u8_lsb(uint8 b0, uint8 b1, uint8 b2, uint8 b3);
```

### `nexus_bits_uint32_pack_4u8_msb`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_pack_4u8_msb(uint8 b0, uint8 b1, uint8 b2, uint8 b3);
```

### `nexus_bits_uint32_unpack_4u8_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint32_unpack_4u8_lsb(uint32 value, uint8 *out_b0, uint8 *out_b1, uint8 *out_b2, uint8 *out_b3);
```

### `nexus_bits_uint32_unpack_4u8_msb`

```c
static NEXUS_INLINE void nexus_bits_uint32_unpack_4u8_msb(uint32 value, uint8 *out_b0, uint8 *out_b1, uint8 *out_b2, uint8 *out_b3);
```

### `nexus_bits_uint64_pack_2u32_lsb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_pack_2u32_lsb(uint32 d0, uint32 d1);
```

### `nexus_bits_uint64_pack_2u32_msb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_pack_2u32_msb(uint32 d0, uint32 d1);
```

### `nexus_bits_uint64_unpack_2u32_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint64_unpack_2u32_lsb(uint64 value, uint32 *out_d0, uint32 *out_d1);
```

### `nexus_bits_uint64_unpack_2u32_msb`

```c
static NEXUS_INLINE void nexus_bits_uint64_unpack_2u32_msb(uint64 value, uint32 *out_d0, uint32 *out_d1);
```

### `nexus_bits_uint64_pack_4u16_lsb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_pack_4u16_lsb(uint16 w0, uint16 w1, uint16 w2, uint16 w3);
```

### `nexus_bits_uint64_pack_4u16_msb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_pack_4u16_msb(uint16 w0, uint16 w1, uint16 w2, uint16 w3);
```

### `nexus_bits_uint64_unpack_4u16_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint64_unpack_4u16_lsb(uint64 value, uint16 *out_w0, uint16 *out_w1, uint16 *out_w2,
                                                           uint16 *out_w3);
```

### `nexus_bits_uint64_unpack_4u16_msb`

```c
static NEXUS_INLINE void nexus_bits_uint64_unpack_4u16_msb(uint64 value, uint16 *out_w0, uint16 *out_w1, uint16 *out_w2,
                                                           uint16 *out_w3);
```

### `nexus_bits_uint64_pack_8u8_lsb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_pack_8u8_lsb(uint8 b0, uint8 b1, uint8 b2, uint8 b3,
                                                          uint8 b4, uint8 b5, uint8 b6, uint8 b7);
```

### `nexus_bits_uint64_pack_8u8_msb`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_pack_8u8_msb(uint8 b0, uint8 b1, uint8 b2, uint8 b3,
                                                          uint8 b4, uint8 b5, uint8 b6, uint8 b7);
```

### `nexus_bits_uint64_unpack_8u8_lsb`

```c
static NEXUS_INLINE void nexus_bits_uint64_unpack_8u8_lsb(uint64 value, uint8 *out_b0, uint8 *out_b1, uint8 *out_b2, uint8 *out_b3,
                                                          uint8 *out_b4, uint8 *out_b5, uint8 *out_b6, uint8 *out_b7);
```

### `nexus_bits_uint64_unpack_8u8_msb`

```c
static NEXUS_INLINE void nexus_bits_uint64_unpack_8u8_msb(uint64 value, uint8 *out_b0, uint8 *out_b1, uint8 *out_b2, uint8 *out_b3,
                                                          uint8 *out_b4, uint8 *out_b5, uint8 *out_b6, uint8 *out_b7);
```

### `nexus_bits_uint64_clear_lowest_set`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_clear_lowest_set(uint64 value);
```

### `nexus_bits_uint64_trailing_zeros`

```c
static NEXUS_INLINE uint32 nexus_bits_uint64_trailing_zeros(uint64 value);
```

### `nexus_bits_uint64_popcount`

```c
static NEXUS_INLINE uint32 nexus_bits_uint64_popcount(uint64 value);
```

### `nexus_bits_uint32_clear_lowest_set`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_clear_lowest_set(uint32 value);
```

### `nexus_bits_uint32_popcount`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_popcount(uint32 value);
```

### `nexus_bits_uint32_trailing_zeros`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_trailing_zeros(uint32 value);
```

### `nexus_bits_uint32_leading_zeros`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_leading_zeros(uint32 value);
```

### `nexus_bits_uint64_leading_zeros`

```c
static NEXUS_INLINE uint32 nexus_bits_uint64_leading_zeros(uint64 value);
```

### `nexus_uint128_word_multiply`

```c
static NEXUS_INLINE uint64 nexus_uint128_word_multiply(uint64 left, uint64 right, uint64 *out_high);
```

the 128-bit product of two words: returns the low word, stores the high.

one instruction on 64-bit compilers, four 32-bit products elsewhere.

**Complexity:** O(1).

### `nexus_uint128_word_divide`

```c
static NEXUS_INLINE uint64 nexus_uint128_word_divide(uint64 high, uint64 low, uint64 divisor, uint64 *remainder);
```

divide the 128-bit value high:low by divisor, returning the quotient.

**Params:**

- `remainder` where the rest goes

**Errors:** asserts unless high \< divisor, which keeps the quotient within a word.

**Complexity:** O(1); a hardware division on x86-64.

### `nexus_bits_uint64_reverse`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_reverse(uint64 value);
```

### `nexus_bits_uint32_reverse`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_reverse(uint32 value);
```

### `nexus_bits_uint16_reverse`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_reverse(uint16 value);
```

### `nexus_bits_uint8_reverse`

```c
static NEXUS_INLINE uint8 nexus_bits_uint8_reverse(uint8 value);
```

### `nexus_bits_uint_large_reverse`

```c
static NEXUS_INLINE uint_large nexus_bits_uint_large_reverse(uint_large value);
```

### `nexus_bits_uint8_reverse_low`

```c
static NEXUS_INLINE uint8 nexus_bits_uint8_reverse_low(uint8 value, uint32 bit_count);
```

### `nexus_bits_uint16_reverse_low`

```c
static NEXUS_INLINE uint16 nexus_bits_uint16_reverse_low(uint16 value, uint32 bit_count);
```

### `nexus_bits_uint32_reverse_low`

```c
static NEXUS_INLINE uint32 nexus_bits_uint32_reverse_low(uint32 value, uint32 bit_count);
```

### `nexus_bits_uint64_reverse_low`

```c
static NEXUS_INLINE uint64 nexus_bits_uint64_reverse_low(uint64 value, uint32 bit_count);
```

### `nexus_bits_uint_large_reverse_low`

```c
static NEXUS_INLINE uint_large nexus_bits_uint_large_reverse_low(uint_large value, uint32 bit_count);
```

## DATA STRUCTURES

compares two elements for sorting and priority ordering.

**Params:**

- `left/right` borrowed element_size-byte objects; user_data is caller context

**Returns:** a negative value for left-before-right, zero for equal, positive for after.

### `nexus_data_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_shuffle(void *data, uint_large element_size, uint_large count, NexusRandomGenerator *generator);
```

shuffles count tightly packed array elements in place.

Descending Fisher-Yates with unbiased 64-bit bounded draws from generator.
Uniform independent draws give every permutation equal probability. The
generator's quality is preserved; no generator is seeded internally.
Zero or one element consumes no randomness. On generator exhaustion,
completed swaps remain: data is a valid, partially shuffled permutation.
Replaying the same generator bytes and input produces the same permutation
across word sizes. Sampling rejects draws as documented by the bounded API.

**Params:**

- `data` borrowed writable storage; NULL only when count is zero
- `element_size` positive byte width; count \* element_size must fit uint_large
- `generator` borrowed initialized state; must not overlap data

**Ownership:**

Storage and generator state remain caller-owned; neither is retained.
Slot addresses stay valid but may denote different elements. Pointer-valued
elements are moved verbatim; pointees are never moved or released.

**Errors:**

NULL data with nonzero count, zero element_size, byte-size overflow, or
NULL generator is a programmer error (asserts).
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes storage and shared mutable generator state.

**Complexity:**

Expected O(count \* element_size) time and O(1) extra storage; no workspace
allocation. Rejection has no fixed draw limit; failure forwarding uses the
error pool.

**See:** nexus_random_generator_initialize_pcg32

**Example:**

```c
NexusRandomGenerator generator;
NexusError *error;
nexus_random_generator_initialize_pcg32(&generator, 42U, 54U);
error = nexus_data_shuffle(values, NEXUS_SIZEOF(values[0]), count, &generator);
```

### `NexusDataArray`

```c
typedef struct NexusDataArray {
  byte      *data;
  uint_large element_size;
  uint_large capacity;
} NexusDataArray;
```

a borrowed fixed-capacity view over equally sized elements.

NexusDataArray deliberately has no logical length and no append/pop API.
Every slot in \[0, capacity) is addressable. It never allocates, grows, owns,
initializes, or destroys element storage.

**Ownership:** data remains caller-owned and must outlive the view and every subview.

**Thread-safety:** synchronization follows the borrowed storage.

### `nexus_data_array_view_create`

```c
extern NexusDataArray nexus_data_array_view_create(void *data, uint_large element_size, uint_large capacity);
```

constructs a borrowed array view.

**Returns:** a view with no ownership or logical length.

**Errors:** NULL data with nonzero capacity or zero element_size is a programmer error.

### `nexus_data_array_subview`

```c
extern NexusDataArray nexus_data_array_subview(NexusDataArray array, uint_large offset, uint_large count);
```

returns a borrowed subview of array covering count elements at offset.

**Returns:** a view over the selected slots; storage remains owned by the original caller.

**Errors:** a range outside array is a programmer error.

### `nexus_data_array_at`

```c
extern void *nexus_data_array_at(NexusDataArray *array, uint_large index);
```

returns a mutable pointer to the element at index.

**Returns:** borrowed pointer to the slot.

**Ownership:** borrowed; invalid when the underlying storage lifetime ends.

**Errors:** NULL storage or index outside capacity is a programmer error.

### `nexus_data_array_at_const`

```c
extern const void *nexus_data_array_at_const(const NexusDataArray *array, uint_large index);
```

returns a const pointer to the element at index.

**Returns:** borrowed pointer to the slot.

**Ownership:** borrowed; invalid when the underlying storage lifetime ends.

**Errors:** NULL storage or index outside capacity is a programmer error.

### `nexus_data_array_data_get`

```c
extern void *nexus_data_array_data_get(NexusDataArray *array);
```

returns a mutable pointer to the first slot of array's contiguous storage.

the capacity slots are tightly packed, element_size bytes apart, so the result may be
handed to any API expecting a plain C array of capacity elements (e.g. Vulkan). Prefer this to
&at(0), which only works by accident of layout.

**Returns:** borrowed pointer, or NULL when array has no storage (capacity zero).

**Ownership:** borrowed; invalid when the underlying storage lifetime ends.

**Errors:** NULL array is a programmer error.

### `nexus_data_array_data_get_const`

```c
extern const void *nexus_data_array_data_get_const(const NexusDataArray *array);
```

returns a const pointer to the first slot of array's contiguous storage.

see nexus_data_array_data_get.

**Returns:** borrowed pointer, or NULL when array has no storage (capacity zero).

**Ownership:** borrowed; invalid when the underlying storage lifetime ends.

**Errors:** NULL array is a programmer error.

### `nexus_data_array_set`

```c
extern void nexus_data_array_set(NexusDataArray *array, uint_large index, const void *element);
```

copies element into the slot at index.

**Params:**

- `element` borrowed element_size bytes; copied into the view

**Errors:** NULL arguments or index outside capacity is a programmer error.

### `nexus_data_array_get`

```c
extern void nexus_data_array_get(const NexusDataArray *array, uint_large index, void *out_element);
```

copies the slot at index into out_element.

**Params:**

- `out_element` out buffer of element_size bytes

**Errors:** NULL arguments or index outside capacity is a programmer error.

### `nexus_data_array_set_pointer`

```c
extern void nexus_data_array_set_pointer(NexusDataArray *array, uint_large index, const void *pointer);
```

stores pointer itself in a pointer-sized array slot.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL array/storage, non-pointer-sized elements, or index outside capacity asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_array_pointer_at`

```c
extern void *nexus_data_array_pointer_at(const NexusDataArray *array, uint_large index);
```

returns the pointer value stored at index.

**Returns:** stored pointer value, including NULL; not the slot address.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL array/storage, non-pointer-sized elements, or index outside capacity asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_array_reverse`

```c
extern void nexus_data_array_reverse(NexusDataArray *array);
```

reverses every element in array in place.

**Errors:** NULL array or invalid array storage is a programmer error (asserts).

**Complexity:** O(capacity) time and O(1) storage.

### `nexus_data_array_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_array_shuffle(NexusDataArray *array, NexusRandomGenerator *generator);
```

shuffles array in place using the caller's random generator.

Shuffles all capacity slots. Use a subview to shuffle a selected range.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Array storage is borrowed; slots may denote different elements.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL array, or invalid storage, zero element_size, byte-size overflow,
or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(capacity \* element_size) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_array_sort`

```c
extern void nexus_data_array_sort(NexusDataArray *array, NexusDataCompareFunction *compare, void *user_data);
```

sorts every element in array in place using an unstable introsort.

Introsort combines median-of-three quicksort, insertion sort for small
partitions, and a heapsort depth fallback, guaranteeing O(n log n) worst-case
comparisons without allocation or recursion.

**Errors:** NULL array/comparator or invalid array storage is a programmer error.

**Complexity:** O(n log n) worst-case time and O(log n) fixed stack storage.

### `nexus_data_array_binary_search`

```c
extern boolean nexus_data_array_binary_search(const NexusDataArray *array, const void *key, NexusDataCompareFunction *compare, void *user_data,
                                              uint_large *out_index);
```

binary-searches a sorted array for key.

**Params:**

- `out_index` nullable; receives the matching index, or insertion index when absent

**Returns:** TRUE when an equal element exists.

**Errors:** NULL array/key/comparator or invalid array storage is a programmer error.

**Complexity:** O(log n).

### `nexus_data_int8_compare`

```c
static NEXUS_INLINE int32 nexus_data_int8_compare(const void *left, const void *right, void *user_data);
```

nexus_data_int32_compare and its siblings order two numbers ascending, as NexusDataCompareFunctions.

One per standard number type, for nexus_data_array_sort and nexus_data_array_binary_search. Each element is
a number of the named type, or a struct whose first member is one. The reals put NaN after every number, any
two NaNs equal, and take -0 and 0 as equal.

**Params:**

- `user_data` unused; may be NULL

**Returns:** below 0 when left sorts first, 0 when they are equal, above 0 when right sorts first.

**Errors:** NULL left or right is a programmer error (asserts).

### `nexus_data_int16_compare`

```c
static NEXUS_INLINE int32 nexus_data_int16_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_int32_compare`

```c
static NEXUS_INLINE int32 nexus_data_int32_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_int64_compare`

```c
static NEXUS_INLINE int32 nexus_data_int64_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_uint8_compare`

```c
static NEXUS_INLINE int32 nexus_data_uint8_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_uint16_compare`

```c
static NEXUS_INLINE int32 nexus_data_uint16_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_uint32_compare`

```c
static NEXUS_INLINE int32 nexus_data_uint32_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_uint64_compare`

```c
static NEXUS_INLINE int32 nexus_data_uint64_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_real32_compare`

```c
static NEXUS_INLINE int32 nexus_data_real32_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_real64_compare`

```c
static NEXUS_INLINE int32 nexus_data_real64_compare(const void *left, const void *right, void *user_data);
```

### `nexus_data_uint32_find`

```c
extern uint_large nexus_data_uint32_find(const uint32 *values, uint_large count, uint32 value);
```

nexus_data_uint32_find gives the index of the first of count numbers equal to value.

**Returns:** that index, from 0, or count when there is none.

**Ownership:** borrows values for the call.

**Errors:** NULL values with a count above 0 is a programmer error (asserts).

**Complexity:** O(count).

**See:** nexus_memory_bytes_find, nexus_data_array_binary_search

### `nexus_data_uint16_find`

Summary: nexus_data_uint32_find for uint16.

```c
extern uint_large nexus_data_uint16_find(const uint16 *values, uint_large count, uint16 value);
```

### `nexus_data_uint64_find`

Summary: nexus_data_uint32_find for uint64.

```c
extern uint_large nexus_data_uint64_find(const uint64 *values, uint_large count, uint64 value);
```

### `nexus_data_uint8_find`

Summary: nexus_data_uint32_find for uint8.

```c
static NEXUS_INLINE uint_large nexus_data_uint8_find(const uint8 *values, uint_large count, uint8 value);
```

### `nexus_data_int8_find`

Summary: nexus_data_uint32_find for int8.

```c
static NEXUS_INLINE uint_large nexus_data_int8_find(const int8 *values, uint_large count, int8 value);
```

### `nexus_data_int16_find`

Summary: nexus_data_uint32_find for int16.

```c
static NEXUS_INLINE uint_large nexus_data_int16_find(const int16 *values, uint_large count, int16 value);
```

### `nexus_data_int32_find`

Summary: nexus_data_uint32_find for int32.

```c
static NEXUS_INLINE uint_large nexus_data_int32_find(const int32 *values, uint_large count, int32 value);
```

### `nexus_data_int64_find`

Summary: nexus_data_uint32_find for int64.

```c
static NEXUS_INLINE uint_large nexus_data_int64_find(const int64 *values, uint_large count, int64 value);
```

### `nexus_data_keys_radix_sort`

```c
extern void nexus_data_keys_radix_sort(uint64 *keys, uint32 *values, uint_large count, uint64 *scratch_keys, uint32 *scratch_values);
```

stably sorts count 64-bit keys ascending with an LSD radix sort, moving a parallel 32-bit value (typically an index into the caller's item array) with each key.

Sorting (key, index) pairs instead of wide items keeps every pass over 12 bytes per element; the caller then reads its items in the sorted index order.
All eight byte histograms are built in one read of the keys, and any byte position on which every key agrees is skipped, so keys that only use a few
bytes cost proportionally fewer passes. Equal keys keep their original relative order.

**Params:**

- `keys` count keys, sorted in place
- `values` count values, permuted together with keys
- `scratch_keys` count keys of caller-owned storage, overwritten
- `scratch_values` count values of caller-owned storage, overwritten

**Ownership:** nothing is allocated; all four arrays remain caller-owned and must not overlap.

**Errors:** NULL arrays with a nonzero count, or a count above UINT32_MAX, are programmer errors (asserts).

**Complexity:** O(n) time (at most 8 passes) and O(n) caller-provided scratch.

### `nexus_data_keys_real64_get`

```c
static NEXUS_INLINE uint64 nexus_data_keys_real64_get(real64 value);
```

the key under which nexus_data_keys_radix_sort puts a real64 in numeric order.

Ascending keys run from -infinity through the negatives, -0, +0 and the
positives to +infinity. A NaN sorts to the end its sign bit names. Complement
the key to sort descending.

**Thread-safety:** safe.

### `NexusDataBitset`

```c
typedef struct NexusDataBitset {
  uint32    *words;
  uint_large bit_count;
} NexusDataBitset;
```

a borrowed fixed-width set of bit_count bits over caller-owned 32-bit words.

Like NexusDataArray, a bitset never allocates, grows, owns, or destroys its storage; the
caller supplies NEXUS_DATA_BITSET_WORD_COUNT(bit_count) words. Because the storage is plain
words, a set can live by value inside a larger struct (a configuration, a candidate record),
be copied with a plain struct copy, and be zero-initialized into the empty set; a view is made
over it on demand. Bits at or past bit_count in the last word are ignored by every query, so
stale tail bits never change a result.

**Ownership:** words remains caller-owned and must outlive the view.

**Thread-safety:** synchronization follows the borrowed storage.

### `NEXUS_DATA_BITSET_WORD_BITS`

```c
#define NEXUS_DATA_BITSET_WORD_BITS 32U
```

### `NEXUS_DATA_BITSET_WORD_COUNT`

Number of uint32 words needed to hold bit_count bits; usable in array bounds.

```c
#define NEXUS_DATA_BITSET_WORD_COUNT(bit_count) (((bit_count) + (NEXUS_DATA_BITSET_WORD_BITS - 1U)) / NEXUS_DATA_BITSET_WORD_BITS)
```

### `nexus_data_bitset_view_create`

```c
extern NexusDataBitset nexus_data_bitset_view_create(uint32 *words, uint_large bit_count);
```

constructs a borrowed bitset view over words.

the storage is not modified; call nexus_data_bitset_clear_all for an empty set.

**Returns:** a view with no ownership.

**Errors:** NULL words with nonzero bit_count is a programmer error.

### `nexus_data_bitset_clear_all`

```c
extern void nexus_data_bitset_clear_all(NexusDataBitset *bitset);
```

sets every bit in bitset to 0.

**Errors:** NULL bitset is a programmer error.

**Complexity:** O(bit_count / 32).

### `nexus_data_bitset_count`

```c
extern uint_large nexus_data_bitset_count(const NexusDataBitset *bitset);
```

returns how many bits in bitset are 1.

**Errors:** NULL bitset is a programmer error.

**Complexity:** O(bit_count / 32) words, O(set bits) per word.

### `nexus_data_bitset_is_subset`

```c
extern boolean nexus_data_bitset_is_subset(const NexusDataBitset *subset, const NexusDataBitset *superset);
```

tells whether every bit set in subset is also set in superset.

the empty set is a subset of every set. Both views must have the same bit_count.

**Returns:** TRUE when subset is contained in superset.

**Errors:** NULL arguments or differing bit_count is a programmer error.

**Complexity:** O(bit_count / 32).

### `nexus_data_bitset_equals`

```c
extern boolean nexus_data_bitset_equals(const NexusDataBitset *left, const NexusDataBitset *right);
```

tells whether left and right hold exactly the same bits.

**Errors:** NULL arguments or differing bit_count is a programmer error.

**Complexity:** O(bit_count / 32).

### `nexus_data_bitset_union_into`

```c
extern void nexus_data_bitset_union_into(NexusDataBitset *destination, const NexusDataBitset *source);
```

destination |= source.

**Errors:** NULL arguments or differing bit_count is a programmer error. Aliasing is allowed.

**Complexity:** O(bit_count / 32).

### `nexus_data_bitset_intersect_into`

```c
extern void nexus_data_bitset_intersect_into(NexusDataBitset *destination, const NexusDataBitset *source);
```

destination &= source.

**Errors:** NULL arguments or differing bit_count is a programmer error. Aliasing is allowed.

**Complexity:** O(bit_count / 32).

### `nexus_data_bitset_difference_into`

```c
extern void nexus_data_bitset_difference_into(NexusDataBitset *destination, const NexusDataBitset *source);
```

destination &= ~source (removes from destination every bit set in source).

**Errors:** NULL arguments or differing bit_count is a programmer error. Aliasing is allowed.

**Complexity:** O(bit_count / 32).

### `nexus_data_bitset_set`

```c
static NEXUS_INLINE void nexus_data_bitset_set(NexusDataBitset *bitset, uint_large index);
```

sets the bit at index to 1.

**Errors:** NULL bitset or index outside bit_count is a programmer error.

### `nexus_data_bitset_clear`

```c
static NEXUS_INLINE void nexus_data_bitset_clear(NexusDataBitset *bitset, uint_large index);
```

sets the bit at index to 0.

**Errors:** NULL bitset or index outside bit_count is a programmer error.

### `nexus_data_bitset_test`

```c
static NEXUS_INLINE boolean nexus_data_bitset_test(const NexusDataBitset *bitset, uint_large index);
```

tells whether the bit at index is 1.

**Returns:** TRUE when the bit is set.

**Errors:** NULL bitset or index outside bit_count is a programmer error.

### `NexusDataList`, `NexusDataStack`, `NexusDataQueue`, `NexusDataRingBuffer` and 2 more

```c
typedef struct NexusDataList          NexusDataList;
typedef struct NexusDataStack         NexusDataStack;
typedef struct NexusDataQueue         NexusDataQueue;
typedef struct NexusDataRingBuffer    NexusDataRingBuffer;
typedef struct NexusDataPriorityQueue NexusDataPriorityQueue;
typedef struct NexusDataHashMap       NexusDataHashMap;
```

### `nexus_data_list_create`

```c
extern NexusDataList *nexus_data_list_create(uint_large element_size, uint_large initial_capacity);
```

creates an owning contiguous list with logical length zero.

capacity grows geometrically. All element addresses may change on
append, insert, or reserve; indices remain stable until structural edits.

**Params:**

- `element_size` fixed byte width of every element

**Returns:** an owned list released by nexus_data_list_destroy.

**See:** nexus_data_list_create_in_arena, for a list that lives as long as an arena

**Errors:** zero element_size or allocation overflow is a programmer error (asserts).

### `nexus_data_list_destroy`

```c
extern void nexus_data_list_destroy(NexusDataList *list);
```

destroys list and releases its owned storage.

**Params:**

- `list` owned list; NULL is accepted as a no-op

**Ownership:** consumes the list handle and all element storage it owns.

### `nexus_data_list_length_get`

```c
extern uint_large nexus_data_list_length_get(const NexusDataList *list);
```

returns list's current logical element count.

**Returns:** number of initialized logical elements.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_element_size_get`

```c
extern uint_large nexus_data_list_element_size_get(const NexusDataList *list);
```

returns the size in bytes of one element, as given to nexus_data_list_create.

**Returns:** the element size; callers that write elements through an uninitialized slot use it to check their type fits.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_capacity_get`

```c
extern uint_large nexus_data_list_capacity_get(const NexusDataList *list);
```

returns list's allocated element capacity.

**Returns:** number of element slots available before growth.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_reserve`

```c
extern void nexus_data_list_reserve(NexusDataList *list, uint_large minimum_capacity);
```

grows list so at least minimum_capacity elements fit.

**Errors:** NULL list or an unrepresentable allocation size is a programmer error (asserts).

### `nexus_data_list_at`

```c
extern void *nexus_data_list_at(NexusDataList *list, uint_large index);
```

returns a mutable borrowed pointer to list\[index\].

**Returns:** pointer invalidated by a structural edit or destroy.

**Ownership:** pointer remains owned by list.

**Errors:** NULL list or index outside length is a programmer error (asserts).

### `nexus_data_list_at_const`

```c
extern const void *nexus_data_list_at_const(const NexusDataList *list, uint_large index);
```

returns a const borrowed pointer to list\[index\].

**Returns:** pointer invalidated by a structural edit or destroy.

**Ownership:** pointer remains owned by list.

**Errors:** NULL list or index outside length is a programmer error (asserts).

### `nexus_data_list_data_get`

```c
extern void *nexus_data_list_data_get(NexusDataList *list);
```

returns a mutable pointer to the first element of list's contiguous storage.

the length elements are tightly packed, element_size bytes apart, so the result may
be handed to any API expecting a plain C array of length elements (e.g. Vulkan). Prefer this to
&at(0), which only works by accident of layout.

**Returns:**

pointer valid for length elements, invalidated by a structural edit or destroy; NULL
when the list has no storage yet.

**Ownership:** pointer remains owned by list.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_data_get_const`

```c
extern const void *nexus_data_list_data_get_const(const NexusDataList *list);
```

returns a const pointer to the first element of list's contiguous storage.

see nexus_data_list_data_get.

**Returns:**

pointer valid for length elements, invalidated by a structural edit or destroy; NULL
when the list has no storage yet.

**Ownership:** pointer remains owned by list.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_append_pointer`

```c
extern void *nexus_data_list_append_pointer(NexusDataList *list, const void *pointer);
```

appends pointer itself (not the bytes it points to) to a list of pointers.

for lists created with an element_size of NEXUS_EFFECTIVE_POINTER_SIZE_BYTES. The
pointee is not copied or owned, so string literals and other long-lived objects are the usual
use. Together with nexus_data_list_data_get_const this builds arrays like Vulkan's
const char \*const \* name lists without a temporary pointer variable.

**Params:**

- `pointer` stored verbatim; may be NULL

**Returns:** mutable borrowed slot holding the pointer, invalidated by a later structural edit.

**Errors:** NULL list or a list whose element_size is not pointer-sized is a programmer error (asserts).

### `nexus_data_list_pointer_at`

```c
extern void *nexus_data_list_pointer_at(const NexusDataList *list, uint_large index);
```

returns the pointer stored at index in a list of pointers.

**Returns:** the stored pointer value (not a pointer to the slot).

**Errors:** NULL list, a list whose element_size is not pointer-sized, or index outside length is a programmer error (asserts).

### `nexus_data_list_append`

```c
extern void *nexus_data_list_append(NexusDataList *list, const void *element);
```

appends element and returns its mutable borrowed slot.

**Params:**

- `element` borrowed element_size bytes; copied before return

**Returns:** pointer to the appended slot, invalidated by a later structural edit.

**Errors:** NULL list/element or allocation overflow is a programmer error (asserts).

### `nexus_data_list_append_uninitialized`

```c
extern void *nexus_data_list_append_uninitialized(NexusDataList *list);
```

appends one slot without initializing its bytes.

**Returns:** mutable borrowed slot, invalidated by a later structural edit.

**Errors:** NULL list or allocation overflow is a programmer error (asserts).

### `nexus_data_list_insert`

```c
extern void nexus_data_list_insert(NexusDataList *list, uint_large index, const void *element);
```

inserts element before index, shifting later elements right.

**Params:**

- `element` borrowed element_size bytes; may not alias list storage

**Errors:** NULL list/element, index greater than length, or allocation overflow is a programmer error (asserts).

### `nexus_data_list_remove`

```c
extern void nexus_data_list_remove(NexusDataList *list, uint_large index, void *out_element);
```

removes index and optionally copies it to out_element.

**Params:**

- `out_element` optional out buffer of element_size bytes

**Errors:** NULL list or index outside length is a programmer error (asserts).

### `nexus_data_list_pop`

```c
extern boolean nexus_data_list_pop(NexusDataList *list, void *out_element);
```

removes the last element and reports whether one existed.

**Params:**

- `out_element` optional out buffer of element_size bytes

**Returns:** TRUE when an element was removed.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_insert_pointer`

```c
extern void nexus_data_list_insert_pointer(NexusDataList *list, uint_large index, const void *pointer);
```

inserts pointer itself before index in a pointer-sized list.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:**

NULL list, non-pointer-sized elements, invalid insertion index,
or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(n) metadata shifts; may allocate on growth.

### `nexus_data_list_remove_pointer`

```c
extern void nexus_data_list_remove_pointer(NexusDataList *list, uint_large index, void **out_pointer);
```

removes index and optionally copies its stored pointer.

**Params:**

- `out_pointer` optional out; must not overlap list storage

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL list, non-pointer-sized elements, or index outside length asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(n) shifts; no allocation.

### `nexus_data_list_pop_pointer`

```c
extern boolean nexus_data_list_pop_pointer(NexusDataList *list, void **out_pointer);
```

removes the last pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap list storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL list or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_list_reverse`

```c
extern void nexus_data_list_reverse(NexusDataList *list);
```

reverses list element order in place.

Reverses logical index order. Length, capacity, and the storage
allocation are unchanged; empty and single-element lists are no-ops.

**Ownership:**

Borrows list; element slots stay allocated but may hold different
elements after reversal. Stored pointees remain caller-owned.

**Errors:** NULL list is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to list and its elements.

**Complexity:** O(n \* element_size) time and O(1) extra storage; no allocation.

### `nexus_data_list_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_list_shuffle(NexusDataList *list, NexusRandomGenerator *generator);
```

shuffles list in place using the caller's random generator.

Shuffles only live elements. Length, capacity, and allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows list; existing slots may denote different elements.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL list or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n \* element_size) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_list_clear`

```c
extern void nexus_data_list_clear(NexusDataList *list);
```

sets list length to zero while retaining allocated capacity.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_list_sort`

```c
extern void nexus_data_list_sort(NexusDataList *list, NexusDataCompareFunction *compare, void *user_data);
```

sorts all list elements with the supplied comparator.

**Params:**

- `compare` borrowed comparator; called with two element pointers

**Errors:** NULL list/comparator is a programmer error (asserts).

### `nexus_data_stack_create`

```c
extern NexusDataStack *nexus_data_stack_create(uint_large element_size, uint_large initial_capacity);
```

creates an owning growable LIFO stack.

**Params:**

- `element_size` fixed byte width of every element

**Returns:** an owned stack released by nexus_data_stack_destroy.

**Errors:** zero element_size or allocation overflow is a programmer error (asserts).

### `nexus_data_stack_destroy`

```c
extern void nexus_data_stack_destroy(NexusDataStack *stack);
```

destroys stack and releases its owned storage.

**Ownership:** consumes stack; NULL is accepted as a no-op.

### `nexus_data_stack_length_get`

```c
extern uint_large nexus_data_stack_length_get(const NexusDataStack *stack);
```

returns the number of elements currently on stack.

**Returns:** current LIFO depth.

**Errors:** NULL stack is a programmer error (asserts).

### `nexus_data_stack_data_get`

```c
extern void *nexus_data_stack_data_get(NexusDataStack *stack);
```

returns a mutable pointer to the bottom element of stack's contiguous storage (oldest first).

the depth elements are tightly packed, element_size bytes apart, so the result is a
plain C array of depth elements (oldest first).

**Returns:**

pointer valid for depth elements, invalidated by a structural edit or destroy; NULL when
the stack has no storage yet.

**Ownership:** pointer remains owned by stack.

**Errors:** NULL stack is a programmer error (asserts).

### `nexus_data_stack_data_get_const`

```c
extern const void *nexus_data_stack_data_get_const(const NexusDataStack *stack);
```

returns a const pointer to the bottom element of stack's contiguous storage (oldest first).

see nexus_data_stack_data_get.

**Returns:**

pointer valid for depth elements, invalidated by a structural edit or destroy; NULL when
the stack has no storage yet.

**Ownership:** pointer remains owned by stack.

**Errors:** NULL stack is a programmer error (asserts).

### `nexus_data_stack_push`

```c
extern void *nexus_data_stack_push(NexusDataStack *stack, const void *element);
```

pushes element and returns its mutable borrowed slot.

**Params:**

- `element` borrowed element_size bytes; copied before return

**Returns:** pointer invalidated by a later push, pop, reserve, or destroy.

**Errors:** NULL stack/element or allocation overflow is a programmer error (asserts).

### `nexus_data_stack_push_uninitialized`

```c
extern void *nexus_data_stack_push_uninitialized(NexusDataStack *stack);
```

pushes one slot without initializing its bytes.

initialize all element_size bytes before the slot is read or popped.

**Returns:** mutable borrowed slot, invalidated by a later push, pop, reserve, or destroy.

**Ownership:** slot remains stack-owned.

**Errors:** NULL stack or allocation overflow is a programmer error (asserts).

### `nexus_data_stack_pop`

```c
extern boolean nexus_data_stack_pop(NexusDataStack *stack, void *out_element);
```

pops the top element and reports whether one existed.

**Params:**

- `out_element` optional out buffer of element_size bytes

**Returns:** TRUE when an element was removed.

**Errors:** NULL stack is a programmer error (asserts).

### `nexus_data_stack_peek`

```c
extern void *nexus_data_stack_peek(NexusDataStack *stack);
```

returns the top element without removing it, or NULL when empty.

**Returns:** borrowed pointer invalidated by a later structural edit.

**Ownership:** pointer remains owned by stack.

**Errors:** NULL stack is a programmer error (asserts).

### `nexus_data_stack_push_pointer`

```c
extern void *nexus_data_stack_push_pointer(NexusDataStack *stack, const void *pointer);
```

pushes pointer itself into a pointer-sized container.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** borrowed pointer slot; invalidated by a later structural edit.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL stack, non-pointer-sized elements, or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) amortized; may allocate on growth.

### `nexus_data_stack_pop_pointer`

```c
extern boolean nexus_data_stack_pop_pointer(NexusDataStack *stack, void **out_pointer);
```

pops the next pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap stack storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL stack or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_stack_peek_pointer`

```c
extern void *nexus_data_stack_peek_pointer(NexusDataStack *stack);
```

returns the next stored pointer without removing it.

use length_get or pop_pointer to distinguish an empty container
from a stored NULL.

**Returns:** stored pointer value; NULL means empty or a stored NULL.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL stack or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_stack_reverse`

```c
extern void nexus_data_stack_reverse(NexusDataStack *stack);
```

reverses stack element order in place.

Reverses the current pop order; the bottom element becomes the top.
Length, capacity, and the storage allocation are unchanged.

**Ownership:**

Borrows stack; element slots stay allocated but may hold different
elements after reversal. Stored pointees remain caller-owned.

**Errors:** NULL stack is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to stack and its elements.

**Complexity:** O(n \* element_size) time and O(1) extra storage; no allocation.

### `nexus_data_stack_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_stack_shuffle(NexusDataStack *stack, NexusRandomGenerator *generator);
```

shuffles stack in place using the caller's random generator.

Shuffles the live bottom-to-top sequence, changing future pop order.
Length, capacity, and storage allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows stack; existing slots may denote different elements.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL stack or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n \* element_size) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_stack_clear`

```c
extern void nexus_data_stack_clear(NexusDataStack *stack);
```

removes all elements while retaining stack capacity.

**Errors:** NULL stack is a programmer error (asserts).

### `nexus_data_queue_create`

```c
extern NexusDataQueue *nexus_data_queue_create(uint_large element_size, uint_large initial_capacity);
```

creates an owning growable FIFO queue backed by a circular array.

**Params:**

- `element_size` fixed byte width of every element

**Returns:** an owned queue released by nexus_data_queue_destroy.

**Errors:** zero element_size or allocation overflow is a programmer error (asserts).

### `nexus_data_queue_destroy`

```c
extern void nexus_data_queue_destroy(NexusDataQueue *queue);
```

destroys queue and releases its owned storage.

**Ownership:** consumes queue; NULL is accepted as a no-op.

### `nexus_data_queue_length_get`

```c
extern uint_large nexus_data_queue_length_get(const NexusDataQueue *queue);
```

returns the number of elements currently queued.

**Returns:** current FIFO depth.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_queue_linearize`

```c
extern void *nexus_data_queue_linearize(NexusDataQueue *queue);
```

rearranges queue's circular storage so the oldest element sits at slot 0, and returns that pointer.

the queue wraps around its allocation, so its elements are not contiguous in FIFO order
until linearized. This rotates storage in place (no allocation) and leaves the queue fully
usable; the length elements then form a plain C array, front-to-back. Mutates the queue, so
there is no const form.

**Returns:**

pointer valid for length elements, invalidated by a structural edit or destroy, and
invalidating every earlier peek or push pointer; NULL when the queue has no storage yet.

**Ownership:** pointer remains owned by queue.

**Errors:** NULL queue is a programmer error (asserts).

**Complexity:** O(1) when already aligned at slot 0, otherwise O(capacity) time and O(1) storage.

### `nexus_data_queue_push`

```c
extern void *nexus_data_queue_push(NexusDataQueue *queue, const void *element);
```

enqueues element and returns its mutable borrowed slot.

**Params:**

- `element` borrowed element_size bytes; copied before return

**Returns:** pointer invalidated by a later push, pop, reserve, or destroy.

**Errors:** NULL queue/element or allocation overflow is a programmer error (asserts).

### `nexus_data_queue_push_uninitialized`

```c
extern void *nexus_data_queue_push_uninitialized(NexusDataQueue *queue);
```

enqueues one slot without initializing its bytes.

initialize all element_size bytes before the slot is read or popped.

**Returns:** mutable borrowed slot, invalidated by a later push, pop, reserve, linearize, or destroy.

**Ownership:** slot remains queue-owned.

**Errors:** NULL queue or allocation overflow is a programmer error (asserts).

### `nexus_data_queue_pop`

```c
extern boolean nexus_data_queue_pop(NexusDataQueue *queue, void *out_element);
```

dequeues the oldest element and reports whether one existed.

**Params:**

- `out_element` optional out buffer of element_size bytes

**Returns:** TRUE when an element was removed.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_queue_peek`

```c
extern void *nexus_data_queue_peek(NexusDataQueue *queue);
```

returns the oldest element without removing it, or NULL when empty.

**Returns:** borrowed pointer invalidated by a later structural edit.

**Ownership:** pointer remains owned by queue.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_queue_push_pointer`

```c
extern void *nexus_data_queue_push_pointer(NexusDataQueue *queue, const void *pointer);
```

enqueues a pointer value in a pointer-sized queue.

stores the pointer itself, without copying its pointee.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** borrowed pointer to the stored pointer slot, valid until a later structural edit or destroy.

**Ownership:** queue owns the slot; the pointee stays caller-owned.

**Errors:** NULL queue, non-pointer-sized elements, or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and pointees.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_queue_pop_pointer`

```c
extern boolean nexus_data_queue_pop_pointer(NexusDataQueue *queue, void **out_pointer);
```

dequeues the oldest pointer and reports whether one existed.

TRUE also reports success when the dequeued pointer is NULL.

**Params:**

- `out_pointer` optional out; receives the stored pointer on success;
  must not overlap queue-owned storage; left untouched when empty

**Returns:** TRUE if an element was removed; FALSE when empty.

**Ownership:** pointee stays caller-owned; no pointed-to resource is released.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to the container and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_queue_peek_pointer`

```c
extern void *nexus_data_queue_peek_pointer(NexusDataQueue *queue);
```

returns the oldest stored pointer without removing it.

returns the pointer value, not a pointer to its queue slot.
NULL means either an empty queue or a stored NULL; use length_get or
pop_pointer when those cases must be distinguished.

**Returns:** stored pointer value, or NULL when empty.

**Ownership:** pointee stays caller-owned; its lifetime is caller-controlled.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to the container and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_queue_reverse`

```c
extern void nexus_data_queue_reverse(NexusDataQueue *queue);
```

reverses queue element order in place.

Reverses the current pop order, including wrapped live elements.
Length, capacity, and the storage allocation are unchanged.

**Ownership:**

Borrows queue; element slots stay allocated but may hold different
elements after reversal. Stored pointees remain caller-owned.

**Errors:** NULL queue is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to queue and its elements.

**Complexity:** O(n \* element_size) time and O(1) extra storage; no allocation.

### `nexus_data_queue_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_queue_shuffle(NexusDataQueue *queue, NexusRandomGenerator *generator);
```

shuffles queue in place using the caller's random generator.

Shuffles the live pop order, including wrapped elements, without repacking.
Length, capacity, and storage allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows queue; existing slots may denote different elements.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL queue or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n \* element_size) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_queue_clear`

```c
extern void nexus_data_queue_clear(NexusDataQueue *queue);
```

removes all elements while retaining queue capacity.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_ringbuffer_create`

```c
extern NexusDataRingBuffer *nexus_data_ringbuffer_create(uint_large element_size, uint_large capacity);
```

creates an owning fixed-capacity overwrite ringbuffer.

push appends newest data; when full it overwrites the oldest slot.
Logical index zero is always the oldest retained element.

**Params:**

- `element_size` fixed byte width; capacity is never grown

**Returns:** an owned ringbuffer released by nexus_data_ringbuffer_destroy.

**Errors:** zero element_size/capacity or allocation overflow is a programmer error (asserts).

### `nexus_data_ringbuffer_destroy`

```c
extern void nexus_data_ringbuffer_destroy(NexusDataRingBuffer *ringbuffer);
```

destroys ringbuffer and releases its owned storage.

**Ownership:** consumes ringbuffer; NULL is accepted as a no-op.

### `nexus_data_ringbuffer_length_get`

```c
extern uint_large nexus_data_ringbuffer_length_get(const NexusDataRingBuffer *ringbuffer);
```

returns the number of retained elements.

**Returns:** current oldest-first length.

**Errors:** NULL ringbuffer is a programmer error (asserts).

### `nexus_data_ringbuffer_capacity_get`

```c
extern uint_large nexus_data_ringbuffer_capacity_get(const NexusDataRingBuffer *ringbuffer);
```

returns the fixed ringbuffer capacity.

**Returns:** maximum retained element count.

**Errors:** NULL ringbuffer is a programmer error (asserts).

### `nexus_data_ringbuffer_push`

```c
extern boolean nexus_data_ringbuffer_push(NexusDataRingBuffer *ringbuffer, const void *element);
```

appends element and reports whether the oldest element was overwritten.

**Params:**

- `element` borrowed element_size bytes; copied before return

**Returns:** TRUE when a full ring overwrote its oldest element.

**Errors:** NULL ringbuffer/element is a programmer error (asserts).

### `nexus_data_ringbuffer_push_uninitialized`

```c
extern void *nexus_data_ringbuffer_push_uninitialized(NexusDataRingBuffer *ringbuffer, boolean *out_overwritten);
```

appends one slot without initializing its bytes, overwriting the oldest element when full.

initialize all element_size bytes before the slot is read or popped.

**Params:**

- `out_overwritten` optional out; TRUE when a full ring overwrote its oldest element

**Returns:** mutable borrowed slot, invalidated by a later push, pop, clear, linearize, or destroy.

**Ownership:** slot remains ringbuffer-owned.

**Errors:** NULL ringbuffer is a programmer error (asserts).

### `nexus_data_ringbuffer_pop`

```c
extern boolean nexus_data_ringbuffer_pop(NexusDataRingBuffer *ringbuffer, void *out_element);
```

removes the oldest retained element and reports whether one existed.

**Params:**

- `out_element` optional out buffer of element_size bytes

**Returns:** TRUE when an element was removed.

**Errors:** NULL ringbuffer is a programmer error (asserts).

### `nexus_data_ringbuffer_at`

```c
extern void *nexus_data_ringbuffer_at(NexusDataRingBuffer *ringbuffer, uint_large logical_index);
```

returns retained element at logical oldest-first index.

**Returns:** mutable borrowed pointer invalidated by later structural edits.

**Ownership:** pointer remains owned by ringbuffer.

**Errors:** NULL ringbuffer or index outside length is a programmer error (asserts).

### `nexus_data_ringbuffer_linearize`

```c
extern void *nexus_data_ringbuffer_linearize(NexusDataRingBuffer *ringbuffer);
```

rearranges ringbuffer's circular storage so the oldest element sits at slot 0, and returns that pointer.

a wrapped ring is not contiguous in logical order, so &at(0) followed by at(1) is not
guaranteed adjacent. This rotates storage in place (no allocation); the length retained elements
then form a plain C array, oldest-first. Mutates the ring, so there is no const form.

**Returns:**

pointer valid for length elements, invalidated by a push, pop, clear, or destroy, and
invalidating every earlier at pointer.

**Ownership:** pointer remains owned by ringbuffer.

**Errors:** NULL ringbuffer is a programmer error (asserts).

**Complexity:** O(1) when already aligned at slot 0, otherwise O(capacity) time and O(1) storage.

### `nexus_data_ringbuffer_push_pointer`

```c
extern boolean nexus_data_ringbuffer_push_pointer(NexusDataRingBuffer *ringbuffer, const void *pointer);
```

stores pointer itself, overwriting the oldest slot when full.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** TRUE if the oldest pointer was overwritten; FALSE otherwise.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL ringbuffer or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_ringbuffer_pop_pointer`

```c
extern boolean nexus_data_ringbuffer_pop_pointer(NexusDataRingBuffer *ringbuffer, void **out_pointer);
```

removes the oldest pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap ringbuffer storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL ringbuffer or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_ringbuffer_pointer_at`

```c
extern void *nexus_data_ringbuffer_pointer_at(NexusDataRingBuffer *ringbuffer, uint_large logical_index);
```

returns the stored pointer at logical_index, oldest first.

**Returns:** stored pointer value, including NULL; not the slot address.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL ringbuffer, non-pointer-sized elements, or index outside length asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_ringbuffer_reverse`

```c
extern void nexus_data_ringbuffer_reverse(NexusDataRingBuffer *ringbuffer);
```

reverses ringbuffer element order in place.

Reverses the current pop order, including wrapped live elements.
Length, capacity, and the storage allocation are unchanged.

**Ownership:**

Borrows ringbuffer; element slots stay allocated but may hold different
elements after reversal. Stored pointees remain caller-owned.

**Errors:** NULL ringbuffer is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to ringbuffer and its elements.

**Complexity:** O(n \* element_size) time and O(1) extra storage; no allocation.

### `nexus_data_ringbuffer_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_ringbuffer_shuffle(NexusDataRingBuffer *ringbuffer, NexusRandomGenerator *generator);
```

shuffles ringbuffer in place using the caller's random generator.

Shuffles retained elements in logical pop order without repacking.
Length, capacity, and storage allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows ringbuffer; existing slots may denote different elements.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL ringbuffer or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n \* element_size) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_ringbuffer_clear`

```c
extern void nexus_data_ringbuffer_clear(NexusDataRingBuffer *ringbuffer);
```

removes all retained elements without releasing ring storage.

**Errors:** NULL ringbuffer is a programmer error (asserts).

### `nexus_data_priority_queue_create`

```c
extern NexusDataPriorityQueue *nexus_data_priority_queue_create(uint_large element_size, uint_large initial_capacity,
                                                                NexusDataCompareFunction *compare, void *user_data);
```

creates an owning growable binary min-heap priority queue.

**Params:**

- `element_size` fixed byte width of every element
- `compare` borrowed ordering callback; lower values have higher priority

**Ownership:** compare and user_data are borrowed for the queue's lifetime.

**Returns:** an owned queue released by nexus_data_priority_queue_destroy.

**Errors:** zero element_size, NULL compare, or allocation overflow is a programmer error (asserts).

### `nexus_data_priority_queue_destroy`

```c
extern void nexus_data_priority_queue_destroy(NexusDataPriorityQueue *queue);
```

destroys priority queue and releases its owned storage.

**Ownership:** consumes queue; NULL is accepted as a no-op.

### `nexus_data_priority_queue_length_get`

```c
extern uint_large nexus_data_priority_queue_length_get(const NexusDataPriorityQueue *queue);
```

returns the number of elements in priority queue.

**Returns:** current heap size.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_priority_queue_push`

```c
extern void *nexus_data_priority_queue_push(NexusDataPriorityQueue *queue, const void *element);
```

inserts element and returns its mutable borrowed slot.

**Params:**

- `element` borrowed element_size bytes; copied before heap adjustment

**Returns:** pointer invalidated by later push, pop, reserve, or destroy.

**Errors:** NULL queue/element or allocation overflow is a programmer error (asserts).

### `nexus_data_priority_queue_pop`

```c
extern boolean nexus_data_priority_queue_pop(NexusDataPriorityQueue *queue, void *out_element);
```

removes the minimum element and reports whether one existed.

**Params:**

- `out_element` optional out buffer of element_size bytes

**Returns:** TRUE when an element was removed.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_priority_queue_peek`

```c
extern void *nexus_data_priority_queue_peek(NexusDataPriorityQueue *queue);
```

returns the minimum element without removing it, or NULL when empty.

**Returns:** mutable borrowed pointer invalidated by later structural edits.

**Ownership:** pointer remains owned by queue.

**Errors:** NULL queue is a programmer error (asserts).

### `nexus_data_priority_queue_push_pointer`

```c
extern void *nexus_data_priority_queue_push_pointer(NexusDataPriorityQueue *queue, const void *pointer);
```

pushes pointer itself into a pointer-sized container.

comparator receives pointer slots, as with ordinary push;
it must dereference them to compare pointees.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** borrowed pointer slot; invalidated by a later structural edit.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL queue, non-pointer-sized elements, or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(log n) time; may allocate on growth.

### `nexus_data_priority_queue_pop_pointer`

```c
extern boolean nexus_data_priority_queue_pop_pointer(NexusDataPriorityQueue *queue, void **out_pointer);
```

pops the next pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap queue storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(log n) time; no allocation.

### `nexus_data_priority_queue_peek_pointer`

```c
extern void *nexus_data_priority_queue_peek_pointer(NexusDataPriorityQueue *queue);
```

returns the next stored pointer without removing it.

use length_get or pop_pointer to distinguish an empty container
from a stored NULL.

**Returns:** stored pointer value; NULL means empty or a stored NULL.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_priority_queue_clear`

```c
extern void nexus_data_priority_queue_clear(NexusDataPriorityQueue *queue);
```

removes all elements while retaining queue capacity.

**Errors:** NULL queue is a programmer error (asserts).

### `NexusDataLinkedListNode`

```c
typedef struct NexusDataLinkedListNode {
  struct NexusDataLinkedListNode *previous;
  struct NexusDataLinkedListNode *next;
  void                           *owner;
} NexusDataLinkedListNode;
```

one caller-embedded node in an intrusive doubly linked list.

initialize every node explicitly before insertion. The list stores
no payload and allocates nothing; use NEXUS_DATA_LINKED_LIST_ENTRY to recover
the containing object.

### `NexusDataLinkedList`

```c
typedef struct NexusDataLinkedList {
  NexusDataLinkedListNode *first;
  NexusDataLinkedListNode *last;
  uint_large               length;
} NexusDataLinkedList;
```

an allocation-free intrusive doubly linked list header.

### `NEXUS_DATA_LINKED_LIST_ENTRY`

```c
#define NEXUS_DATA_LINKED_LIST_ENTRY(node, type, member) ((type *)((byte *)(node) - NEXUS_OFFSETOF(type, member)))
```

### `nexus_data_linked_list_initialize`

```c
extern void nexus_data_linked_list_initialize(NexusDataLinkedList *list);
```

initializes an empty intrusive list header.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_linked_list_node_initialize`

```c
extern void nexus_data_linked_list_node_initialize(NexusDataLinkedListNode *node);
```

resets one detached intrusive node.

**Errors:** NULL node is a programmer error (asserts).

### `nexus_data_linked_list_push_front`

```c
extern void nexus_data_linked_list_push_front(NexusDataLinkedList *list, NexusDataLinkedListNode *node);
```

inserts node at the front of list.

**Ownership:** list borrows node; the containing object remains caller-owned.

**Errors:** NULL arguments or an already-linked node is a programmer error (asserts).

### `nexus_data_linked_list_push_back`

```c
extern void nexus_data_linked_list_push_back(NexusDataLinkedList *list, NexusDataLinkedListNode *node);
```

inserts node at the back of list.

**Ownership:** list borrows node; the containing object remains caller-owned.

**Errors:** NULL arguments or an already-linked node is a programmer error (asserts).

### `nexus_data_linked_list_insert_before`

```c
extern void nexus_data_linked_list_insert_before(NexusDataLinkedList *list, NexusDataLinkedListNode *position, NexusDataLinkedListNode *node);
```

inserts node immediately before position.

**Errors:** NULL arguments, position from another list, or an already-linked node is a programmer error (asserts).

### `nexus_data_linked_list_insert_after`

```c
extern void nexus_data_linked_list_insert_after(NexusDataLinkedList *list, NexusDataLinkedListNode *position, NexusDataLinkedListNode *node);
```

inserts node immediately after position.

**Errors:** NULL arguments, position from another list, or an already-linked node is a programmer error (asserts).

### `nexus_data_linked_list_remove`

```c
extern void nexus_data_linked_list_remove(NexusDataLinkedList *list, NexusDataLinkedListNode *node);
```

removes node and leaves it detached.

**Errors:** NULL arguments or a node owned by another list is a programmer error (asserts).

### `nexus_data_linked_list_pop_front`

```c
extern NexusDataLinkedListNode *nexus_data_linked_list_pop_front(NexusDataLinkedList *list);
```

removes and returns the front node, or NULL when empty.

**Returns:** detached borrowed node, still owned by its containing object.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_linked_list_pop_back`

```c
extern NexusDataLinkedListNode *nexus_data_linked_list_pop_back(NexusDataLinkedList *list);
```

removes and returns the back node, or NULL when empty.

**Returns:** detached borrowed node, still owned by its containing object.

**Errors:** NULL list is a programmer error (asserts).

### `nexus_data_linked_list_reverse`

```c
extern void nexus_data_linked_list_reverse(NexusDataLinkedList *list);
```

reverses list element order in place.

Exchanges first/last and every node's next/previous links. Length
and node ownership are unchanged; empty and single-node lists are no-ops.

**Ownership:** Borrows list and its caller-owned nodes; no payload is moved or freed.

**Errors:** NULL list is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to list and its elements.

**Complexity:** O(n) time and O(1) extra storage; no allocation.

### `nexus_data_linked_list_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_linked_list_shuffle(NexusDataLinkedList *list, NexusDataLinkedListNode **scratch,
                                                                  uint_large scratch_capacity, NexusRandomGenerator *generator);
```

shuffles list's node order using caller-provided scratch storage.

Builds a node directory, shuffles it with nexus_data_shuffle, then relinks
the nodes. Length, ownership, addresses, and payloads are unchanged.
Empty and single-node lists need no scratch and consume no randomness.
On generator failure, original links remain unchanged; scratch is unspecified
and generator state may already have advanced.

**Params:**

- `scratch` borrowed writable directory of scratch_capacity pointers;
  must not overlap list, its nodes/payloads, or generator state; not retained
- `scratch_capacity` at least list->length when length exceeds one
- `generator` borrowed initialized state; must not overlap list, its
  nodes/payloads, or scratch

**Ownership:** borrows list, nodes, scratch, and generator; node owners stay unchanged.

**Errors:**

NULL list or NULL generator asserts. For length > 1, NULL scratch,
insufficient scratch_capacity, or directory byte-size overflow asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain without changing any links.

**Thread-safety:** caller synchronizes list, scratch, and shared generator state.

**Complexity:**

expected O(n) time and O(n) caller scratch; no workspace
allocation. Rejection is unbounded; failure forwarding uses the error pool.

**See:** nexus_data_shuffle

### `nexus_data_linked_list_clear`

```c
extern void nexus_data_linked_list_clear(NexusDataLinkedList *list);
```

detaches every node and resets list length to zero.

**Errors:** NULL list is a programmer error (asserts).

hashes one HashMap key into 64 well-distributed bits.

equal keys must always produce equal hashes for the same seed.

**Params:**

- `key` borrowed key_size bytes; seed is the map's selected hash seed

**Returns:** the key's 64-bit hash.

decides whether two HashMap keys are equal.

equality must be reflexive, symmetric, and transitive, and must
agree with the selected NexusDataHashFunction.

**Params:**

- `left/right` borrowed key_size-byte objects

**Returns:** TRUE when the keys are equal.

### `NexusDataHashMapConfig`

```c
typedef struct NexusDataHashMapConfig {
  uint_large                 key_size;
  uint_large                 value_size;
  uint_large                 initial_capacity;
  uint64                     seed;
  boolean                    seed_is_set;
  NexusDataHashFunction     *hash;
  NexusDataEqualityFunction *equals;
  void                      *user_data;
} NexusDataHashMapConfig;
```

configuration for an owning flat or slabbed Swiss-table HashMap.

Initialize with nexus_data_hashmap_config_initialize, then optionally replace
hash/equality/user_data or provide a deterministic seed. Defaults compare raw
key bytes, hash them with seeded XXH3, and obtain the seed from OS entropy.

### `nexus_data_hashmap_config_initialize`

```c
extern void nexus_data_hashmap_config_initialize(NexusDataHashMapConfig *config, uint_large key_size, uint_large value_size);
```

initializes HashMap config with raw-byte hashing defaults.

**Params:**

- `key_size/value_size` fixed byte widths copied into the config

**Errors:** NULL config or a zero key/value size is a programmer error (asserts).

### `nexus_data_hashmap_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_hashmap_create(const NexusDataHashMapConfig *config, NexusDataHashMap **out_hashmap);
```

creates an owning flat Swiss-table HashMap from config.

Entries are inline and cache-local. Any insertion/reserve that rehashes
invalidates all returned key/value pointers and the current enumerator.

**Params:**

- `out_hashmap` out; owns the created map on success, NULL on failure

**Errors:**

NULL/invalid config or out_hashmap is a programmer error. Returns an entropy
error only when no deterministic seed was supplied and system seeding fails.

### `nexus_data_hashmap_destroy`

```c
extern void nexus_data_hashmap_destroy(NexusDataHashMap *hashmap);
```

destroys HashMap and releases all owned metadata and entries.

**Ownership:** consumes hashmap; NULL is accepted as a no-op.

### `nexus_data_hashmap_length_get`

```c
extern uint_large nexus_data_hashmap_length_get(const NexusDataHashMap *hashmap);
```

returns the number of key/value entries currently stored.

**Returns:** logical entry count.

**Errors:** NULL hashmap is a programmer error (asserts).

### `nexus_data_hashmap_capacity_get`

```c
extern uint_large nexus_data_hashmap_capacity_get(const NexusDataHashMap *hashmap);
```

returns the number of entries allowed before the next growth.

**Returns:** current table capacity at the configured load factor.

**Errors:** NULL hashmap is a programmer error (asserts).

### `nexus_data_hashmap_reserve`

```c
extern void nexus_data_hashmap_reserve(NexusDataHashMap *hashmap, uint_large minimum_capacity);
```

grows HashMap so at least minimum_capacity entries fit without rehash.

**Errors:** NULL hashmap or an unrepresentable allocation size is a programmer error (asserts).

### `nexus_data_hashmap_insert`

```c
extern void *nexus_data_hashmap_insert(NexusDataHashMap *hashmap, const void *key, boolean *out_inserted);
```

finds key or creates an entry, returning its mutable value slot.

**Params:**

- `key` borrowed key_size bytes; copied into a new entry when absent

**Returns:** mutable value slot invalidated by rehash or destroy.

**Errors:** NULL hashmap/key or an unrepresentable allocation size is a programmer error (asserts).

### `nexus_data_hashmap_put`

```c
extern void nexus_data_hashmap_put(NexusDataHashMap *hashmap, const void *key, const void *value);
```

inserts key/value or replaces the value for an equal key.

**Params:**

- `key/value` borrowed fixed-width byte objects copied into the map

**Errors:** NULL hashmap/key/value or an unrepresentable allocation size is a programmer error (asserts).

### `nexus_data_hashmap_get`

```c
extern void *nexus_data_hashmap_get(NexusDataHashMap *hashmap, const void *key);
```

returns a mutable value slot for key, or NULL when absent.

**Returns:** borrowed value pointer invalidated by rehash or destroy.

**Ownership:** pointer remains owned by hashmap.

**Errors:** NULL hashmap/key is a programmer error (asserts).

### `nexus_data_hashmap_get_const`

```c
extern const void *nexus_data_hashmap_get_const(const NexusDataHashMap *hashmap, const void *key);
```

returns a const value slot for key, or NULL when absent.

**Returns:** borrowed value pointer invalidated by rehash or destroy.

**Ownership:** pointer remains owned by hashmap.

**Errors:** NULL hashmap/key is a programmer error (asserts).

### `nexus_data_hashmap_get_copy`

```c
extern boolean nexus_data_hashmap_get_copy(const NexusDataHashMap *hashmap, const void *key, void *out_value);
```

copies key's value into out_value and reports whether key existed.

**Params:**

- `out_value` out buffer of value_size bytes

**Returns:** TRUE when key existed and was copied.

**Errors:** NULL hashmap/key/out_value is a programmer error (asserts).

### `nexus_data_hashmap_contains`

```c
extern boolean nexus_data_hashmap_contains(const NexusDataHashMap *hashmap, const void *key);
```

reports whether HashMap contains an equal key.

**Returns:** TRUE when key exists.

**Errors:** NULL hashmap/key is a programmer error (asserts).

### `nexus_data_hashmap_remove`

```c
extern boolean nexus_data_hashmap_remove(NexusDataHashMap *hashmap, const void *key, void *out_value);
```

removes key and optionally copies its value to out_value.

**Params:**

- `out_value` optional out buffer of value_size bytes

**Returns:** TRUE when key existed and was removed.

**Errors:** NULL hashmap/key is a programmer error (asserts).

### `nexus_data_hashmap_put_pointer`

```c
extern void nexus_data_hashmap_put_pointer(NexusDataHashMap *hashmap, const void *key, const void *pointer);
```

inserts or replaces a pointer value without copying its pointee.

keys retain the ordinary fixed-width byte-key semantics.

**Params:**

- `key` borrowed key_size bytes; copied on insertion
- `pointer` stored verbatim; NULL is accepted

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key, non-pointer-sized values, or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:**

O(key_size + 1) expected; O(n \* key_size) worst case;
may allocate on growth.

### `nexus_data_hashmap_get_pointer`

```c
extern void *nexus_data_hashmap_get_pointer(const NexusDataHashMap *hashmap, const void *key);
```

returns the pointer value stored for key.

keys retain the ordinary fixed-width byte-key semantics.
use contains or get_copy_pointer to distinguish absent keys from NULL values.

**Params:**

- `key` borrowed key_size bytes; not retained

**Returns:** stored pointer value; NULL means absent key or stored NULL.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key or non-pointer-sized values asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(key_size + 1) expected; O(n \* key_size) worst case; no allocation.

### `nexus_data_hashmap_get_copy_pointer`

```c
extern boolean nexus_data_hashmap_get_copy_pointer(const NexusDataHashMap *hashmap, const void *key, void **out_pointer);
```

copies the stored pointer and reports whether key exists.

keys retain the ordinary fixed-width byte-key semantics.

**Params:**

- `key` borrowed key_size bytes; not retained
- `out_pointer` required out; must not overlap map storage;
  left untouched when key is absent

**Returns:** TRUE when key exists, including a NULL value; FALSE when absent.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key/out_pointer or non-pointer-sized values asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(key_size + 1) expected; O(n \* key_size) worst case; no allocation.

### `nexus_data_hashmap_remove_pointer`

```c
extern boolean nexus_data_hashmap_remove_pointer(NexusDataHashMap *hashmap, const void *key, void **out_pointer);
```

removes key and optionally copies its stored pointer.

keys retain the ordinary fixed-width byte-key semantics.

**Params:**

- `key` borrowed key_size bytes; not retained
- `out_pointer` optional out; must not overlap map storage;
  left untouched when key is absent

**Returns:** TRUE when key was removed, including a NULL value; FALSE when absent.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key or non-pointer-sized values asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(key_size + 1) expected; O(n \* key_size) worst case; no allocation.

### `nexus_data_hashmap_clear`

```c
extern void nexus_data_hashmap_clear(NexusDataHashMap *hashmap);
```

removes all entries while retaining allocated table storage.

**Errors:** NULL hashmap is a programmer error (asserts).

### `NexusDataHashMapEnumerator`

```c
typedef struct NexusDataHashMapEnumerator {
  NexusDataHashMap *hashmap;
  uint_large        slot_index;
  uint64            version;
} NexusDataHashMapEnumerator;
```

stable-size cursor for allocation-free HashMap enumeration.

initialize with nexus_data_hashmap_enumerator_initialize. Any
structural map mutation invalidates the cursor.

### `nexus_data_hashmap_enumerator_initialize`

```c
extern void nexus_data_hashmap_enumerator_initialize(NexusDataHashMap *hashmap, NexusDataHashMapEnumerator *enumerator);
```

initializes an allocation-free cursor over current HashMap entries.

**Ownership:** enumerator borrows hashmap and is invalidated by structural mutation.

**Errors:** NULL hashmap/enumerator is a programmer error (asserts).

### `nexus_data_hashmap_enumerator_next`

```c
extern boolean nexus_data_hashmap_enumerator_next(NexusDataHashMapEnumerator *enumerator, void **out_key, void **out_value);
```

advances cursor and returns borrowed key/value slots when available.

**Params:**

- `out_key/out_value` optional outputs valid until structural map mutation

**Returns:** TRUE when another entry was returned.

**Errors:** NULL enumerator, detached map, or mutation during enumeration is a programmer error (asserts).

## SLABBED DATA STRUCTURES

### `NEXUS_DATA_SLAB_DEFAULT_CAPACITY`

```c
#define NEXUS_DATA_SLAB_DEFAULT_CAPACITY 64U
```

default number of payload slots allocated in one slab.

every slabbed create accepts slab_capacity; zero selects this
default. Slabs never move and are retained until container destruction.

### `NexusDataSlabbedList`

```c
typedef struct NexusDataSlabbedList NexusDataSlabbedList;
```

an owning indexed list with slabbed, address-stable element storage.

All slabbed containers preserve pointers to each surviving element across
growth, reserve, insertion, removal of other elements, sorting, and heap
adjustment. Ordering metadata may move; element payloads never do. Indices
may change when elements are reordered. Removed slots are reused; a pointer
becomes invalid when its element is removed, on clear, or on destroy, even
if its address is reused later. There are no contiguous data/linearize APIs.
Append/push/insert copy bytes; pointed-to resources remain caller-owned.
Payloads support ordinary C type alignment, not over-aligned objects.
Input elements/keys/values may refer to live payloads in the same container.
Copy-out buffers must not overlap any container-owned payload.

**Ownership:** owns its slabs and ordering metadata, not resources in elements.

**Thread-safety:** callers synchronize access to each container and its payloads.

**See:** adr/0008-slabbed-containers-preserve-element-identity

### `NexusDataSlabbedStack`

```c
typedef struct NexusDataSlabbedStack NexusDataSlabbedStack;
```

an owning LIFO stack with slabbed, address-stable element storage.

shares the lifetime/alignment rules of NexusDataSlabbedList.

**Ownership:** owns its slabs and ordering metadata, not resources in elements.

**Thread-safety:** callers synchronize access to the stack and its payloads.

### `NexusDataSlabbedQueue`

```c
typedef struct NexusDataSlabbedQueue NexusDataSlabbedQueue;
```

an owning FIFO queue with slabbed, address-stable element storage.

shares the lifetime/alignment rules of NexusDataSlabbedList.

**Ownership:** owns its slabs and ordering metadata, not resources in elements.

**Thread-safety:** callers synchronize access to the queue and its payloads.

### `NexusDataSlabbedPriorityQueue`

```c
typedef struct NexusDataSlabbedPriorityQueue NexusDataSlabbedPriorityQueue;
```

an owning min-heap with slabbed, address-stable element storage.

Shares the lifetime/alignment rules of NexusDataSlabbedList. Heap adjustment
moves references rather than payloads. Do not mutate ordering fields of a
live element through its pointer; this would violate the heap invariant.

**Ownership:** owns slabs/metadata; borrows compare and user_data until destroy.

**Thread-safety:** callers synchronize access to the queue and its payloads.

### `NexusDataSlabbedHashMap`

```c
typedef struct NexusDataSlabbedHashMap NexusDataSlabbedHashMap;
```

an owning Swiss-table HashMap with slabbed, stable key/value storage.

Shares the lifetime/alignment rules of NexusDataSlabbedList. Rehashing moves
references, preserving both key and value addresses. Replacing an equal
key's value writes in place and preserves its address. Keys are immutable
while stored. Enumeration cursors still expire on structural mutation.

**Ownership:** owns keys/values by byte copy; borrows config callbacks/user_data.

**Thread-safety:** callers synchronize access to the map and its payloads.

### `nexus_data_slabbed_list_create`

```c
extern NexusDataSlabbedList *nexus_data_slabbed_list_create(uint_large element_size, uint_large initial_capacity, uint_large slab_capacity);
```

creates an owning slabbed list.

Reserves payload and ordering storage for initial_capacity elements.
slab_capacity is a slot count; zero selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY.

**Returns:** owned list, initially empty.

**Ownership:** caller destroys the result with nexus_data_slabbed_list_destroy.

**Errors:**

zero element_size, size/capacity overflow assert.
Allocation failure follows the Nexus allocator failure policy.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(initial_capacity) time/storage, rounded to whole slabs.

### `nexus_data_slabbed_list_destroy`

```c
extern void nexus_data_slabbed_list_destroy(NexusDataSlabbedList *list);
```

destroys slabbed list and its storage.

**Ownership:** consumes list; NULL is a no-op. Invalidates all payload pointers.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(number of slabs) time.

### `nexus_data_slabbed_list_length_get`

```c
extern uint_large nexus_data_slabbed_list_length_get(const NexusDataSlabbedList *list);
```

returns the number of live elements.

**Returns:** current element count.

**Errors:** NULL list asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_list_capacity_get`

```c
extern uint_large nexus_data_slabbed_list_capacity_get(const NexusDataSlabbedList *list);
```

returns current capacity without allocating more storage.

The smaller of payload-slot and ordering-directory capacity.

**Returns:** number of elements that fit using allocated storage.

**Errors:** NULL list asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_list_storage_size_get`

```c
extern uint_large nexus_data_slabbed_list_storage_size_get(const NexusDataSlabbedList *list);
```

total requested bytes owned by this list, including its handle, padded
slab slots, slab headers, and ordering table capacity.

excludes allocator bookkeeping, guards and quarantine; not RSS.

**Errors:** NULL list asserts; an unrepresentable total size asserts.

**Thread-safety:** caller synchronizes list mutations.

### `nexus_data_slabbed_list_reserve`

```c
extern void nexus_data_slabbed_list_reserve(NexusDataSlabbedList *list, uint_large minimum_capacity);
```

reserves space for at least minimum_capacity live elements.

Preserves every live element pointer; never shrinks storage.

**Errors:** NULL list or unrepresentable allocation/capacity asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(new payload slots + current length) worst-case time.

### `nexus_data_slabbed_list_at`

```c
extern void *nexus_data_slabbed_list_at(NexusDataSlabbedList *list, uint_large index);
```

returns the element at logical index.

**Returns:** borrowed payload pointer; valid until its removal/clear/destroy.

**Ownership:** payload remains list-owned.

**Errors:** NULL list or index outside length asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_list_at_const`

```c
extern const void *nexus_data_slabbed_list_at_const(const NexusDataSlabbedList *list, uint_large index);
```

returns the element at logical index.

**Returns:** const borrowed payload pointer; valid until its removal/clear/destroy.

**Ownership:** payload remains list-owned.

**Errors:** NULL list or index outside length asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_list_append_uninitialized`

```c
extern void *nexus_data_slabbed_list_append_uninitialized(NexusDataSlabbedList *list);
```

appends a slot without initializing its payload.

Caller must initialize all element bytes before reading/sorting the slot.

**Returns:** borrowed pointer valid until its removal/clear/destroy.

**Ownership:** slot remains list-owned.

**Errors:** NULL list or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_list_append_pointer`

```c
extern void *nexus_data_slabbed_list_append_pointer(NexusDataSlabbedList *list, const void *pointer);
```

appends a pointer value to a pointer-sized slabbed list.

**Params:**

- `pointer` borrowed pointer value; NULL is accepted

**Returns:** borrowed pointer to the stored pointer slot, with normal slot lifetime.

**Ownership:** pointee stays caller-owned.

**Errors:** NULL list, non-pointer-sized elements, or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized.

### `nexus_data_slabbed_list_pointer_at`

```c
extern void *nexus_data_slabbed_list_pointer_at(const NexusDataSlabbedList *list, uint_large index);
```

returns the pointer value stored at index.

**Returns:** stored pointer value; its pointee lifetime is caller-controlled.

**Ownership:** pointee stays caller-owned.

**Errors:** NULL list, non-pointer-sized elements, or index outside length asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_list_append`

```c
extern void *nexus_data_slabbed_list_append(NexusDataSlabbedList *list, const void *element);
```

copies and inserts one element.

**Params:**

- `element` borrowed element_size bytes; may be a live payload in this container

**Returns:** borrowed pointer to that element, valid until its removal/clear/destroy.

**Ownership:** payload becomes list-owned; preserves all existing payload pointers.

**Errors:** NULL list/element or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_list_insert`

```c
extern void nexus_data_slabbed_list_insert(NexusDataSlabbedList *list, uint_large index, const void *element);
```

copies element into list before logical index.

Moves references only; preserves pointers to every existing element.

**Params:**

- `element` borrowed element_size bytes; may be a live list payload

**Ownership:** new payload is list-owned.

**Errors:** NULL list/element, index greater than length, or size/length overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(length - index) time plus amortized growth.

### `nexus_data_slabbed_list_remove`

```c
extern void nexus_data_slabbed_list_remove(NexusDataSlabbedList *list, uint_large index, void *out_element);
```

removes the element at index and reuses its slot later.

**Params:**

- `out_element` optional element_size-byte output; must not overlap owned payloads

**Ownership:** only the removed element pointer is invalidated.

**Errors:** NULL list or index outside length asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(length - index) time; no allocation.

### `nexus_data_slabbed_list_pop`

```c
extern boolean nexus_data_slabbed_list_pop(NexusDataSlabbedList *list, void *out_element);
```

removes the last element.

**Params:**

- `out_element` optional element_size-byte output; must not overlap owned payloads

**Returns:** TRUE if an element was removed; FALSE leaves output untouched.

**Ownership:** only the removed element pointer is invalidated.

**Errors:** NULL list asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_list_insert_pointer`

```c
extern void nexus_data_slabbed_list_insert_pointer(NexusDataSlabbedList *list, uint_large index, const void *pointer);
```

inserts pointer itself before index in a pointer-sized list.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:**

NULL list, non-pointer-sized elements, invalid insertion index,
or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(n) metadata shifts; may allocate on growth.

### `nexus_data_slabbed_list_remove_pointer`

```c
extern void nexus_data_slabbed_list_remove_pointer(NexusDataSlabbedList *list, uint_large index, void **out_pointer);
```

removes index and optionally copies its stored pointer.

**Params:**

- `out_pointer` optional out; must not overlap list storage

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL list, non-pointer-sized elements, or index outside length asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(n) shifts; no allocation.

### `nexus_data_slabbed_list_pop_pointer`

```c
extern boolean nexus_data_slabbed_list_pop_pointer(NexusDataSlabbedList *list, void **out_pointer);
```

removes the last pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap list storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL list or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_list_reverse`

```c
extern void nexus_data_slabbed_list_reverse(NexusDataSlabbedList *list);
```

reverses list element order in place.

Reverses logical index order. Length, capacity, and the storage
allocation are unchanged; empty and single-element lists are no-ops.
Only ordering references move; payload bytes and addresses never move.

**Ownership:** Borrows list; all surviving element pointers retain their identity.

**Errors:** NULL list is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to list and its elements.

**Complexity:** O(n) pointer swaps and O(1) extra storage; no allocation.

### `nexus_data_slabbed_list_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_slabbed_list_shuffle(NexusDataSlabbedList *list, NexusRandomGenerator *generator);
```

shuffles list in place using the caller's random generator.

Shuffles live references, preserving the address and identity of every payload.
Length, capacity, and storage allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows list; payload pointers stay valid while indices may change.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL list or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_slabbed_list_clear`

```c
extern void nexus_data_slabbed_list_clear(NexusDataSlabbedList *list);
```

removes every element while retaining slabs and metadata.

**Ownership:** invalidates all element pointers; releases no pointed-to resources.

**Errors:** NULL list asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(length) time; no allocation.

### `nexus_data_slabbed_list_sort`

```c
extern void nexus_data_slabbed_list_sort(NexusDataSlabbedList *list, NexusDataCompareFunction *compare, void *user_data);
```

sorts logical order without moving payloads.

The sort is not stable for equal keys. Every element pointer survives.
The callback receives payloads, not references; it must not mutate the list.

**Ownership:** compare and user_data are borrowed during this call.

**Errors:** NULL list/compare asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(n log n) time, O(1) auxiliary storage; no allocation.

### `nexus_data_slabbed_stack_create`

```c
extern NexusDataSlabbedStack *nexus_data_slabbed_stack_create(uint_large element_size, uint_large initial_capacity, uint_large slab_capacity);
```

creates an owning slabbed stack.

Reserves payload and ordering storage for initial_capacity elements.
slab_capacity is a slot count; zero selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY.

**Returns:** owned stack, initially empty.

**Ownership:** caller destroys the result with nexus_data_slabbed_stack_destroy.

**Errors:**

zero element_size, size/capacity overflow assert.
Allocation failure follows the Nexus allocator failure policy.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(initial_capacity) time/storage, rounded to whole slabs.

### `nexus_data_slabbed_stack_destroy`

```c
extern void nexus_data_slabbed_stack_destroy(NexusDataSlabbedStack *stack);
```

destroys slabbed stack and its storage.

**Ownership:** consumes stack; NULL is a no-op. Invalidates all payload pointers.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(number of slabs) time.

### `nexus_data_slabbed_stack_length_get`

```c
extern uint_large nexus_data_slabbed_stack_length_get(const NexusDataSlabbedStack *stack);
```

returns the number of live elements.

**Returns:** current element count.

**Errors:** NULL stack asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_stack_capacity_get`

```c
extern uint_large nexus_data_slabbed_stack_capacity_get(const NexusDataSlabbedStack *stack);
```

returns current capacity without allocating more storage.

The smaller of payload-slot and ordering-directory capacity.

**Returns:** number of elements that fit using allocated storage.

**Errors:** NULL stack asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_stack_reserve`

```c
extern void nexus_data_slabbed_stack_reserve(NexusDataSlabbedStack *stack, uint_large minimum_capacity);
```

reserves space for at least minimum_capacity live elements.

Preserves every live element pointer; never shrinks storage.

**Errors:** NULL stack or unrepresentable allocation/capacity asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(new payload slots + current length) worst-case time.

### `nexus_data_slabbed_stack_push`

```c
extern void *nexus_data_slabbed_stack_push(NexusDataSlabbedStack *stack, const void *element);
```

copies and inserts one element.

**Params:**

- `element` borrowed element_size bytes; may be a live payload in this container

**Returns:** borrowed pointer to that element, valid until its removal/clear/destroy.

**Ownership:** payload becomes stack-owned; preserves all existing payload pointers.

**Errors:** NULL stack/element or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_stack_push_uninitialized`

```c
extern void *nexus_data_slabbed_stack_push_uninitialized(NexusDataSlabbedStack *stack);
```

pushes one slot without initializing its payload.

Caller must initialize all element bytes before the slot is read or popped.

**Returns:** borrowed pointer valid until its removal/clear/destroy.

**Ownership:** slot remains stack-owned; preserves all existing payload pointers.

**Errors:** NULL stack or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_stack_pop`

```c
extern boolean nexus_data_slabbed_stack_pop(NexusDataSlabbedStack *stack, void *out_element);
```

removes the last element.

**Params:**

- `out_element` optional element_size-byte output; must not overlap owned payloads

**Returns:** TRUE if an element was removed; FALSE leaves output untouched.

**Ownership:** only the removed element pointer is invalidated.

**Errors:** NULL stack asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_stack_peek`

```c
extern void *nexus_data_slabbed_stack_peek(NexusDataSlabbedStack *stack);
```

returns the top element.

**Returns:** borrowed payload pointer or NULL if empty; normal payload lifetime.

**Ownership:** payload remains stack-owned.

**Errors:** NULL stack asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_stack_push_pointer`

```c
extern void *nexus_data_slabbed_stack_push_pointer(NexusDataSlabbedStack *stack, const void *pointer);
```

pushes pointer itself into a pointer-sized container.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** borrowed pointer slot; valid until removal, clear, or destroy.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL stack, non-pointer-sized elements, or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) amortized; may allocate on growth.

### `nexus_data_slabbed_stack_pop_pointer`

```c
extern boolean nexus_data_slabbed_stack_pop_pointer(NexusDataSlabbedStack *stack, void **out_pointer);
```

pops the next pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap stack storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL stack or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_stack_peek_pointer`

```c
extern void *nexus_data_slabbed_stack_peek_pointer(NexusDataSlabbedStack *stack);
```

returns the next stored pointer without removing it.

use length_get or pop_pointer to distinguish an empty container
from a stored NULL.

**Returns:** stored pointer value; NULL means empty or a stored NULL.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL stack or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_stack_reverse`

```c
extern void nexus_data_slabbed_stack_reverse(NexusDataSlabbedStack *stack);
```

reverses stack element order in place.

Reverses the current pop order; the bottom element becomes the top.
Length, capacity, and the storage allocation are unchanged.
Only ordering references move; payload bytes and addresses never move.

**Ownership:** Borrows stack; all surviving element pointers retain their identity.

**Errors:** NULL stack is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to stack and its elements.

**Complexity:** O(n) pointer swaps and O(1) extra storage; no allocation.

### `nexus_data_slabbed_stack_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_slabbed_stack_shuffle(NexusDataSlabbedStack *stack, NexusRandomGenerator *generator);
```

shuffles stack in place using the caller's random generator.

Shuffles live references, changing future pop order without moving payloads.
Length, capacity, and storage allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows stack; every surviving payload pointer retains its identity.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL stack or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_slabbed_stack_clear`

```c
extern void nexus_data_slabbed_stack_clear(NexusDataSlabbedStack *stack);
```

removes every element while retaining slabs and metadata.

**Ownership:** invalidates all element pointers; releases no pointed-to resources.

**Errors:** NULL stack asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(length) time; no allocation.

### `nexus_data_slabbed_queue_create`

```c
extern NexusDataSlabbedQueue *nexus_data_slabbed_queue_create(uint_large element_size, uint_large initial_capacity, uint_large slab_capacity);
```

creates an owning slabbed queue.

Reserves payload and ordering storage for initial_capacity elements.
slab_capacity is a slot count; zero selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY.

**Returns:** owned queue, initially empty.

**Ownership:** caller destroys the result with nexus_data_slabbed_queue_destroy.

**Errors:**

zero element_size, size/capacity overflow assert.
Allocation failure follows the Nexus allocator failure policy.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(initial_capacity) time/storage, rounded to whole slabs.

### `nexus_data_slabbed_queue_destroy`

```c
extern void nexus_data_slabbed_queue_destroy(NexusDataSlabbedQueue *queue);
```

destroys slabbed queue and its storage.

**Ownership:** consumes queue; NULL is a no-op. Invalidates all payload pointers.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(number of slabs) time.

### `nexus_data_slabbed_queue_length_get`

```c
extern uint_large nexus_data_slabbed_queue_length_get(const NexusDataSlabbedQueue *queue);
```

returns the number of live elements.

**Returns:** current element count.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_queue_capacity_get`

```c
extern uint_large nexus_data_slabbed_queue_capacity_get(const NexusDataSlabbedQueue *queue);
```

returns current capacity without allocating more storage.

The smaller of payload-slot and ordering-directory capacity.

**Returns:** number of elements that fit using allocated storage.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_queue_reserve`

```c
extern void nexus_data_slabbed_queue_reserve(NexusDataSlabbedQueue *queue, uint_large minimum_capacity);
```

reserves space for at least minimum_capacity live elements.

Preserves every live element pointer; never shrinks storage.

**Errors:** NULL queue or unrepresentable allocation/capacity asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(new payload slots + current length) worst-case time.

### `nexus_data_slabbed_queue_push`

```c
extern void *nexus_data_slabbed_queue_push(NexusDataSlabbedQueue *queue, const void *element);
```

copies and inserts one element.

**Params:**

- `element` borrowed element_size bytes; may be a live payload in this container

**Returns:** borrowed pointer to that element, valid until its removal/clear/destroy.

**Ownership:** payload becomes queue-owned; preserves all existing payload pointers.

**Errors:** NULL queue/element or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_queue_push_uninitialized`

```c
extern void *nexus_data_slabbed_queue_push_uninitialized(NexusDataSlabbedQueue *queue);
```

enqueues one slot without initializing its payload.

Caller must initialize all element bytes before the slot is read or popped.

**Returns:** borrowed pointer valid until its removal/clear/destroy.

**Ownership:** slot remains queue-owned; preserves all existing payload pointers.

**Errors:** NULL queue or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_queue_pop`

```c
extern boolean nexus_data_slabbed_queue_pop(NexusDataSlabbedQueue *queue, void *out_element);
```

removes the oldest element.

**Params:**

- `out_element` optional element_size-byte output; must not overlap owned payloads

**Returns:** TRUE if an element was removed; FALSE leaves output untouched.

**Ownership:** only the removed element pointer is invalidated.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_queue_peek`

```c
extern void *nexus_data_slabbed_queue_peek(NexusDataSlabbedQueue *queue);
```

returns the oldest element.

**Returns:** borrowed payload pointer or NULL if empty; normal payload lifetime.

**Ownership:** payload remains queue-owned.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_queue_push_pointer`

```c
extern void *nexus_data_slabbed_queue_push_pointer(NexusDataSlabbedQueue *queue, const void *pointer);
```

enqueues a pointer value in a pointer-sized queue.

stores the pointer itself, without copying its pointee.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** borrowed pointer to the stored pointer slot, valid until its removal, clear, or destroy.

**Ownership:** queue owns the slot; the pointee stays caller-owned.

**Errors:** NULL queue, non-pointer-sized elements, or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and pointees.

**Complexity:** O(1) amortized; no allocation within reserved capacity.

### `nexus_data_slabbed_queue_pop_pointer`

```c
extern boolean nexus_data_slabbed_queue_pop_pointer(NexusDataSlabbedQueue *queue, void **out_pointer);
```

dequeues the oldest pointer and reports whether one existed.

TRUE also reports success when the dequeued pointer is NULL.

**Params:**

- `out_pointer` optional out; receives the stored pointer on success;
  must not overlap queue-owned storage; left untouched when empty

**Returns:** TRUE if an element was removed; FALSE when empty.

**Ownership:** pointee stays caller-owned; no pointed-to resource is released.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to the container and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_queue_peek_pointer`

```c
extern void *nexus_data_slabbed_queue_peek_pointer(NexusDataSlabbedQueue *queue);
```

returns the oldest stored pointer without removing it.

returns the pointer value, not a pointer to its queue slot.
NULL means either an empty queue or a stored NULL; use length_get or
pop_pointer when those cases must be distinguished.

**Returns:** stored pointer value, or NULL when empty.

**Ownership:** pointee stays caller-owned; its lifetime is caller-controlled.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to the container and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_queue_reverse`

```c
extern void nexus_data_slabbed_queue_reverse(NexusDataSlabbedQueue *queue);
```

reverses queue element order in place.

Reverses the current pop order, including wrapped live elements.
Length, capacity, and the storage allocation are unchanged.
Only ordering references move; payload bytes and addresses never move.

**Ownership:** Borrows queue; all surviving element pointers retain their identity.

**Errors:** NULL queue is a programmer error (asserts).

**Thread-safety:** caller synchronizes access to queue and its elements.

**Complexity:** O(n) pointer swaps and O(1) extra storage; no allocation.

### `nexus_data_slabbed_queue_shuffle`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_slabbed_queue_shuffle(NexusDataSlabbedQueue *queue, NexusRandomGenerator *generator);
```

shuffles queue in place using the caller's random generator.

Shuffles wrapped live references without moving payloads or repacking.
Length, capacity, and storage allocation are unchanged.
Uses nexus_data_shuffle's sampling and replay contract. Empty and single
element sequences consume no randomness. Failure retains completed swaps
and leaves a valid, possibly partially shuffled permutation.

**Params:**

- `generator` borrowed initialized state; must not overlap container storage

**Ownership:**

Borrows queue; every surviving payload pointer retains its identity.
Generator state and stored pointees remain caller-owned; neither is retained.

**Errors:**

NULL queue or NULL generator asserts.
Invalid generator algorithms assert when a draw is needed. Returns a
random tape/stream exhaustion chain; generator state may have advanced.

**Thread-safety:** caller synchronizes container and shared mutable generator state.

**Complexity:**

expected O(n) time and O(1) extra storage;
no workspace allocation. Rejection is unbounded; failure forwarding uses the
error pool.

**See:** nexus_data_shuffle

### `nexus_data_slabbed_queue_clear`

```c
extern void nexus_data_slabbed_queue_clear(NexusDataSlabbedQueue *queue);
```

removes every element while retaining slabs and metadata.

**Ownership:** invalidates all element pointers; releases no pointed-to resources.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(length) time; no allocation.

### `nexus_data_slabbed_priority_queue_create`

```c
extern NexusDataSlabbedPriorityQueue *nexus_data_slabbed_priority_queue_create(uint_large element_size, uint_large initial_capacity,
                                                                               uint_large slab_capacity, NexusDataCompareFunction *compare,
                                                                               void *user_data);
```

creates an owning slabbed priority queue.

Reserves payload and ordering storage for initial_capacity elements.
slab_capacity is a slot count; zero selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY.

**Params:**

- `compare/user_data` borrowed until destroy; compare orders lowest first

**Returns:** owned queue, initially empty.

**Ownership:** caller destroys the result with nexus_data_slabbed_priority_queue_destroy.

**Errors:**

zero element_size, NULL compare, size/capacity overflow assert.
Allocation failure follows the Nexus allocator failure policy.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(initial_capacity) time/storage, rounded to whole slabs.

### `nexus_data_slabbed_priority_queue_destroy`

```c
extern void nexus_data_slabbed_priority_queue_destroy(NexusDataSlabbedPriorityQueue *queue);
```

destroys slabbed priority queue and its storage.

**Ownership:** consumes queue; NULL is a no-op. Invalidates all payload pointers.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(number of slabs) time.

### `nexus_data_slabbed_priority_queue_length_get`

```c
extern uint_large nexus_data_slabbed_priority_queue_length_get(const NexusDataSlabbedPriorityQueue *queue);
```

returns the number of live elements.

**Returns:** current element count.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_priority_queue_capacity_get`

```c
extern uint_large nexus_data_slabbed_priority_queue_capacity_get(const NexusDataSlabbedPriorityQueue *queue);
```

returns current capacity without allocating more storage.

The smaller of payload-slot and ordering-directory capacity.

**Returns:** number of elements that fit using allocated storage.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_priority_queue_reserve`

```c
extern void nexus_data_slabbed_priority_queue_reserve(NexusDataSlabbedPriorityQueue *queue, uint_large minimum_capacity);
```

reserves space for at least minimum_capacity live elements.

Preserves every live element pointer; never shrinks storage.

**Errors:** NULL queue or unrepresentable allocation/capacity asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(new payload slots + current length) worst-case time.

### `nexus_data_slabbed_priority_queue_push`

```c
extern void *nexus_data_slabbed_priority_queue_push(NexusDataSlabbedPriorityQueue *queue, const void *element);
```

copies and inserts one element.

**Params:**

- `element` borrowed element_size bytes; may be a live payload in this container

**Returns:** borrowed pointer to that element, valid until its removal/clear/destroy.

**Ownership:** payload becomes queue-owned; preserves all existing payload pointers.

**Errors:** NULL queue/element or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(log n) time plus amortized growth.

### `nexus_data_slabbed_priority_queue_pop`

```c
extern boolean nexus_data_slabbed_priority_queue_pop(NexusDataSlabbedPriorityQueue *queue, void *out_element);
```

removes the minimum element.

**Params:**

- `out_element` optional element_size-byte output; must not overlap owned payloads

**Returns:** TRUE if an element was removed; FALSE leaves output untouched.

**Ownership:** only the removed element pointer is invalidated.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(log n) time; no allocation.

### `nexus_data_slabbed_priority_queue_peek`

```c
extern void *nexus_data_slabbed_priority_queue_peek(NexusDataSlabbedPriorityQueue *queue);
```

returns the minimum element.

**Returns:** borrowed payload pointer or NULL if empty; normal payload lifetime.

**Ownership:** payload remains queue-owned.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_priority_queue_push_pointer`

```c
extern void *nexus_data_slabbed_priority_queue_push_pointer(NexusDataSlabbedPriorityQueue *queue, const void *pointer);
```

pushes pointer itself into a pointer-sized container.

comparator receives pointer slots, as with ordinary push;
it must dereference them to compare pointees.

**Params:**

- `pointer` stored verbatim; NULL is accepted

**Returns:** borrowed pointer slot; valid until removal, clear, or destroy.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL queue, non-pointer-sized elements, or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(log n) time; may allocate on growth.

### `nexus_data_slabbed_priority_queue_pop_pointer`

```c
extern boolean nexus_data_slabbed_priority_queue_pop_pointer(NexusDataSlabbedPriorityQueue *queue, void **out_pointer);
```

pops the next pointer and reports whether one existed.

**Params:**

- `out_pointer` optional out; must not overlap queue storage;
  left untouched when empty

**Returns:** TRUE on removal, including a stored NULL; FALSE when empty.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(log n) time; no allocation.

### `nexus_data_slabbed_priority_queue_peek_pointer`

```c
extern void *nexus_data_slabbed_priority_queue_peek_pointer(NexusDataSlabbedPriorityQueue *queue);
```

returns the next stored pointer without removing it.

use length_get or pop_pointer to distinguish an empty container
from a stored NULL.

**Returns:** stored pointer value; NULL means empty or a stored NULL.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL queue or non-pointer-sized elements asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(1) time; no allocation.

### `nexus_data_slabbed_priority_queue_clear`

```c
extern void nexus_data_slabbed_priority_queue_clear(NexusDataSlabbedPriorityQueue *queue);
```

removes every element while retaining slabs and metadata.

**Ownership:** invalidates all element pointers; releases no pointed-to resources.

**Errors:** NULL queue asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(length) time; no allocation.

### `NexusDataSlabbedHashMapEnumerator`

```c
typedef struct NexusDataSlabbedHashMapEnumerator {
  NexusDataSlabbedHashMap *hashmap;
  uint_large               slot_index;
  uint64                   version;
} NexusDataSlabbedHashMapEnumerator;
```

cursor over a slabbed HashMap's current entry references.

structural mutation invalidates this cursor, even though pointers
already returned still follow their individual key/value lifetimes.

**Ownership:** borrows hashmap until structural mutation or destruction.

### `nexus_data_slabbed_hashmap_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_slabbed_hashmap_create(const NexusDataHashMapConfig *config, uint_large slab_capacity,
                                                                     NexusDataSlabbedHashMap **out_hashmap);
```

creates a slabbed HashMap using the existing HashMap config.

Copies config. Zero slab_capacity selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY.
Reserves config.initial_capacity payload slots and table capacity.

**Params:**

- `config` initialized with nexus_data_hashmap_config_initialize
- `out_hashmap` out; owned map on success, NULL on entropy failure

**Ownership:** caller destroys the map; callbacks/user_data are borrowed until destroy.

**Errors:**

NULL config/out_hashmap, zero key/value sizes, NULL hash/equals,
or unrepresentable storage assert. An entropy error is returned only when
no deterministic seed was supplied and OS seeding fails.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(initial_capacity) time/storage, rounded to whole slabs/table groups.

### `nexus_data_slabbed_hashmap_destroy`

```c
extern void nexus_data_slabbed_hashmap_destroy(NexusDataSlabbedHashMap *hashmap);
```

destroys the map and all slab/table storage.

**Ownership:** consumes hashmap; NULL is a no-op; all entry pointers expire.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(number of slabs) time.

### `nexus_data_slabbed_hashmap_length_get`

```c
extern uint_large nexus_data_slabbed_hashmap_length_get(const NexusDataSlabbedHashMap *hashmap);
```

returns the number of live key/value entries.

**Returns:** current entry count.

**Errors:** NULL hashmap asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_hashmap_capacity_get`

```c
extern uint_large nexus_data_slabbed_hashmap_capacity_get(const NexusDataSlabbedHashMap *hashmap);
```

returns entry capacity using already allocated storage.

**Returns:** minimum of slab-slot capacity and table load-limit capacity.

**Errors:** NULL hashmap asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_hashmap_reserve`

```c
extern void nexus_data_slabbed_hashmap_reserve(NexusDataSlabbedHashMap *hashmap, uint_large minimum_capacity);
```

reserves slab slots and table capacity for minimum_capacity.

Rehashing preserves all key/value pointers; enumeration cursors expire
if the table is rebuilt. Tombstones can still trigger later table cleanup.

**Errors:** NULL hashmap or unrepresentable storage asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(new slab slots + table slots) time.

### `nexus_data_slabbed_hashmap_insert`

```c
extern void *nexus_data_slabbed_hashmap_insert(NexusDataSlabbedHashMap *hashmap, const void *key, boolean *out_inserted);
```

finds or inserts key and returns its stable value slot.

A new value is uninitialized and must be initialized before reading it.
An existing value is left unchanged. Preserves every surviving entry pointer.

**Params:**

- `key` borrowed key_size bytes, copied only on insertion
- `out_inserted` optional out; TRUE on insertion, FALSE for an existing key

**Returns:** borrowed value pointer valid until its key is removed/clear/destroy.

**Ownership:** map owns copied key/value bytes; stored keys must not be modified.

**Errors:** NULL hashmap/key or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1) amortized; collisions may require O(n) probes.

### `nexus_data_slabbed_hashmap_put`

```c
extern void nexus_data_slabbed_hashmap_put(NexusDataSlabbedHashMap *hashmap, const void *key, const void *value);
```

inserts key/value or replaces an existing value in place.

**Params:**

- `key/value` borrowed byte objects; may be live payloads in this map

**Ownership:** map owns copied bytes; replacement preserves key/value addresses.

**Errors:** NULL hashmap/key/value or length/allocation overflow asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1) amortized; collisions may require O(n) probes.

### `nexus_data_slabbed_hashmap_get`

```c
extern void *nexus_data_slabbed_hashmap_get(NexusDataSlabbedHashMap *hashmap, const void *key);
```

returns the value for an equal key.

**Params:**

- `key` borrowed key_size bytes

**Returns:** borrowed value pointer or NULL; normal entry lifetime.

**Ownership:** value remains map-owned.

**Errors:** NULL hashmap/key asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1); worst-case O(n).

### `nexus_data_slabbed_hashmap_get_const`

```c
extern const void *nexus_data_slabbed_hashmap_get_const(const NexusDataSlabbedHashMap *hashmap, const void *key);
```

returns the value for an equal key.

**Params:**

- `key` borrowed key_size bytes

**Returns:** const borrowed value pointer or NULL; normal entry lifetime.

**Ownership:** value remains map-owned.

**Errors:** NULL hashmap/key asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1); worst-case O(n).

### `nexus_data_slabbed_hashmap_get_copy`

```c
extern boolean nexus_data_slabbed_hashmap_get_copy(const NexusDataSlabbedHashMap *hashmap, const void *key, void *out_value);
```

copies the value for an equal key.

**Params:**

- `key` borrowed key_size bytes
- `out_value` value_size-byte output; must not overlap owned payloads

**Returns:** TRUE when found; FALSE leaves output untouched.

**Ownership:** stored value remains map-owned.

**Errors:** NULL hashmap/key/out_value asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1); worst-case O(n).

### `nexus_data_slabbed_hashmap_contains`

```c
extern boolean nexus_data_slabbed_hashmap_contains(const NexusDataSlabbedHashMap *hashmap, const void *key);
```

reports whether an equal key exists.

**Params:**

- `key` borrowed key_size bytes

**Returns:** TRUE if found.

**Errors:** NULL hashmap/key asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1); worst-case O(n).

### `nexus_data_slabbed_hashmap_remove`

```c
extern boolean nexus_data_slabbed_hashmap_remove(NexusDataSlabbedHashMap *hashmap, const void *key, void *out_value);
```

removes key and returns its slab slot for reuse.

**Params:**

- `key` borrowed key_size bytes
- `out_value` optional value_size-byte output; must not overlap owned payloads

**Returns:** TRUE when removed; FALSE leaves output untouched.

**Ownership:** only this entry pointers expire; surviving entry pointers are preserved.

**Errors:** NULL hashmap/key asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** expected O(1); worst-case O(n); no allocation.

### `nexus_data_slabbed_hashmap_put_pointer`

```c
extern void nexus_data_slabbed_hashmap_put_pointer(NexusDataSlabbedHashMap *hashmap, const void *key, const void *pointer);
```

inserts or replaces a pointer value without copying its pointee.

keys retain the ordinary fixed-width byte-key semantics.

**Params:**

- `key` borrowed key_size bytes; copied on insertion
- `pointer` stored verbatim; NULL is accepted

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key, non-pointer-sized values, or allocation/capacity overflow asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:**

O(key_size + 1) expected; O(n \* key_size) worst case;
may allocate on growth.

### `nexus_data_slabbed_hashmap_get_pointer`

```c
extern void *nexus_data_slabbed_hashmap_get_pointer(const NexusDataSlabbedHashMap *hashmap, const void *key);
```

returns the pointer value stored for key.

keys retain the ordinary fixed-width byte-key semantics.
use contains or get_copy_pointer to distinguish absent keys from NULL values.

**Params:**

- `key` borrowed key_size bytes; not retained

**Returns:** stored pointer value; NULL means absent key or stored NULL.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key or non-pointer-sized values asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(key_size + 1) expected; O(n \* key_size) worst case; no allocation.

### `nexus_data_slabbed_hashmap_get_copy_pointer`

```c
extern boolean nexus_data_slabbed_hashmap_get_copy_pointer(const NexusDataSlabbedHashMap *hashmap, const void *key, void **out_pointer);
```

copies the stored pointer and reports whether key exists.

keys retain the ordinary fixed-width byte-key semantics.

**Params:**

- `key` borrowed key_size bytes; not retained
- `out_pointer` required out; must not overlap map storage;
  left untouched when key is absent

**Returns:** TRUE when key exists, including a NULL value; FALSE when absent.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key/out_pointer or non-pointer-sized values asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(key_size + 1) expected; O(n \* key_size) worst case; no allocation.

### `nexus_data_slabbed_hashmap_remove_pointer`

```c
extern boolean nexus_data_slabbed_hashmap_remove_pointer(NexusDataSlabbedHashMap *hashmap, const void *key, void **out_pointer);
```

removes key and optionally copies its stored pointer.

keys retain the ordinary fixed-width byte-key semantics.

**Params:**

- `key` borrowed key_size bytes; not retained
- `out_pointer` optional out; must not overlap map storage;
  left untouched when key is absent

**Returns:** TRUE when key was removed, including a NULL value; FALSE when absent.

**Ownership:** pointees remain caller-owned; no pointed-to resource is released.

**Errors:** NULL hashmap/key or non-pointer-sized values asserts.

**Thread-safety:** caller synchronizes access to storage and pointees.

**Complexity:** O(key_size + 1) expected; O(n \* key_size) worst case; no allocation.

### `nexus_data_slabbed_hashmap_clear`

```c
extern void nexus_data_slabbed_hashmap_clear(NexusDataSlabbedHashMap *hashmap);
```

removes every entry and retains slab/table capacity.

**Ownership:** invalidates all entry pointers and enumerators.

**Errors:** NULL hashmap asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(table slots) time; no allocation.

### `nexus_data_slabbed_hashmap_enumerator_initialize`

```c
extern void nexus_data_slabbed_hashmap_enumerator_initialize(NexusDataSlabbedHashMap *hashmap, NexusDataSlabbedHashMapEnumerator *enumerator);
```

initializes a cursor over current HashMap entries.

**Ownership:** enumerator borrows hashmap; structural mutation invalidates it.

**Errors:** NULL hashmap/enumerator asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

### `nexus_data_slabbed_hashmap_enumerator_next`

```c
extern boolean nexus_data_slabbed_hashmap_enumerator_next(NexusDataSlabbedHashMapEnumerator *enumerator, const void **out_key, void **out_value);
```

returns the next entry in unspecified table order.

**Params:**

- `out_key/out_value` optional outputs; unchanged when enumeration ends

**Returns:** TRUE if an entry was returned, FALSE at end.

**Ownership:**

returned key/value pointers survive other entries being inserted/removed
and rehashing, until their entry is removed/clear/destroy; key is read-only.

**Errors:** NULL enumerator, detached map, or structural mutation asserts.

**Thread-safety:** caller synchronizes access to the container and payloads.

**Complexity:** O(table slots) time across complete enumeration; no allocation.

## CHUNKED LIST AND WORD MAP

### `NexusDataChunkedList`

```c
typedef struct NexusDataChunkedList {
  byte     **chunks;
  uint_large chunk_count;
  uint_large chunk_capacity;
  uint_large length;
  uint_large element_size;
  uint_large mask;
  uint32     shift;

  NexusDataArena *arena; /* NULL for a list that owns its chunks */
} NexusDataChunkedList;
```

an append-only list of fixed-size elements in address-stable chunks, with inline indexing.

Elements live in chunks of 2^chunk_shift. An index becomes an address with a shift, a mask and one
multiplication, inline in the caller, so a hot loop pays no call per access. Appending never moves an
element; elements are never removed individually, only all at once by clear. Compared with
NexusDataSlabbedList it gives up insertion, removal and reordering for that speed and a smaller
footprint (no ordering metadata). The struct is visible only so the accessors can be inline:
treat every field as private and use the functions.
Payloads support ordinary C type alignment, not over-aligned objects. New slots are unspecified bytes.

**Ownership:** owns its chunks, not resources inside elements.

**Thread-safety:** callers synchronize access to each list and its elements.

### `nexus_data_chunked_list_initialize`

```c
extern void nexus_data_chunked_list_initialize(NexusDataChunkedList *list, uint_large element_size, uint32 chunk_shift);
```

prepares an empty chunked list in caller-provided storage.

**Params:**

- `element_size` bytes per element; at least 1
- `chunk_shift` log2 of elements per chunk, 1 to 23; a chunk is allocated on first need

**Ownership:** list is written in place; release it with nexus_data_chunked_list_release.

**Errors:** NULL list, a zero element_size, or a chunk_shift outside 1 to 23 asserts.

### `nexus_data_chunked_list_release`

```c
extern void nexus_data_chunked_list_release(NexusDataChunkedList *list);
```

frees every chunk and leaves the list empty and reusable only after a new initialize.

**Ownership:** every element pointer expires.

**Errors:** NULL list asserts.

### `nexus_data_chunked_list_chunk_add`

```c
extern void nexus_data_chunked_list_chunk_add(NexusDataChunkedList *list);
```

adds one chunk of storage; the slow path of the inline append.

**Errors:** NULL list asserts.

**Complexity:** O(1) amortized; allocates one chunk, and occasionally doubles the chunk table.

### `nexus_data_chunked_list_at`

```c
NEXUS_INLINE static void *nexus_data_chunked_list_at(const NexusDataChunkedList *list, uint_large index);
```

returns the element at index.

**Returns:** a stable pointer valid until clear or release.

**Errors:** NULL list or an index at or beyond the length asserts.

### `nexus_data_chunked_list_length_get`

```c
NEXUS_INLINE static uint_large nexus_data_chunked_list_length_get(const NexusDataChunkedList *list);
```

returns the number of elements.

**Errors:** NULL list asserts.

### `nexus_data_chunked_list_truncate`

```c
NEXUS_INLINE static void nexus_data_chunked_list_truncate(NexusDataChunkedList *list, uint_large new_length);
```

removes every element at or after new_length and keeps the chunks.

the list returns to an earlier length, so work appended after a recorded length can be undone in O(1).

**Ownership:** pointers to the removed elements expire.

**Errors:** NULL list or a new_length above the current length asserts.

### `nexus_data_chunked_list_clear`

```c
NEXUS_INLINE static void nexus_data_chunked_list_clear(NexusDataChunkedList *list);
```

removes every element and keeps the chunks for reuse.

**Ownership:** every element pointer expires.

**Errors:** NULL list asserts.

### `nexus_data_chunked_list_append_uninitialized`

```c
NEXUS_INLINE static void *nexus_data_chunked_list_append_uninitialized(NexusDataChunkedList *list);
```

appends one slot whose bytes are unspecified.

**Returns:** the stable slot for the caller to fill.

**Errors:** NULL list asserts.

**Complexity:** O(1); a call into the library only when a new chunk is needed.

### `nexus_data_chunked_list_append`

```c
NEXUS_INLINE static void *nexus_data_chunked_list_append(NexusDataChunkedList *list, const void *element);
```

appends a copy of element_size bytes.

**Params:**

- `element` borrowed; copied before return; may refer to a live element of this list

**Returns:** the stable slot holding the copy.

**Errors:** NULL list or element asserts.

### `NexusDataArena`

```c
struct NexusDataArena {
  NexusDataList *blocks;
  byte          *cursor;
  uint_large     remaining;
};
```

a bump allocator whose allocations all live until the arena is released together.

allocations are zeroed, eight-byte aligned and never move. Suited to the syntax trees and expansions of one
compilation, where every object has the same lifetime and freeing one by one would only cost time.

**Ownership:** the arena owns its blocks; release frees every allocation at once. Initialize before use.

**Thread-safety:** callers synchronize access to each arena.

### `nexus_data_arena_initialize`

Summary: prepares an empty arena. Errors: NULL arena asserts.

```c
extern void nexus_data_arena_initialize(NexusDataArena *arena);
```

### `nexus_data_arena_release`

Summary: frees every block; every pointer the arena returned expires. The arena may be initialized again.

```c
extern void nexus_data_arena_release(NexusDataArena *arena);
```

### `nexus_data_arena_allocate`

```c
extern void *nexus_data_arena_allocate(NexusDataArena *arena, uint_large size);
```

returns size zeroed bytes, eight-byte aligned, valid until release.

a size of 0 gives a pointer that is not NULL and may not be read or written through.

### `nexus_data_arena_text_copy`

Summary: copies size bytes of text into the arena and terminates the copy with a NUL byte.

```c
extern char *nexus_data_arena_text_copy(NexusDataArena *arena, const char *text, uint_large size);
```

### `nexus_data_arena_bytes_copy`

```c
extern void *nexus_data_arena_bytes_copy(NexusDataArena *arena, const void *bytes, uint_large size);
```

nexus_data_arena_bytes_copy copies size bytes into the arena, eight-byte aligned.

**Returns:** the copy; for a size of 0 a pointer that is not NULL and may not be read or written through.

**Ownership:** bytes is borrowed; the copy lives in the arena.

**Errors:** a NULL arena, and NULL bytes with a size above 0, are programmer errors (assert).

**Complexity:** O(size).

### `nexus_data_arena_string_copy`

```c
extern char *nexus_data_arena_string_copy(NexusDataArena *arena, const char *string);
```

nexus_data_arena_string_copy copies a NUL-terminated string into the arena.

**Returns:** the copy, or NULL when string is NULL.

**Ownership:** string is borrowed; the copy lives in the arena.

**See:** nexus_data_arena_text_copy, for bytes with a length

### `nexus_data_arena_string_format`

```c
extern char *nexus_data_arena_string_format(NexusDataArena *arena, const char *format, ...);
```

nexus_data_arena_string_format writes printf-style text into the arena, joining strings among other things.

**Returns:** the NUL-terminated text, whatever its length.

**Ownership:** the arguments are borrowed for the call; the text lives in the arena.

**Errors:** a NULL format asserts.

### `nexus_data_list_create_in_arena`

```c
extern NexusDataList *nexus_data_list_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity);
```

nexus_data_list_create_in_arena creates a list whose memory comes from an arena.

Every nexus_data_list\_\* function works on it. It grows by moving its elements to a larger allocation; the outgrown one stays in
the arena, so what was read through an earlier element or data pointer stays readable. The data pointer of a list that has
allocated nothing yet is NULL.

**Params:**

- `arena` borrowed; holds the list and its elements
- `element_size` bytes per element; elements are eight-byte aligned, as the arena's allocations are
- `initial_capacity` elements to allocate at once; 0 allocates on the first append

**Returns:** the list.

**Ownership:** the arena owns the list and releases it; nexus_data_list_destroy does nothing to it.

**Errors:** a NULL arena and an element_size of 0 assert.

**Thread-safety:** callers synchronize access to the list and its arena.

### `nexus_data_stack_create_in_arena`

```c
extern NexusDataStack *nexus_data_stack_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity);
```

nexus_data_stack_create_in_arena creates a stack whose memory comes from an arena.

Every nexus_data_stack\_\* function works on it. It behaves as the list of nexus_data_list_create_in_arena does: growth moves
the elements to a larger allocation and leaves the outgrown one readable in the arena.

**Params:**

- `arena` borrowed; holds the stack and its elements

**Returns:** the stack.

**Ownership:** the arena owns the stack; nexus_data_stack_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena and an element_size of 0 assert.

### `nexus_data_queue_create_in_arena`

```c
extern NexusDataQueue *nexus_data_queue_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity);
```

nexus_data_queue_create_in_arena creates a queue whose memory comes from an arena.

Every nexus_data_queue\_\* function works on it. Growth moves the elements to a larger allocation and leaves the outgrown one
readable in the arena; a queue that is pushed and popped within its capacity takes no further memory.

**Params:**

- `arena` borrowed; holds the queue and its elements

**Returns:** the queue.

**Ownership:** the arena owns the queue; nexus_data_queue_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena and an element_size of 0 assert.

### `nexus_data_ringbuffer_create_in_arena`

```c
extern NexusDataRingBuffer *nexus_data_ringbuffer_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large capacity);
```

nexus_data_ringbuffer_create_in_arena creates a ring buffer whose memory comes from an arena.

Every nexus_data_ringbuffer\_\* function works on it. Like any ring buffer it takes all its memory when it is created.

**Params:**

- `arena` borrowed; holds the ring buffer and its elements

**Returns:** the ring buffer.

**Ownership:** the arena owns the ring buffer; nexus_data_ringbuffer_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena, an element_size of 0 and a capacity of 0 assert.

### `nexus_data_priority_queue_create_in_arena`

```c
extern NexusDataPriorityQueue *nexus_data_priority_queue_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity,
                                                                         NexusDataCompareFunction *compare, void *user_data);
```

nexus_data_priority_queue_create_in_arena creates a priority queue whose memory comes from an arena.

Every nexus_data_priority_queue\_\* function works on it. Growth leaves the outgrown allocation readable in the arena.

**Params:**

- `arena` borrowed; holds the queue and its elements
- `compare` borrowed for the queue's lifetime
- `user_data` borrowed; passed to compare

**Returns:** the priority queue.

**Ownership:** the arena owns the queue; nexus_data_priority_queue_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena or compare and an element_size of 0 assert.

### `nexus_data_hashmap_create_in_arena`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_hashmap_create_in_arena(NexusDataArena *arena, const NexusDataHashMapConfig *config,
                                                                      NexusDataHashMap **out_hashmap);
```

nexus_data_hashmap_create_in_arena creates a HashMap whose memory comes from an arena.

Every nexus_data_hashmap\_\* function works on it. A rehash invalidates the current enumerator as it does on any HashMap; the
old table stays readable in the arena, but it is no longer the map's. Removing and inserting again also rehashes from time to
time, so a map with much such churn keeps taking memory from the arena; clear keeps the table and takes nothing.

**Params:**

- `arena` borrowed; holds the map, its metadata and its entries
- `config` borrowed for the call
- `out_hashmap` out; the map on success, NULL on failure

**Ownership:** the arena owns the map; nexus_data_hashmap_destroy does nothing to it, and releasing the arena frees it.

**Errors:**

a NULL arena, config or out_hashmap and an invalid config assert. Returns an entropy error only when config has no
seed and system seeding fails.

### `nexus_data_slabbed_list_create_in_arena`

```c
extern NexusDataSlabbedList *nexus_data_slabbed_list_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity,
                                                                     uint_large slab_capacity);
```

nexus_data_slabbed_list_create_in_arena creates a slabbed list whose memory comes from an arena.

Every nexus_data_slabbed_list\_\* function works on it. Elements keep their addresses as in any slabbed container. Slabs and ordering
storage come from the arena; elements are aligned as in a container that owns its memory.

**Params:**

- `arena` borrowed; holds the list and its elements
- `slab_capacity` slots per slab; 0 selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY

**Returns:** the list.

**Ownership:** the arena owns the list; nexus_data_slabbed_list_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena and an element_size of 0 assert.

### `nexus_data_slabbed_stack_create_in_arena`

```c
extern NexusDataSlabbedStack *nexus_data_slabbed_stack_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity,
                                                                       uint_large slab_capacity);
```

nexus_data_slabbed_stack_create_in_arena creates a slabbed stack whose memory comes from an arena.

Every nexus_data_slabbed_stack\_\* function works on it. Elements keep their addresses as in any slabbed container. Slabs and ordering
storage come from the arena; elements are aligned as in a container that owns its memory.

**Params:**

- `arena` borrowed; holds the stack and its elements
- `slab_capacity` slots per slab; 0 selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY

**Returns:** the stack.

**Ownership:** the arena owns the stack; nexus_data_slabbed_stack_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena and an element_size of 0 assert.

### `nexus_data_slabbed_queue_create_in_arena`

```c
extern NexusDataSlabbedQueue *nexus_data_slabbed_queue_create_in_arena(NexusDataArena *arena, uint_large element_size, uint_large initial_capacity,
                                                                       uint_large slab_capacity);
```

nexus_data_slabbed_queue_create_in_arena creates a slabbed queue whose memory comes from an arena.

Every nexus_data_slabbed_queue\_\* function works on it. Elements keep their addresses as in any slabbed container. Slabs and ordering
storage come from the arena; elements are aligned as in a container that owns its memory.

**Params:**

- `arena` borrowed; holds the queue and its elements
- `slab_capacity` slots per slab; 0 selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY

**Returns:** the queue.

**Ownership:** the arena owns the queue; nexus_data_slabbed_queue_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena and an element_size of 0 assert.

### `nexus_data_slabbed_priority_queue_create_in_arena`

```c
extern NexusDataSlabbedPriorityQueue *nexus_data_slabbed_priority_queue_create_in_arena(NexusDataArena *arena, uint_large element_size,
                                                                                        uint_large initial_capacity, uint_large slab_capacity,
                                                                                        NexusDataCompareFunction *compare, void *user_data);
```

nexus_data_slabbed_priority_queue_create_in_arena creates a slabbed priority queue whose memory comes from an arena.

Every nexus_data_slabbed_priority_queue\_\* function works on it. Elements keep their addresses as in any slabbed container. Slabs and ordering
storage come from the arena; elements are aligned as in a container that owns its memory.

**Params:**

- `arena` borrowed; holds the queue and its elements
- `slab_capacity` slots per slab; 0 selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY
- `compare` borrowed for the queue's lifetime
- `user_data` borrowed; passed to compare

**Returns:** the priority queue.

**Ownership:** the arena owns the queue; nexus_data_slabbed_priority_queue_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena or compare and an element_size of 0 assert.

### `nexus_data_slabbed_hashmap_create_in_arena`

```c
extern NEXUS_NODISCARD NexusError *nexus_data_slabbed_hashmap_create_in_arena(NexusDataArena *arena, const NexusDataHashMapConfig *config,
                                                                              uint_large slab_capacity, NexusDataSlabbedHashMap **out_hashmap);
```

nexus_data_slabbed_hashmap_create_in_arena creates a slabbed HashMap whose memory comes from an arena.

Every nexus_data_slabbed_hashmap\_\* function works on it. Keys and values keep their addresses as in any slabbed HashMap. A
rehash takes a new table from the arena, as removing and inserting again does from time to time.

**Params:**

- `arena` borrowed; holds the map and its entries
- `config` borrowed for the call
- `slab_capacity` slots per slab; 0 selects NEXUS_DATA_SLAB_DEFAULT_CAPACITY
- `out_hashmap` out; the map on success, NULL on failure

**Ownership:** the arena owns the map; nexus_data_slabbed_hashmap_destroy does nothing to it, and releasing the arena frees it.

**Errors:**

a NULL arena, config or out_hashmap and an invalid config assert. Returns an entropy error only when config has no
seed and system seeding fails.

### `nexus_data_chunked_list_initialize_in_arena`

```c
extern void nexus_data_chunked_list_initialize_in_arena(NexusDataArena *arena, NexusDataChunkedList *list, uint_large element_size,
                                                        uint32 chunk_shift);
```

nexus_data_chunked_list_initialize_in_arena prepares an empty chunked list whose chunks come from an arena.

Every nexus_data_chunked_list\_\* function works on it. The list struct stays the caller's; only its chunks and chunk table are
in the arena.

**Params:**

- `arena` borrowed; holds the chunks
- `element_size` bytes per element; elements in a chunk are aligned to eight bytes at most
- `chunk_shift` log2 of elements per chunk, 1 to 23; a chunk is allocated on first need

**Ownership:**

the arena owns the chunks. nexus_data_chunked_list_release empties the list and frees nothing; releasing the arena
frees the chunks.

**Errors:** a NULL arena or list, a zero element_size, or a chunk_shift outside 1 to 23 asserts.

### `NexusDataWordMap`

```c
typedef struct NexusDataWordMap NexusDataWordMap;
```

an owning open-addressing hash map from fixed-width integer-word keys to integer-word values, emptied in O(1).

A key is key_words uint_large words (1 to 4) and a value value_words words (1 to 4), compared and hashed
directly with no callbacks, so lookups are a few instructions plus the probe. Linear probing in a
power-of-two table kept at most half full. clear advances an epoch instead of touching slots, so a map
that is emptied often (a memo for one unit of work) costs nothing to reset and stays cache-resident.
Entries are never removed individually. Keys are compared exactly.

**Ownership:** owns its table and copies keys and values by value.

**Thread-safety:** callers synchronize access to each map.

### `nexus_data_word_map_create`

```c
extern NexusDataWordMap *nexus_data_word_map_create(uint32 key_words, uint32 value_words, uint_large initial_capacity);
```

creates an empty word map.

**Params:**

- `key_words` words per key, 1 to 4
- `value_words` words per value, 1 to 4
- `initial_capacity` entries to hold before the first growth; rounded up to a power of two, at least 8

**Returns:** the owned map.

**Ownership:** caller destroys it with nexus_data_word_map_destroy.

**Errors:** a key_words or value_words outside 1 to 4 asserts. Allocation follows Nexus policy.

### `nexus_data_word_map_create_in_arena`

```c
extern NexusDataWordMap *nexus_data_word_map_create_in_arena(NexusDataArena *arena, uint32 key_words, uint32 value_words,
                                                             uint_large initial_capacity);
```

nexus_data_word_map_create_in_arena creates a word map whose memory comes from an arena.

Every nexus_data_word_map\_\* function works on it. A growth takes a new table from the arena; clear keeps the table and takes
nothing.

**Params:**

- `arena` borrowed; holds the map and its table

**Returns:** the map.

**Ownership:** the arena owns the map; nexus_data_word_map_destroy does nothing to it, and releasing the arena frees it.

**Errors:** a NULL arena and a key_words or value_words outside 1 to 4 assert.

### `nexus_data_word_map_destroy`

```c
extern void nexus_data_word_map_destroy(NexusDataWordMap *map);
```

destroys the map and its table.

**Ownership:** consumes map; NULL is a no-op; every value pointer expires.

### `nexus_data_word_map_clear`

```c
extern void nexus_data_word_map_clear(NexusDataWordMap *map);
```

removes every entry in O(1) and keeps the table.

**Ownership:** every value pointer expires.

**Errors:** NULL map asserts.

**Complexity:** O(1) time, no allocation.

### `nexus_data_word_map_length_get`

```c
extern uint_large nexus_data_word_map_length_get(const NexusDataWordMap *map);
```

returns the number of entries.

**Errors:** NULL map asserts.

### `nexus_data_word_map_get`

```c
extern uint_large *nexus_data_word_map_get(const NexusDataWordMap *map, const uint_large *key);
```

finds the value stored for key.

**Params:**

- `key` key_words words; borrowed

**Returns:** the value's words, writable in place, or NULL when the key is absent.

**Ownership:** the pointer expires at the next insert, clear or destroy.

**Errors:** NULL map or key asserts.

**Complexity:** O(1) expected.

### `nexus_data_word_map_insert`

```c
extern uint_large *nexus_data_word_map_insert(NexusDataWordMap *map, const uint_large *key);
```

adds an entry for a key that is not yet present.

**Params:**

- `key` key_words words; copied

**Returns:** the new value's words, unspecified until the caller writes them.

**Ownership:** the pointer expires at the next insert, clear or destroy.

**Errors:** NULL map or key, or a key already present, asserts.

**Complexity:** O(1) amortized; a growth rehashes the live entries.

## REALS

### `nexus_real64_is_finite`

```c
static NEXUS_INLINE boolean nexus_real64_is_finite(real64 value);
```

TRUE when value is neither NaN nor +/-infinity.

value == value is FALSE only for NaN (the standard portable NaN test, no \<math.h>
needed); the range check against the type's largest finite value catches both infinities.

**See:** nexus_real32_is_finite, nexus_real_is_finite

### `nexus_real32_is_finite`

Summary: nexus_real64_is_finite for a real32.

```c
static NEXUS_INLINE boolean nexus_real32_is_finite(real32 value);
```

### `nexus_real_is_finite`

Summary: nexus_real64_is_finite for the configured f_real.

```c
static NEXUS_INLINE boolean nexus_real_is_finite(f_real value);
```

### `nexus_real_finite_or_zero`

```c
static NEXUS_INLINE f_real nexus_real_finite_or_zero(f_real value);
```

value if finite, otherwise 0 -- scrubs NaN/Inf before they poison an accumulator.

### `nexus_real_epsilon`

```c
static NEXUS_INLINE f_real nexus_real_epsilon(void);
```

IEEE-754 machine epsilon for the configured f_real (FLT_EPSILON or DBL_EPSILON) -- a silicon property, not a tunable.

### `NexusRealRoundMode`

```c
typedef enum NexusRealRoundMode {
  /* Toward negative infinity. */
  NRRM_FLOOR,
  /* Toward positive infinity. */
  NRRM_CEIL,
  /* Toward zero. */
  NRRM_TRUNC,
  /* Nearest; a halfway value moves away from zero. */
  NRRM_ROUND,
  /* Nearest; a halfway value moves to the nearest even candidate (banker's rounding). */
  NRRM_ROUND_EVEN,

  NRRM_COUNT
} NexusRealRoundMode;
```

how nexus_real\*\_round and nexus_real_round_to_decimals round a value that falls exactly between two candidates.

### `nexus_real32_round`

```c
extern real32 nexus_real32_round(real32 value, NexusRealRoundMode mode);
```

rounds a 32-bit float to the nearest integer value (still returned as a float) per mode.

### `nexus_real64_round`

```c
extern real64 nexus_real64_round(real64 value, NexusRealRoundMode mode);
```

rounds a 64-bit float to the nearest integer value (still returned as a float) per mode.

### `nexus_real_round`

```c
extern f_real nexus_real_round(f_real value, NexusRealRoundMode mode);
```

rounds the configured f_real to the nearest integer value (still returned as an f_real) per mode.

### `nexus_real_round_to_decimals`

```c
extern f_real nexus_real_round_to_decimals(f_real value, uint32 decimal_places, NexusRealRoundMode mode);
```

rounds value to decimal_places fractional digits per mode, returned as an f_real (e.g. round_to_decimals(3.14159, 2, NRRM_ROUND) -> 3.14).

scale-round-unscale (value \* 10^decimal_places, round to an integer, divide back
down) -- decimal_places is clamped to 0-17 (f_real's useful decimal precision ceiling; beyond
that 10^n itself starts losing representable precision, so a larger request couldn't be
honored exactly regardless).

## STRINGS

### `nexus_strings_character_is_digit`

```c
static NEXUS_INLINE boolean nexus_strings_character_is_digit(char character);
```

nexus_strings_character_is_digit, \_is_letter and \_is_alphanumeric classify one ASCII byte, whatever the locale.

**Returns:** TRUE for '0' to '9', for 'a' to 'z' and 'A' to 'Z', and for either, respectively.

### `nexus_strings_character_is_letter`

```c
static NEXUS_INLINE boolean nexus_strings_character_is_letter(char character);
```

### `nexus_strings_character_is_alphanumeric`

```c
static NEXUS_INLINE boolean nexus_strings_character_is_alphanumeric(char character);
```

### `nexus_strings_character_hex_value`

Summary: the value of a hexadecimal digit of either case, or -1 for any other byte.

```c
static NEXUS_INLINE int32 nexus_strings_character_hex_value(char character);
```

### `nexus_strings_string_length_get`

```c
static NEXUS_INLINE uint64 nexus_strings_string_length_get(const char *string);
```

### `nexus_strings_string_bytes_get`

```c
static NEXUS_INLINE const byte *nexus_strings_string_bytes_get(const char *string);
```

borrows string as read-only bytes without copying; NULL string asserts.

### `nexus_strings_string_equals`

```c
static NEXUS_INLINE boolean nexus_strings_string_equals(const char *left, const char *right);
```

TRUE if two nul-terminated strings have identical contents.

### `nexus_strings_string_is_empty`

```c
static NEXUS_INLINE boolean nexus_strings_string_is_empty(const char *string);
```

TRUE if string is empty.

### `nexus_strings_string_length_get_bounded`

```c
extern uint_large nexus_strings_string_length_get_bounded(const char *string, uint_large capacity);
```

the length of string, reading at most capacity bytes of it.

**Returns:** the number of bytes before the NUL, or capacity when none of the first capacity bytes is NUL.

for text from an untrusted source, which may not be terminated: a result below capacity says that it is.

**Errors:** a NULL string asserts.

### `nexus_strings_string_whitespace_skip`

```c
extern const char *nexus_strings_string_whitespace_skip(const char *string);
```

the first byte of string that is not ASCII whitespace (space, tab, newline, vertical tab, form feed, carriage return).

**Ownership:** returned pointer borrows storage from string; do not free.

**Errors:** a NULL string asserts.

### `nexus_strings_string_equals_ignoring_whitespace`

```c
extern boolean nexus_strings_string_equals_ignoring_whitespace(const char *left, const char *right);
```

TRUE if the two strings are identical once all ASCII whitespace is removed from both.

whitespace does not separate anything here, so "ab" equals "a b".

**Errors:** NULL arguments assert.

### `nexus_strings_string_identifier_length_get`

```c
extern uint_large nexus_strings_string_identifier_length_get(const char *string);
```

the number of bytes at the start of string that are ASCII letters, digits or '\_'.

**Returns:** zero when string starts with anything else. A leading digit counts, so this does not validate a C identifier.

**Errors:** a NULL string asserts.

### `nexus_strings_string_starts_with`

```c
extern boolean nexus_strings_string_starts_with(const char *string, const char *prefix);
```

TRUE if string begins with prefix. An empty prefix always matches.

### `nexus_strings_string_ends_with`

```c
extern boolean nexus_strings_string_ends_with(const char *string, const char *suffix);
```

TRUE if string ends with suffix. An empty suffix always matches.

### `nexus_strings_string_contains`

```c
extern boolean nexus_strings_string_contains(const char *string, const char *substring);
```

TRUE if string contains substring. An empty substring always matches.

### `nexus_strings_string_contains_ignoring_case`

```c
extern boolean nexus_strings_string_contains_ignoring_case(const char *string, const char *substring);
```

TRUE if string contains substring, ignoring the case of ASCII letters. An empty substring always matches.

### `nexus_strings_string_compare`

```c
extern int32 nexus_strings_string_compare(const char *left, const char *right);
```

nexus_strings_string_compare orders two strings by their bytes, as unsigned.

**Returns:** below 0 when left sorts first, 0 when they are equal, above 0 when right sorts first.

**Errors:** NULL arguments assert.

### `nexus_strings_string_pointer_compare`

```c
extern int32 nexus_strings_string_pointer_compare(const void *left, const void *right, void *user_data);
```

nexus_strings_string_pointer_compare is nexus_strings_string_compare as a NexusDataCompareFunction.

each element is a const char pointer, or a struct whose first member is one, so an array of named things sorts and is
searched by name.

**Params:**

- `user_data` unused; may be NULL

**Errors:** a NULL element string asserts.

### `nexus_strings_string_array_find`

```c
extern uint_large nexus_strings_string_array_find(const char *const *strings, uint_large count, const char *string);
```

nexus_strings_string_array_find gives the index of the first of count strings equal to string.

**Returns:** that index, from 0, or count when there is none.

**Ownership:** borrows both for the call.

**Errors:**

a NULL string, NULL strings with a count above 0, and a NULL element reached are programmer errors
(assert).

**Complexity:** O(total length compared).

### `nexus_strings_string_equals_nullable`

```c
extern boolean nexus_strings_string_equals_nullable(const char *left, const char *right);
```

nexus_strings_string_equals_nullable compares strings that may be absent.

**Returns:** TRUE when both are NULL or both hold the same bytes.

### `nexus_strings_string_compare_ignoring_case`

```c
extern int32 nexus_strings_string_compare_ignoring_case(const char *left, const char *right);
```

orders two strings by their bytes, ignoring the case of ASCII letters, for sorting names.

**Returns:** below 0 when left sorts first, 0 when they are equal apart from case, above 0 when right sorts first.

**Errors:** NULL arguments assert.

### `nexus_strings_string_find`

```c
extern const char *nexus_strings_string_find(const char *string, const char *substring);
```

returns a pointer to the first occurrence of substring in string, or NULL if absent.

**Ownership:** returned pointer borrows storage from string; do not free.

### `nexus_strings_string_find_last`

```c
extern const char *nexus_strings_string_find_last(const char *string, const char *substring);
```

returns a pointer to the last occurrence of substring in string, or NULL if absent. Overlapping matches count.

an empty substring matches at the end of string.

**Ownership:** returned pointer borrows storage from string; do not free.

### `nexus_strings_string_edit_distance`

```c
extern uint32 nexus_strings_string_edit_distance(const char *left, const char *right);
```

the edit distance between two strings: insertions, deletions, substitutions and swaps of neighbouring bytes cost one.

**Returns:** the distance, or 0xFFFFFFFF when either string is longer than 255 bytes.

### `nexus_strings_string_closest`

```c
extern const char *nexus_strings_string_closest(const char *name, const char *const *candidates, uint_large count);
```

the candidate nearest to name, as a "did you mean" suggestion, or NULL when none is close enough.

close enough is a distance of at most a third of name's length (at least 1, at most 3); a candidate that name is
a prefix of (three or more bytes) counts as one edit away.

**Ownership:** the result is one of the candidates; do not free.

### `nexus_strings_utf8_encode`

Summary: writes the UTF-8 encoding of a Unicode scalar value into out (at least four bytes) and returns its length from one to four.

```c
extern uint32 nexus_strings_utf8_encode(uint32 value, byte *out);
```

### `nexus_strings_utf8_decode`

```c
extern uint32 nexus_strings_utf8_decode(const byte *text, uint_large length, uint32 *out_value);
```

reads the Unicode scalar value starting UTF-8 text and returns the bytes
it takes, from one to four.

A malformed sequence (a stray continuation, an overlong form, a surrogate, a
value beyond U+10FFFF or a sequence cut short) reads as U+FFFD and takes its
longest well-formed beginning, at least one byte, as Unicode recommends, so
reading on always advances.

**Params:**

- `text` borrowed; length bytes
- `length` at least 1
- `out_value` out

**Errors:** NULL text or out_value, or a length of 0, asserts.

### `nexus_strings_utf8_is_valid`

```c
extern boolean nexus_strings_utf8_is_valid(const void *text, uint_large size);
```

TRUE when size bytes of text are well-formed UTF-8. A NUL byte is one character like any other.

**Returns:** FALSE at any malformed sequence; TRUE for a size of 0.

**Ownership:** borrows text for the call.

**Errors:** a NULL text with a size above 0 asserts.

**Complexity:** O(size).

### `nexus_strings_utf8_prefix_size_get`

```c
static NEXUS_INLINE uint_large nexus_strings_utf8_prefix_size_get(const char *text, uint_large size, uint_large limit);
```

nexus_strings_utf8_prefix_size_get gives how many leading bytes of UTF-8 text fit in limit without cutting a character.

**Params:**

- `text` borrowed; size bytes of well-formed UTF-8

**Returns:** size when it is within limit, otherwise the start of the character that would be cut.

**Ownership:** borrows text for the call.

**Errors:** a NULL text with a size above 0 asserts.

### `nexus_strings_string_duplicate`

```c
extern char *nexus_strings_string_duplicate(const char *string);
```

nexus_strings_string_duplicate copies a NUL-terminated string to the heap.

**Returns:** the copy, or NULL when string is NULL.

**Ownership:** string is borrowed; the caller frees the copy with nexus_memory_deallocate.

**See:** nexus_data_arena_string_copy, for a copy that lives in an arena

### `nexus_strings_bytes_equal_ignoring_case`

```c
extern boolean nexus_strings_bytes_equal_ignoring_case(const char *text, uint_large size, const char *string);
```

TRUE when the size bytes of text are string, ignoring ASCII case.

for a piece of a longer text, which no NUL byte ends. A NUL byte among the size bytes matches nothing.

**Returns:** whether they are equal; the sizes have to be.

**Ownership:** borrows text and string for the call.

**Errors:** a NULL string, or a NULL text with a size above 0, asserts.

**Complexity:** O(size).

### `NexusStringFormatResult`

```c
typedef struct NexusStringFormatResult {
  uint_large written_length;
  uint_large required_length;
  boolean    truncated;
} NexusStringFormatResult;
```

reports the outcome of a bounded, truncation-tolerant format/write operation.

**Fields:**

- `written_length` characters actually written into the destination, excluding the null terminator
- `required_length` characters the full, untruncated output would have needed, excluding the null terminator
- `truncated` TRUE when required_length exceeded what the destination could hold

### `nexus_strings_vstring_format_with_truncation`

```c
static NEXUS_INLINE NexusStringFormatResult nexus_strings_vstring_format_with_truncation(char *string, uint_large max_string_length,
                                                                                         const char *format, va_list args);
```

formats format+args into string (capacity max_string_length), truncating rather than overflowing -- the va_list-accepting core behind nexus_strings_string_format_with_truncation.

one stbsp_vsnprintf call: it already reports the full required length in the same
call that writes the (possibly truncated) text, so there's no separate measuring pass and no
va_copy concern here, unlike a strict non-truncating variant that would need two passes.

### `nexus_strings_string_format_with_truncation`

```c
static NEXUS_INLINE NexusStringFormatResult nexus_strings_string_format_with_truncation(char *string, uint_large max_string_length,
                                                                                        const char *format, ...);
```

formats format+... into string (capacity max_string_length), truncating rather than overflowing. See NexusStringFormatResult.

### `NexusStringBuilderMode`

```c
typedef enum NexusStringBuilderMode {
  /* Caller-owned buffer, fixed capacity -- an append that would overflow it returns a real NexusError instead of writing anything. */
  NSBM_FIXED,
  /* Nexus-owned buffer via nexus_memory_allocate/reallocate, grown (doubled) on demand -- an append can't fail for lack of room. */
  NSBM_GROWABLE,

  NSBM_COUNT
} NexusStringBuilderMode;
```

which storage mode a NexusStringBuilder uses -- chosen once, at creation.

### `NexusStringBuilder`

```c
typedef struct NexusStringBuilder {
  char                  *buffer;
  uint_large             length;
  uint_large             capacity;
  NexusStringBuilderMode mode;
} NexusStringBuilder;
```

a Go strings.Builder-style incremental string buffer -- see nexus_strings_string_builder_create_fixed / create_growable.

**Fields:**

- `buffer` NULL until first written to in NSBM_GROWABLE mode; always the caller's pointer in NSBM_FIXED mode
- `length` bytes written so far, excluding the null terminator
- `capacity` current usable size of buffer, excluding the null terminator's byte

### `nexus_strings_string_builder_create_fixed`

```c
static NEXUS_INLINE NexusStringBuilder nexus_strings_string_builder_create_fixed(char *buffer, uint_large capacity);
```

a NexusStringBuilder over a caller-owned, fixed-size buffer -- appends past capacity return a real NexusError; nothing is ever allocated or freed.

**Params:**

- `buffer` at least 1 byte; immediately null-terminated

### `nexus_strings_string_builder_create_growable`

```c
static NEXUS_INLINE NexusStringBuilder nexus_strings_string_builder_create_growable(uint_large initial_capacity);
```

a NexusStringBuilder over a Nexus-owned, growable buffer -- appends never fail for lack of room; nexus_strings_string_builder_destroy must be called when done.

nothing is actually allocated until the first append -- initial_capacity is only a
hint for that first allocation (0 means "use the built-in default").

### `nexus_strings_string_builder_string_get`

```c
static NEXUS_INLINE const char *nexus_strings_string_builder_string_get(const NexusStringBuilder *builder);
```

the builder's current content -- a NUL-terminated view into its own buffer, valid until the next append/reset/destroy.

### `nexus_strings_string_builder_length_get`

```c
static NEXUS_INLINE uint_large nexus_strings_string_builder_length_get(const NexusStringBuilder *builder);
```

bytes written so far, excluding the null terminator.

### `nexus_strings_string_builder_reset`

```c
static NEXUS_INLINE void nexus_strings_string_builder_reset(NexusStringBuilder *builder);
```

rewinds the builder to empty without releasing NSBM_GROWABLE's buffer or touching NSBM_FIXED's caller-owned one -- a later append reuses whatever capacity is already there.

### `nexus_strings_string_builder_destroy`

```c
static NEXUS_INLINE void nexus_strings_string_builder_destroy(NexusStringBuilder *builder);
```

releases a NSBM_GROWABLE builder's buffer. A no-op for NSBM_FIXED (the caller owns that buffer, not the builder).

### `NEXUS_ERROR_STRINGS_FACILITY`

```c
#define NEXUS_ERROR_STRINGS_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('S', 'T', 'R', 'S')
```

the facility identifier for synthetic strings-subsystem errors -- currently just a NSBM_FIXED builder's capacity being exceeded, which isn't an OS errno condition.

### `NexusStringsErrorCategory`

```c
typedef enum NexusStringsErrorCategory {
  NSEC_GENERIC,

  NSEC_COUNT
} NexusStringsErrorCategory;
```

categories within NexusStringsError; currently just NSEC_GENERIC.

### `NEXUS_STRINGS_ERROR_LIST`

```c
#define NEXUS_STRINGS_ERROR_LIST(X, library, facility)                                                                                               \
  X(NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED, NSEC_GENERIC, 1, library, facility)                                                                       \
  X(NEXUS_STRINGS_ERROR_INVALID_NUMBER, NSEC_GENERIC, 2, library, facility)                                                                          \
  X(NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE, NSEC_GENERIC, 3, library, facility)
```

### `NexusStringsError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusStringsError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_STRINGS_FACILITY, NEXUS_STRINGS_ERROR_LIST)
```

### `nexus_strings_string_append`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_append(char *string, uint_large capacity, const char *text);
```

appends text to an existing NUL-terminated string.

copies the complete text, including its terminator, or leaves
string unchanged when it does not fit. Overlapping text is supported.

**Params:**

- `string` mutable destination, terminated within capacity
- `capacity` destination size in bytes, including the terminator
- `text` borrowed NUL-terminated text; may be string or a suffix of it

**Ownership:** all storage remains caller-owned; nothing is allocated or retained.

**Errors:**

NULL arguments, zero capacity, or an unterminated destination are
programmer errors (assert). Returns NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED
when the complete result and terminator do not fit.

**Thread-safety:** caller synchronizes access to shared destination storage.

**Complexity:** O(destination length + text length) time, O(1) extra space.

### `nexus_strings_string_append_formatted`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_append_formatted(char *string, uint_large capacity, const char *format, ...);
```

appends printf-style formatted text to an existing string.

measures the formatted text before writing it. The complete
output and terminator are appended, or string is unchanged on capacity
failure. Formatting inputs must remain stable across both passes.

**Params:**

- `string` mutable destination, terminated within capacity
- `capacity` destination size in bytes, including the terminator
- `format` borrowed NUL-terminated printf-style format

**Ownership:**

all storage remains caller-owned; nothing is allocated or retained.
format and storage referenced by pointer arguments must not overlap the
destination buffer.

**Errors:**

NULL string/format, zero capacity, an unterminated destination, an
overlapping format, a negative formatted length or one at least
INT32_MAX_VAL, or a length change between passes are programmer errors
(assert). Returns NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED when the complete
output and terminator do not fit.

**Thread-safety:** caller synchronizes shared destination and formatting inputs.

**Complexity:** O(destination length + formatting work) time, O(1) extra space.

**See:** nexus_strings_string_append

### `nexus_strings_string_append_character`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_append_character(char *string, uint_large capacity, char character);
```

appends one non-NUL character byte to an existing string.

**Params:**

- `string` mutable destination, terminated within capacity
- `capacity` destination size in bytes, including the terminator
- `character` one byte, not a Unicode code point; must not be NUL

**Ownership:** storage remains caller-owned; nothing is allocated or retained.

**Errors:**

a NULL string, zero capacity, an unterminated destination, or a NUL
character is a programmer error (assert). Returns
NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED without changing string when the
character and terminator do not fit.

**Thread-safety:** caller synchronizes access to shared destination storage.

**Complexity:** O(destination length) time, O(1) extra space.

### `nexus_strings_string_replace_all`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_replace_all(char *string, uint_large capacity, const char *substring,
                                                                    const char *replacement);
```

replaces all non-overlapping occurrences of substring in string.

matches case-sensitive bytes from left to right in the original
string. Inserted text is not searched again. An empty replacement deletes
matches. The complete result is written in place, or string is unchanged
when it does not fit. No match leaves string unchanged and succeeds.

**Params:**

- `string` mutable destination, terminated within capacity
- `capacity` destination size in bytes, including the terminator
- `substring` borrowed nonempty NUL-terminated pattern
- `replacement` borrowed NUL-terminated text; may be empty

**Ownership:**

all storage remains caller-owned; nothing is allocated or retained.
substring and replacement must not overlap destination storage.

**Errors:**

NULL arguments, zero capacity, an unterminated destination, an empty
substring, or overlapping pattern/replacement storage are programmer errors
(assert). Returns NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED when the complete
result and terminator do not fit.

**Thread-safety:** caller synchronizes access to shared destination storage.

**Complexity:**

O(n \* m + output length) worst-case time for n input bytes and
m pattern bytes; O(1) extra space.

### `nexus_strings_string_replace_all_formatted`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_replace_all_formatted(char *string, uint_large capacity, const char *substring,
                                                                              const char *format, ...);
```

replaces every substring match with printf-style formatted text.

uses nexus_strings_string_replace_all's matching and capacity
rules. Measures the replacement, renders it once into the first match's
final location, then copies that text into subsequent matches. A format
producing empty text deletes matches. No match succeeds without formatting.
Formatting inputs must remain stable across the measuring and writing
passes. The destination is unchanged on capacity failure.

**Params:**

- `string` mutable destination, terminated within capacity
- `capacity` destination size in bytes, including the terminator
- `substring` borrowed nonempty NUL-terminated pattern
- `format` borrowed NUL-terminated printf-style replacement format

**Ownership:**

all storage remains caller-owned; nothing is allocated or retained.
substring, format, and storage referenced by pointer arguments must not
overlap the destination buffer.

**Errors:**

NULL arguments, zero capacity, an unterminated destination, an empty
substring, overlapping pattern/format storage, a negative formatted length
or one at least INT32_MAX_VAL, or a length change between formatting passes
are programmer errors (assert). Returns
NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED when the complete result and
terminator do not fit.

**Thread-safety:** caller synchronizes shared destination and formatting inputs.

**Complexity:**

O(n \* m + output length + formatting work) worst-case time for
n input bytes and m pattern bytes; O(1) extra space.

**See:** nexus_strings_string_replace_all

### `nexus_strings_string_builder_append`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_builder_append(NexusStringBuilder *builder, const char *text);
```

appends text to builder -- see NexusStringBuilderMode for what happens on overflow.

### `nexus_strings_string_builder_append_formatted`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_builder_append_formatted(NexusStringBuilder *builder, const char *format, ...);
```

like nexus_strings_string_builder_append, but format+... printf-style.

### `NexusJsonKind`

```c
typedef enum NexusJsonKind {
  NJK_NULL,
  NJK_BOOLEAN,
  NJK_NUMBER,
  NJK_STRING,
  NJK_ARRAY,
  NJK_OBJECT
} NexusJsonKind;
```

JSON (RFC 8259) read strictly into an arena, and written into a string builder.

nexus_json_parse builds the whole value tree in the arena the caller owns, so there is nothing to free but the arena.
Strings are decoded to UTF-8 (\\u escapes, surrogate pairs included). An object keeps its members in order.
Nothing is repaired or silently changed; nexus_json_parse lists what is refused.
A number keeps its text as written, so no digits are lost, and has its nearest double in real. The integer field
holds the exact value of a number written without fraction or exponent. It is 0 for a number written with either,
also a whole one such as 1.0 or 1e3, and nexus_json_member_int64_get answers its fallback for such a number.
Fields (NexusJson):
kind           one of NexusJsonKind
boolean_value  the value of a boolean
integer        the value of a number written as an integer, otherwise 0
real           the nearest double to a number
text           a string's text, decoded; a number's text as written
items          the elements of an array, the values of an object (count of them)
keys           the keys of an object, parallel to items

**Thread-safety:** none; a value tree is read-only after parsing.

### `NexusJson`

```c
typedef struct NexusJson NexusJson;
```

### `NEXUS_ERROR_JSON_FACILITY`, `NEXUS_JSON_ERROR_LIST`, `NexusJsonError`

```c
#define NEXUS_ERROR_JSON_FACILITY                   NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('J', 'S', 'O', 'N')
#define NEXUS_JSON_ERROR_LIST(X, library, facility) X(NEXUS_JSON_ERROR_REFUSED, 0U, 1U, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusJsonError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_JSON_FACILITY, NEXUS_JSON_ERROR_LIST)
```

### `nexus_json_parse`

```c
extern NEXUS_NODISCARD NexusError *nexus_json_parse(NexusDataArena *arena, const char *text, uint_large size, const NexusJson **out_value);
```

parses a JSON text of size bytes into the arena, refusing anything it would have to guess at or change.

Refused: a syntax error; text after the value; nesting over 64 arrays or objects; a key repeated in one object
(compared decoded); an integer outside int64; a number with fraction or exponent whose double would be infinite, or
zero although the number is not (denormals are read); a leading zero; an unknown or incomplete escape; a raw control
character in a string; a surrogate that is not half of a pair; invalid UTF-8; a NUL byte or \\u0000.

**Params:**

- `text` borrowed, size bytes, needs no terminator; may be NULL when size is 0
- `out_value` out; the value, NULL on every failure

**Ownership:** the value and everything it points to live in the arena; a failed parse leaves its allocations there too.

**Errors:**

NULL arena or out_value, or NULL text with a size, is a programmer error (asserts). Returns
NEXUS_JSON_ERROR_REFUSED with the message "\<fault> at byte \<offset from 0>". Bytes are checked for NUL and UTF-8
before the grammar, so such a fault is reported ahead of an earlier syntax error.

**Complexity:** O(size + members \* log(members)).

### `nexus_json_member_get`

Summary: the value of an object's member, or NULL when it is not an object or has no such member.

```c
extern const NexusJson *nexus_json_member_get(const NexusJson *object, const char *key);
```

### `nexus_json_member_text_get`

Summary: the text of a string member, or NULL when it is absent or not a string.

```c
extern const char *nexus_json_member_text_get(const NexusJson *object, const char *key);
```

### `nexus_json_member_text_equals`

Summary: nexus_json_member_text_equals tells whether the object's member is a string equal to text.

```c
static NEXUS_INLINE boolean nexus_json_member_text_equals(const NexusJson *object, const char *key, const char *text);
```

### `nexus_json_number_is_integer`

```c
extern boolean nexus_json_number_is_integer(const NexusJson *value);
```

nexus_json_number_is_integer tells a number written without fraction or exponent, whose "integer" is exact.

**Returns:** FALSE for any other number, for a value of another kind and for NULL.

### `nexus_json_member_int64_get`

Summary: the integer of a number member, or fallback when it is absent, not a number or written with a fraction or exponent.

```c
extern int64 nexus_json_member_int64_get(const NexusJson *object, const char *key, int64 fallback);
```

### `nexus_json_int64_read`

```c
extern boolean nexus_json_int64_read(const NexusJson *value, int64 minimum, int64 maximum, int64 *out_number);
```

nexus_json_int64_read reads an integer from a JSON value, refusing anything else.

For input that must be right, where nexus_json_member_int64_get takes a fallback. Refused are NULL, a value
that is not a number, a number written with a fraction or exponent and one outside minimum..maximum.

**Params:**

- `value` nullable, as nexus_json_member_get returns it
- `out_number` out; written only on TRUE

**Returns:** TRUE when out_number holds the number.

**Errors:** a NULL out_number and a minimum above maximum are programmer errors (assert).

### `nexus_json_int8_read`

Summary: nexus_json_int64_read for int8.

```c
static NEXUS_INLINE boolean nexus_json_int8_read(const NexusJson *value, int8 minimum, int8 maximum, int8 *out_number);
```

### `nexus_json_int16_read`

Summary: nexus_json_int64_read for int16.

```c
static NEXUS_INLINE boolean nexus_json_int16_read(const NexusJson *value, int16 minimum, int16 maximum, int16 *out_number);
```

### `nexus_json_int32_read`

Summary: nexus_json_int64_read for int32.

```c
static NEXUS_INLINE boolean nexus_json_int32_read(const NexusJson *value, int32 minimum, int32 maximum, int32 *out_number);
```

### `nexus_json_uint8_read`

Summary: nexus_json_int64_read for uint8.

```c
static NEXUS_INLINE boolean nexus_json_uint8_read(const NexusJson *value, uint8 minimum, uint8 maximum, uint8 *out_number);
```

### `nexus_json_uint16_read`

Summary: nexus_json_int64_read for uint16.

```c
static NEXUS_INLINE boolean nexus_json_uint16_read(const NexusJson *value, uint16 minimum, uint16 maximum, uint16 *out_number);
```

### `nexus_json_uint32_read`

Summary: nexus_json_int64_read for uint32.

```c
static NEXUS_INLINE boolean nexus_json_uint32_read(const NexusJson *value, uint32 minimum, uint32 maximum, uint32 *out_number);
```

### `nexus_json_uint64_read`

```c
static NEXUS_INLINE boolean nexus_json_uint64_read(const NexusJson *value, uint64 minimum, uint64 maximum, uint64 *out_number);
```

nexus_json_int64_read for uint64.

nexus_json_parse refuses integers above the int64 range, so none above it is read.

**Errors:** as nexus_json_int64_read.

### `nexus_json_member_int8_get`

```c
static NEXUS_INLINE int8 nexus_json_member_int8_get(const NexusJson *object, const char *key, int8 fallback);
```

the integer of a number member as a narrower or unsigned type.

**Returns:**

fallback when nexus_json_member_int64_get would, and when the integer does not fit the type. A
uint64 above the int64 range cannot be read, because nexus_json_parse refuses it.

### `nexus_json_member_int16_get`

```c
static NEXUS_INLINE int16 nexus_json_member_int16_get(const NexusJson *object, const char *key, int16 fallback);
```

### `nexus_json_member_int32_get`

```c
static NEXUS_INLINE int32 nexus_json_member_int32_get(const NexusJson *object, const char *key, int32 fallback);
```

### `nexus_json_member_uint8_get`

```c
static NEXUS_INLINE uint8 nexus_json_member_uint8_get(const NexusJson *object, const char *key, uint8 fallback);
```

### `nexus_json_member_uint16_get`

```c
static NEXUS_INLINE uint16 nexus_json_member_uint16_get(const NexusJson *object, const char *key, uint16 fallback);
```

### `nexus_json_member_uint32_get`

```c
static NEXUS_INLINE uint32 nexus_json_member_uint32_get(const NexusJson *object, const char *key, uint32 fallback);
```

### `nexus_json_member_uint64_get`

```c
static NEXUS_INLINE uint64 nexus_json_member_uint64_get(const NexusJson *object, const char *key, uint64 fallback);
```

### `nexus_json_member_real64_get`

Summary: the double of a number member, however it is written, or fallback when it is absent or not a number.

```c
static NEXUS_INLINE real64 nexus_json_member_real64_get(const NexusJson *object, const char *key, real64 fallback);
```

### `nexus_json_member_real32_get`

```c
static NEXUS_INLINE real32 nexus_json_member_real32_get(const NexusJson *object, const char *key, real32 fallback);
```

like nexus_json_member_real64_get, rounded to a float.

**Returns:** fallback also for a finite number beyond the range of a float.

### `nexus_json_member_boolean_get`

Summary: the value of a true or false member, or fallback when it is absent or neither.

```c
static NEXUS_INLINE boolean nexus_json_member_boolean_get(const NexusJson *object, const char *key, boolean fallback);
```

### `nexus_json_quote_append`

Summary: appends text to a string builder as a JSON string literal (quoted, with the escapes JSON needs); UTF-8 passes through.

```c
extern NEXUS_NODISCARD NexusError *nexus_json_quote_append(NexusStringBuilder *builder, const char *text);
```

### `NexusJsonWriter`

```c
typedef struct NexusJsonWriter {
  NexusStringBuilder *_builder;
  NexusError         *_error;
  uint32              _depth;
  uint64              _object_levels;
  uint64              _filled_levels;
  boolean             _keyed;
} NexusJsonWriter;
```

writes one JSON value into a caller's string builder, keeping the first failure so only finish is checked.

A scalar call writes one value; object_begin and array_begin open a container that the matching end closes. Inside an
object every value follows a key. The text is compact, is appended after what the builder holds, and is complete only
once finish succeeds.
The first failure stops the writer: every later call writes nothing and skips its checks of call order, and finish
returns that failure. What the builder then holds is incomplete and must not be used. Failures are a full fixed
builder, nesting over 64 arrays or objects, a string or key that is not UTF-8, and what nexus_json_writer_real64,
nexus_json_writer_uint64 and nexus_json_writer_value refuse. So a written text is one nexus_json_parse reads, save that keys are not checked for
repeats.
The fields belong to the writer. Zero-initialization is not enough: use nexus_json_writer_create.

**Ownership:**

borrows the builder, which must outlive the writer; nothing is allocated, so there is no destroy. Strings
and values are copied into the builder during the call.

**Thread-safety:**

none; one thread at a time. A kept failure lives in the Nexus error pool, so do not reset the pool
between the writer's first call and its finish.

### `nexus_json_writer_create`

```c
extern NexusJsonWriter nexus_json_writer_create(NexusStringBuilder *builder);
```

nexus_json_writer_create makes a writer that appends to builder.

**Returns:** the writer, by value.

**Ownership:** borrows builder, which must outlive the writer.

**Errors:** a NULL builder is a programmer error (asserts).

**Example:**

```c
writer = nexus_json_writer_create(&builder);
nexus_json_writer_object_begin(&writer);
nexus_json_writer_key(&writer, "cents");
nexus_json_writer_int64(&writer, 1250);
nexus_json_writer_object_end(&writer);
error = nexus_json_writer_finish(&writer);
```

### `nexus_json_writer_object_begin`

```c
extern void nexus_json_writer_object_begin(NexusJsonWriter *writer);
```

opens an object.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_object_end`

```c
extern void nexus_json_writer_object_end(NexusJsonWriter *writer);
```

closes the open object.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is an end with no open object or after a key without a value (assert).

### `nexus_json_writer_array_begin`

```c
extern void nexus_json_writer_array_begin(NexusJsonWriter *writer);
```

opens an array.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_array_end`

```c
extern void nexus_json_writer_array_end(NexusJsonWriter *writer);
```

closes the open array.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is an end with no open array or after a key without a value (assert).

### `nexus_json_writer_key`

```c
extern void nexus_json_writer_key(NexusJsonWriter *writer, const char *key);
```

writes the key of the open object's next value.

**Ownership:** borrows writer for the call. The key is copied, escaped.

**Errors:**

a NULL writer, a writer not created or a NULL key is a programmer error (asserts), and so,
while the writer has no failure, is a key outside an object or after a key (assert).

### `nexus_json_writer_string`

```c
extern void nexus_json_writer_string(NexusJsonWriter *writer, const char *text);
```

writes a string, escaped.

**Ownership:** borrows writer for the call. The text is copied.

**Errors:**

a NULL text is a programmer error (asserts); a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_int64`

```c
extern void nexus_json_writer_int64(NexusJsonWriter *writer, int64 value);
```

writes a signed integer, exactly.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_uint64`

```c
extern void nexus_json_writer_uint64(NexusJsonWriter *writer, uint64 value);
```

writes an unsigned integer, exactly.

a value above the int64 range is a failure finish returns, since nexus_json_parse would refuse the text.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_int8`

Summary: the narrower integer types; each behaves as the 64-bit writer of its signedness.

```c
static NEXUS_INLINE void nexus_json_writer_int8(NexusJsonWriter *writer, int8 value);
```

### `nexus_json_writer_int16`

```c
static NEXUS_INLINE void nexus_json_writer_int16(NexusJsonWriter *writer, int16 value);
```

### `nexus_json_writer_int32`

```c
static NEXUS_INLINE void nexus_json_writer_int32(NexusJsonWriter *writer, int32 value);
```

### `nexus_json_writer_uint8`

```c
static NEXUS_INLINE void nexus_json_writer_uint8(NexusJsonWriter *writer, uint8 value);
```

### `nexus_json_writer_uint16`

```c
static NEXUS_INLINE void nexus_json_writer_uint16(NexusJsonWriter *writer, uint16 value);
```

### `nexus_json_writer_uint32`

```c
static NEXUS_INLINE void nexus_json_writer_uint32(NexusJsonWriter *writer, uint32 value);
```

### `nexus_json_writer_boolean`

```c
extern void nexus_json_writer_boolean(NexusJsonWriter *writer, boolean value);
```

writes true or false.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_null`

```c
extern void nexus_json_writer_null(NexusJsonWriter *writer);
```

writes null.

**Ownership:** borrows writer for the call.

**Errors:**

a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_real64`

```c
extern void nexus_json_writer_real64(NexusJsonWriter *writer, real64 value);
```

writes a real as the shortest text that reads back as the same double.

\0.1 is written 0.1. A whole value is written without fraction, and without an exponent when that is
no longer ("2", "100"), and so parses with the integer field set.

**Ownership:** borrows writer for the call.

**Errors:**

an infinity or a NaN, which JSON cannot express, is a failure finish returns;
a NULL writer or one not created is a programmer error (asserts), and so, while the writer
has no failure, is a value without a key inside an object or a second top-level value (assert).

### `nexus_json_writer_real32`

Summary: nexus_json_writer_real64 for a float, which widens exactly, so reading it back gives the same float.

```c
static NEXUS_INLINE void nexus_json_writer_real32(NexusJsonWriter *writer, real32 value);
```

### `nexus_json_writer_value`

```c
extern void nexus_json_writer_value(NexusJsonWriter *writer, const NexusJson *value);
```

writes a whole value tree, such as nexus_json_parse returns.

A number is written from its text, so no digits change; its integer and real fields are not read. Strings
are escaped afresh and members keep their order, so parsing the result gives an equal tree. In a tree
built by hand the range of a number and the repeating of a key are not checked.

**Ownership:** borrows writer for the call. The value is borrowed and copied into the builder.

**Errors:**

a number text that is not a JSON number, and a tree that nests past 64 levels together with the
containers already open, are failures finish returns. A NULL value is a programmer error (asserts), and so
are a NULL writer, one not created and, in the tree, a NULL string, key or number text or an unknown
JSON value kind (assert). While the writer has no failure, so are a value without a key inside an object
and a second top-level value (assert).

### `nexus_json_writer_member_string`

```c
static NEXUS_INLINE void nexus_json_writer_member_string(NexusJsonWriter *writer, const char *key, const char *value);
```

nexus_json_writer_member\_\<kind> writes one object member: nexus_json_writer_key with key, then nexus_json_writer\_\<kind> with the value.

**Params:**

- `key` UTF-8, not NULL
- `value` as the value call takes it; a text or a NexusJson is not NULL

**Errors:** those of the two calls. A failure is kept for nexus_json_writer_finish; a call outside an object asserts.

A member that is an object or an array is nexus_json_writer_key and then its begin call. The usage:

nexus_json_writer_object_begin(&writer);
nexus_json_writer_member_string(&writer, "name", "Rent");
nexus_json_writer_member_int64(&writer, "cents", 1250);
nexus_json_writer_object_end(&writer);

### `nexus_json_writer_member_int8`

```c
static NEXUS_INLINE void nexus_json_writer_member_int8(NexusJsonWriter *writer, const char *key, int8 value);
```

### `nexus_json_writer_member_int16`

```c
static NEXUS_INLINE void nexus_json_writer_member_int16(NexusJsonWriter *writer, const char *key, int16 value);
```

### `nexus_json_writer_member_int32`

```c
static NEXUS_INLINE void nexus_json_writer_member_int32(NexusJsonWriter *writer, const char *key, int32 value);
```

### `nexus_json_writer_member_int64`

```c
static NEXUS_INLINE void nexus_json_writer_member_int64(NexusJsonWriter *writer, const char *key, int64 value);
```

### `nexus_json_writer_member_uint8`

```c
static NEXUS_INLINE void nexus_json_writer_member_uint8(NexusJsonWriter *writer, const char *key, uint8 value);
```

### `nexus_json_writer_member_uint16`

```c
static NEXUS_INLINE void nexus_json_writer_member_uint16(NexusJsonWriter *writer, const char *key, uint16 value);
```

### `nexus_json_writer_member_uint32`

```c
static NEXUS_INLINE void nexus_json_writer_member_uint32(NexusJsonWriter *writer, const char *key, uint32 value);
```

### `nexus_json_writer_member_uint64`

```c
static NEXUS_INLINE void nexus_json_writer_member_uint64(NexusJsonWriter *writer, const char *key, uint64 value);
```

### `nexus_json_writer_member_boolean`

```c
static NEXUS_INLINE void nexus_json_writer_member_boolean(NexusJsonWriter *writer, const char *key, boolean value);
```

### `nexus_json_writer_member_real32`

```c
static NEXUS_INLINE void nexus_json_writer_member_real32(NexusJsonWriter *writer, const char *key, real32 value);
```

### `nexus_json_writer_member_real64`

```c
static NEXUS_INLINE void nexus_json_writer_member_real64(NexusJsonWriter *writer, const char *key, real64 value);
```

### `nexus_json_writer_member_null`

```c
static NEXUS_INLINE void nexus_json_writer_member_null(NexusJsonWriter *writer, const char *key);
```

### `nexus_json_writer_member_value`

```c
static NEXUS_INLINE void nexus_json_writer_member_value(NexusJsonWriter *writer, const char *key, const NexusJson *value);
```

### `nexus_json_writer_member_int8_array`, `nexus_json_writer_member_int16_array`, `nexus_json_writer_member_int32_array`, `nexus_json_writer_member_int64_array` and 8 more

```c
extern void nexus_json_writer_member_int8_array(NexusJsonWriter *writer, const char *key, const int8 *values, uint_large count);
extern void nexus_json_writer_member_int16_array(NexusJsonWriter *writer, const char *key, const int16 *values, uint_large count);
extern void nexus_json_writer_member_int32_array(NexusJsonWriter *writer, const char *key, const int32 *values, uint_large count);
extern void nexus_json_writer_member_int64_array(NexusJsonWriter *writer, const char *key, const int64 *values, uint_large count);
extern void nexus_json_writer_member_uint8_array(NexusJsonWriter *writer, const char *key, const uint8 *values, uint_large count);
extern void nexus_json_writer_member_uint16_array(NexusJsonWriter *writer, const char *key, const uint16 *values, uint_large count);
extern void nexus_json_writer_member_uint32_array(NexusJsonWriter *writer, const char *key, const uint32 *values, uint_large count);
extern void nexus_json_writer_member_uint64_array(NexusJsonWriter *writer, const char *key, const uint64 *values, uint_large count);
extern void nexus_json_writer_member_real32_array(NexusJsonWriter *writer, const char *key, const real32 *values, uint_large count);
extern void nexus_json_writer_member_real64_array(NexusJsonWriter *writer, const char *key, const real64 *values, uint_large count);
extern void nexus_json_writer_member_boolean_array(NexusJsonWriter *writer, const char *key, const boolean *values, uint_large count);
extern void nexus_json_writer_member_string_array(NexusJsonWriter *writer, const char *key, const char *const *values, uint_large count);
```

nexus_json_writer_member_uint32_array writes a key and an array of count numbers in an object.

The same as nexus_json_writer_key, array_begin, one call per value and array_end. There is one for each
value type the writer takes.

**Ownership:** borrows key and values for the call.

**Errors:**

NULL values with a count above 0 is a programmer error (asserts). Refusals are kept for
nexus_json_writer_finish, as for the single values.

**Complexity:** O(count).

### `nexus_json_writer_finish`

```c
extern NEXUS_NODISCARD NexusError *nexus_json_writer_finish(NexusJsonWriter *writer);
```

nexus_json_writer_finish gives the first failure, or success when one complete value was written.

**Ownership:** borrows writer for the call. A returned error lives in the Nexus error pool.

**Errors:**

returns NEXUS_STRINGS_ERROR_CAPACITY_EXCEEDED for a full builder and NEXUS_JSON_ERROR_REFUSED for what
the writer refuses. A NULL writer or one not created is a programmer error (asserts), as is finishing
before one complete value with no failure kept (asserts).

### `nexus_strings_bytes_format`

```c
extern NEXUS_NODISCARD NexusStringFormatResult nexus_strings_bytes_format(char *string, uint_large max_string_length, uint64 byte_count);
```

writes byte_count as a human-readable IEC binary size (B, KiB, MiB, GiB, TiB -- 1024-based).

### `nexus_strings_bytes_format_f_real`

```c
extern NEXUS_NODISCARD NexusStringFormatResult nexus_strings_bytes_format_f_real(char *string, uint_large max_string_length, f_real byte_count);
```

like nexus_strings_bytes_format, but for a fractional byte count (e.g. a computed rate) -- NaN/+Inf/-Inf render as "NaN", "Inf", "-Inf".

### `nexus_strings_quantity_format`

```c
extern NEXUS_NODISCARD NexusStringFormatResult nexus_strings_quantity_format(char *string, uint_large max_string_length, uint64 value);
```

writes value as a decimal SI-scaled unitless quantity (1000-based: "", "K", "M", "G", "T").

### `nexus_strings_quantity_format_f_real`

```c
extern NEXUS_NODISCARD NexusStringFormatResult nexus_strings_quantity_format_f_real(char *string, uint_large max_string_length, f_real value,
                                                                                    uint32 decimal_places);
```

like nexus_strings_quantity_format, but for a fractional value, with decimal_places fractional digits (clamped 0-9). NaN/+Inf/-Inf render as "NaN", "Inf", "-Inf".

### `nexus_strings_percent_format_f_real`

```c
extern NEXUS_NODISCARD NexusStringFormatResult nexus_strings_percent_format_f_real(char *string, uint_large max_string_length, f_real percent_value,
                                                                                   uint32 decimal_places);
```

writes percent_value (already on a 0-100 scale) with decimal_places fractional digits (clamped 0-9) and a trailing '%'. NaN/+Inf/-Inf render as "NaN%", "Inf%", "-Inf%".

## STRUCTURED REPORTS

### `NEXUS_ERROR_REPORT_FACILITY`, `NEXUS_REPORT_ERROR_LIST`, `NexusReportError`

```c
#define NEXUS_ERROR_REPORT_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('R', 'P', 'R', 'T')
#define NEXUS_REPORT_ERROR_LIST(X, library, facility)                                                                                                \
  X(NEXUS_REPORT_ERROR_CAPACITY_EXCEEDED, 0U, 1U, library, facility)                                                                                 \
  X(NEXUS_REPORT_ERROR_INVALID, 0U, 2U, library, facility)                                                                                           \
  X(NEXUS_REPORT_ERROR_STATE, 0U, 3U, library, facility)                                                                                             \
  X(NEXUS_REPORT_ERROR_RENDER, 0U, 4U, library, facility)                                                                                            \
  X(NEXUS_REPORT_ERROR_OUTPUT, 0U, 5U, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusReportError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_REPORT_FACILITY, NEXUS_REPORT_ERROR_LIST)
```

### `NexusReport`, `NexusReportBuilder`, `NexusReportElementID`

```c
typedef struct NexusReport        NexusReport;
typedef struct NexusReportBuilder NexusReportBuilder;
typedef uint_large                NexusReportElementID; /* Zero is the document root. */
```

### `NexusReportValueType`

```c
typedef enum NexusReportValueType {
  NRVT_NULL,
  NRVT_BOOLEAN,
  NRVT_INT64,
  NRVT_UINT64,
  NRVT_REAL64,
  NRVT_STRING,
  NRVT_ANY /* Column constraint only; never a stored value. */
} NexusReportValueType;
```

### `NexusReportTone`

```c
typedef enum NexusReportTone {
  NRT_NORMAL,
  NRT_TITLE,
  NRT_MUTED,
  NRT_POSITIVE,
  NRT_WARNING,
  NRT_NEGATIVE
} NexusReportTone;
```

### `NexusReportAlignment`

```c
typedef enum NexusReportAlignment {
  NRA_AUTO,
  NRA_LEFT,
  NRA_RIGHT,
  NRA_CENTER
} NexusReportAlignment;
```

### `NexusReportUnitBasis`

```c
typedef enum NexusReportUnitBasis {
  NRUB_GENERIC,
  NRUB_BYTES,
  NRUB_SECONDS
} NexusReportUnitBasis;
```

### `NexusReportUnit`

```c
typedef struct NexusReportUnit {
  const char          *symbol;
  const char          *denominator;
  real64               multiplier;
  NexusReportUnitBasis basis;
} NexusReportUnit;
```

semantic unit independently of storage and notation.

**Fields:**

- `symbol` base-unit spelling, e.g. "B", "s", "ops", "m" or ""
- `denominator` optional rate denominator, e.g. "s"
- `multiplier` stored value times multiplier is the base-unit quantity
- `basis` selects existing Nexus byte/time formatting primitives for AUTO

**Ownership:** strings are borrowed for construction, then copied into the report.

### `NexusReportNotation`

```c
typedef enum NexusReportNotation {
  NREN_INHERIT,
  NREN_AUTO,
  NREN_EXACT,
  NREN_DECIMAL,
  NREN_SCIENTIFIC,
  NREN_HEXADECIMAL,
  NREN_SI,
  NREN_IEC,
  NREN_PERCENTAGE
} NexusReportNotation;
```

### `NexusReportFormat`

```c
typedef struct NexusReportFormat {
  NexusReportNotation    notation;
  real64                 scale;
  const char            *prefix;
  NexusReportFormatFunc *custom;
  void                  *user_data;
} NexusReportFormat;
```

notation and scaling independently of value type and unit.

**Fields:**

- `scale` zero selects automatic scaling; positive fixes a base-unit divisor
- `prefix` explicit display prefix accompanying a fixed scale, e.g. "m" or "Mi"
- `custom` optional caller formatter; its user_data must outlive rendering

### `NexusReportStyle`

```c
typedef struct NexusReportStyle {
  NexusReportTone      tone;
  NexusReportAlignment alignment;
  uint32               precision; /* Decimal places; UINT32_MAX means inherit in columns. */
  boolean              emphasis;
} NexusReportStyle;
```

### `NexusReportValue`

```c
struct NexusReportValue {
  NexusReportValueType type;
  union {
    boolean     boolean_value;
    int64       signed_value;
    uint64      unsigned_value;
    real64      real_value;
    const char *text;
  } data;
  NexusReportUnit   unit;
  NexusReportFormat format;
  NexusReportStyle  style;
};
```

one retained typed value with orthogonal semantics and presentation.

**Ownership:**

constructors borrow strings; report insertion copies all strings.
Callback user_data remains caller-owned until the report's last rendering.

### `nexus_report_value_null`, `nexus_report_value_boolean`, `nexus_report_value_int64`, `nexus_report_value_uint64` and 2 more

Summary: typed constructors; storage type cannot be selected incompatibly.

```c
extern NexusReportValue nexus_report_value_null(void);
extern NexusReportValue nexus_report_value_boolean(boolean number);
extern NexusReportValue nexus_report_value_int64(int64 number);
extern NexusReportValue nexus_report_value_uint64(uint64 number);
extern NexusReportValue nexus_report_value_real64(real64 number);
extern NexusReportValue nexus_report_value_text(const char *text);
```

### `nexus_report_value_count`, `nexus_report_value_bytes`, `nexus_report_value_duration`, `nexus_report_value_byte_rate`

Summary: conveniences that annotate ordinary typed values, without new storage kinds.

```c
extern NexusReportValue nexus_report_value_count(uint64 number);
extern NexusReportValue nexus_report_value_bytes(uint64 number);
extern NexusReportValue nexus_report_value_duration(real64 nanoseconds);
extern NexusReportValue nexus_report_value_byte_rate(real64 rate);
```

### `NexusReportWrap`

```c
typedef enum NexusReportWrap {
  NRW_TRUNCATE,
  NRW_WRAP,
  NRW_PRESERVE
} NexusReportWrap;
```

### `NexusReportScalePolicy`

```c
typedef enum NexusReportScalePolicy {
  NRSP_INDIVIDUAL,
  NRSP_COLUMN
} NexusReportScalePolicy;
```

### `NexusReportColumnDescriptor`, `nexus_report_column_make`

```c
typedef struct NexusReportColumnDescriptor {
  const char            *key;
  const char            *heading;
  const char            *group;
  const char            *missing_text;
  NexusReportValueType   expected_type;
  NexusReportUnit        unit;
  NexusReportFormat      format;
  NexusReportStyle       style;
  uint32                 minimum_width;
  uint32                 maximum_width;
  uint32                 priority;
  NexusReportWrap        wrapping;
  NexusReportScalePolicy scaling;
  boolean                visible;
  boolean                optional;
} NexusReportColumnDescriptor;
extern NexusReportColumnDescriptor nexus_report_column_make(const char *key, const char *heading, NexusReportValueType expected_type);
```

identity, typing, formatting and layout for one table column.

NULL unit.symbol and INHERIT notation retain each cell's metadata.
Null values are always allowed and render with missing_text. Optional columns
with lower priority disappear first in a narrow plain-text rendering. Group
labels form a shared header line. NRSP_COLUMN chooses one common scale.

### `NexusReportElementKind`

```c
typedef enum NexusReportElementKind {
  NREK_SECTION,
  NREK_PARAGRAPH,
  NREK_FIELD,
  NREK_FIELD_GROUP,
  NREK_TABLE,
  NREK_ROW,
  NREK_LIST,
  NREK_ITEM,
  NREK_SERIES,
  NREK_NOTICE,
  NREK_LITERAL,
  NREK_SEPARATOR
} NexusReportElementKind;
```

### `NexusReportPoint`

```c
typedef struct NexusReportPoint {
  NexusReportValue coordinate;
  NexusReportValue value;
  NexusReportValue lower;
  NexusReportValue upper;
} NexusReportPoint;
```

one observation, including optional coordinate and lower/upper bounds.

null values represent unavailable coordinates/bounds. A series'
semantic tag may identify a histogram, distribution, interval, comparison or
time series. Blaze supplies computations; reports retain the supplied data.

### `NexusReportElementDescriptor`

```c
typedef struct NexusReportElementDescriptor {
  NexusReportElementKind             kind;
  NexusReportElementID               parent;
  const char                        *key;
  const char                        *text;
  const char                        *semantic;
  NexusReportStyle                   style;
  const NexusReportValue            *values;
  uint_large                         value_count;
  const NexusReportColumnDescriptor *columns;
  uint32                             column_count;
  const NexusReportPoint            *points;
  uint_large                         point_count;
  boolean                            ordered;
  boolean                            summary;
} NexusReportElementDescriptor;
```

orthogonal document element; only fields relevant to kind are used.

**Fields:**

- `parent` zero is root; otherwise an earlier container element
- `key` stable caller-selected machine-readable identity
- `semantic` optional interpretation for specialized/custom renderers
- `values` field/item value or table row's cells
- `columns` a table's descriptors
- `points` a series' observations; no statistical calculations occur
- `ordered` a list uses ordinal markers when TRUE
- `summary` row is a summary, distinguished without changing its value types

**Ownership:** insertion copies strings, arrays and all values into the report.

### `NexusReportElementView`

```c
typedef struct NexusReportElementView {
  NexusReportElementDescriptor content;
  NexusReportElementID         id;
  NexusReportElementID         first_child;
  NexusReportElementID         next_sibling;
} NexusReportElementView;
```

### `NexusReportConfiguration`, `nexus_report_configuration_default`

Summary: configurable retained-model budgets; no fixed column ceiling.

```c
typedef struct NexusReportConfiguration {
  uint_large element_limit;
  uint_large value_limit;
  uint_large text_byte_limit;
  uint32     column_limit;
  uint32     row_limit;
} NexusReportConfiguration;
extern NexusReportConfiguration nexus_report_configuration_default(void);
```

### `nexus_report_builder_create`, `nexus_report_builder_destroy`

```c
extern NexusReportBuilder *nexus_report_builder_create(const NexusReportConfiguration *configuration);
extern void                nexus_report_builder_destroy(NexusReportBuilder *builder);
```

creates an independent retained report builder; no output destination.

**Ownership:** owns the unfinished report until finalize transfers it to the caller.

**Errors:** invalid limits assert; Nexus allocation aborts on exhaustion.

**Thread-safety:** externally serialize mutation. Finalized reports are immutable.

### `nexus_report_builder_reset`

Summary: discards unfinished content and starts an empty report under the same budgets.

```c
extern void nexus_report_builder_reset(NexusReportBuilder *builder);
```

### `nexus_report_element_add`

```c
extern NEXUS_NODISCARD NexusError *nexus_report_element_add(NexusReportBuilder *builder, const NexusReportElementDescriptor *descriptor,
                                                            NexusReportElementID *out_id);
```

adds a copied element, returning a stable report-local handle.

**Params:**

- `out_id` optional out, unchanged on failure

**Errors:**

invalid content/type/hierarchy returns REPORT_ERROR_INVALID, exhausted
budgets return CAPACITY_EXCEEDED, finalized builders return STATE.
NULL builder/descriptor asserts. A failed insertion publishes no element.

### `nexus_report_builder_finalize`, `nexus_report_destroy`, `nexus_report_element_count_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_report_builder_finalize(NexusReportBuilder *builder, NexusReport **out_report);
extern void                        nexus_report_destroy(NexusReport *report);
extern uint_large                  nexus_report_element_count_get(const NexusReport *report);
```

validates scopes and transfers an immutable report for repeated rendering.

**Ownership:** caller destroys report; builder may then reset and construct another.

**Errors:** open scopes/tables or an already finalized builder return STATE.

### `nexus_report_element_get`

Summary: borrows original typed content by stable ID; FALSE when absent.

```c
extern boolean nexus_report_element_get(const NexusReport *report, NexusReportElementID id, NexusReportElementView *out_element);
```

### `nexus_report_section_begin`, `nexus_report_section_end`, `nexus_report_title`, `nexus_report_description` and 6 more

Summary: scoped convenience composition atop the generic element model.

```c
extern NEXUS_NODISCARD NexusError *nexus_report_section_begin(NexusReportBuilder *builder, const char *key, const char *title);
extern NEXUS_NODISCARD NexusError *nexus_report_section_end(NexusReportBuilder *builder);
extern NEXUS_NODISCARD NexusError *nexus_report_title(NexusReportBuilder *builder, uint32 level, const char *text);
extern NEXUS_NODISCARD NexusError *nexus_report_description(NexusReportBuilder *builder, const char *text);
extern NEXUS_NODISCARD NexusError *nexus_report_field(NexusReportBuilder *builder, const char *label, NexusReportValue value);
extern NEXUS_NODISCARD NexusError *nexus_report_literal(NexusReportBuilder *builder, const char *text);
extern NEXUS_NODISCARD NexusError *nexus_report_table_begin_columns(NexusReportBuilder *builder, const NexusReportColumnDescriptor *columns,
                                                                    uint32 count);
extern NEXUS_NODISCARD NexusError *nexus_report_table_begin(NexusReportBuilder *builder, const char *const *headings, uint32 count);
extern NEXUS_NODISCARD NexusError *nexus_report_table_row(NexusReportBuilder *builder, const NexusReportValue *values, uint32 count);
extern NEXUS_NODISCARD NexusError *nexus_report_table_end(NexusReportBuilder *builder);
```

### `NexusReportTransactionAction`, `NexusReportWriter`, `nexus_report_writer_write`

```c
typedef enum NexusReportTransactionAction {
  NRTA_BEGIN,
  NRTA_COMMIT,
  NRTA_ROLLBACK
} NexusReportTransactionAction;
struct NexusReportWriter {
  NexusReportWriteFunc       *write;
  NexusReportTransactionFunc *transaction;
  void                       *user_data;
};
extern NEXUS_NODISCARD NexusError *nexus_report_writer_write(NexusReportWriter *writer, const byte *bytes, uint_large size);
```

a write callback consumes all bytes or returns an error.

without a transaction callback, failures can leave a written prefix.
A transaction callback must implement begin/commit/rollback for atomic output;
commit failure must remain rollback-capable. No output destination is owned.

### `NexusReportTheme`

Summary: renderer-owned role mapping; ANSI is explicit, never inferred from data.

```c
typedef struct NexusReportTheme {
  const char *emphasis; /* Optional renderer-specific emphasis prefix. */
  const char *roles[6]; /* Indexed by NexusReportTone; NORMAL is also the reset. */
} NexusReportTheme;
```

### `NexusReportTextOptions`, `nexus_report_text_options_default`, `nexus_report_theme_ansi`

```c
typedef struct NexusReportTextOptions {
  uint32                       width;
  uint32                       column_width;
  uint32                       depth_limit;
  const NexusReportTheme      *theme; /* NULL is unstyled plain text. */
  NexusReportDisplayWidthFunc *display_width;
  void                        *display_width_data;
} NexusReportTextOptions;
extern NexusReportTextOptions nexus_report_text_options_default(void);
extern NexusReportTheme       nexus_report_theme_ansi(void);
```

### `nexus_report_render`, `nexus_report_render_plain`

```c
extern NEXUS_NODISCARD NexusError *nexus_report_render(const NexusReport *report, NexusReportRenderFunc *renderer, const void *renderer_context,
                                                       NexusReportWriter *writer);
extern NEXUS_NODISCARD NexusError *nexus_report_render_plain(const NexusReport *report, const void *text_options, NexusReportWriter *writer);
```

renders through a selected renderer, with optional transactional output.

NULL renderer selects plain text; its context is TextOptions or NULL.

**Errors:**

invalid/unfinalized reports return STATE. Renderer, output and rollback
failures have distinct REPORT_ERROR_RENDER/OUTPUT chains with original causes.

**Thread-safety:**

finalized reports may render concurrently to independent writers;
callback contexts must also support that use.

### `nexus_report_render_to_string`

```c
extern NEXUS_NODISCARD NexusError *nexus_report_render_to_string(const NexusReport *report, NexusReportRenderFunc *renderer,
                                                                 const void *renderer_context, NexusStringBuilder *destination);
```

atomic string-builder adapter; preserves the existing prefix on failure.

**Ownership:** borrows destination only during rendering; grows it under its policy.

### `nexus_strings_string_builder_append_bytes`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_string_builder_append_bytes(NexusStringBuilder *builder, const byte *bytes, uint_large size);
```

binary-safe string-builder append; source must not alias builder storage.

**Errors:**

NULL/invalid arguments assert; capacity/length overflow returns a string
capacity error, without changing length or existing text.

### `nexus_strings_string_builder_push_bytes`

```c
extern void nexus_strings_string_builder_push_bytes(NexusStringBuilder *builder, const void *bytes, uint_large size);
```

appends size bytes to a growable builder, where an append cannot run out of room.

nexus_strings_string_builder_append_bytes with nothing to check: a failure, which only a
length beyond what the builder can count gives, panics.

**Ownership:** borrows builder and bytes for the call; the builder keeps its own copy.

**Errors:** a NULL or fixed builder asserts, as do NULL bytes with a size above 0.

converts a complete string into the specified signed integer type.

accepts base-10 integers with an optional sign.

**Params:**

- `out_value` assigned only on success.

**Errors:**

NULL arguments assert. Returns INVALID_NUMBER for malformed
input and NUMBER_OUT_OF_RANGE for unrepresentable values.

**Thread-safety:** inherits the NexusError pool's synchronization policy.

### `NEXUS_INTERNAL_STRINGS_SIGNED_CONVERSION`

```c
#define NEXUS_INTERNAL_STRINGS_SIGNED_CONVERSION(function, type, minimum, maximum) ...
```

### `NEXUS_INTERNAL_STRINGS_UNSIGNED_CONVERSION`

```c
#define NEXUS_INTERNAL_STRINGS_UNSIGNED_CONVERSION(function, type, maximum) ...
```

converts a complete string into the specified unsigned integer type.

identical to signed conversion, but rejects negative signs.

### `NEXUS_INTERNAL_STRINGS_REAL_CONVERSION`

```c
#define NEXUS_INTERNAL_STRINGS_REAL_CONVERSION(function, type, convert, maximum) ...
```

converts a complete string into a finite floating-point value.

accepts the numeric syntax of the underlying libc conversion.
Rejects NaN, infinity and libc-reported overflow or underflow.
Parsing follows the active numeric locale.

### `NEXUS_STRINGS_DECIMAL_SCALE_MAX`

The most decimals a decimal amount can have: 10 to this power is an int64.

```c
#define NEXUS_STRINGS_DECIMAL_SCALE_MAX 18U
```

### `NEXUS_STRINGS_DECIMAL_TEXT_CAPACITY`

Bytes that hold any nexus_strings_decimal_format text, with its NUL.

```c
#define NEXUS_STRINGS_DECIMAL_TEXT_CAPACITY 22U
```

### `nexus_strings_decimal_unit`

```c
extern uint64 nexus_strings_decimal_unit(uint32 scale);
```

nexus_strings_decimal_unit gives 10^scale, the units in one whole.

**Errors:**

a scale above NEXUS_STRINGS_DECIMAL_SCALE_MAX is a programmer error
(asserts).

### `nexus_strings_decimal_parse`

```c
extern NEXUS_NODISCARD NexusError *nexus_strings_decimal_parse(const char *string, uint32 scale, int64 *out_units);
```

reads a decimal amount as a whole number of units of 10^-scale, without floating point.

The text is an optional '-', one or more digits and, when scale is above 0,
optionally a '.' with one to scale digits. Missing decimals are zeros: at
scale 2 "12.5" is 1250 units. There is no '+', space, digit grouping or
decimal comma, and no locale.

**Params:**

- `string` borrowed, NUL-terminated
- `scale` decimals of one unit, 0 to NEXUS_STRINGS_DECIMAL_SCALE_MAX (2 for cents)
- `out_units` out; written only on success

**Errors:**

A NULL string or out_units, or a scale above the maximum, is a programmer
error (asserts). Returns GLOBAL_NEXUS_STRINGS_ERROR_INVALID_NUMBER for
another shape, more than scale decimals included, and otherwise
GLOBAL_NEXUS_STRINGS_ERROR_NUMBER_OUT_OF_RANGE when int64 cannot hold the units.
Success is not NULL: test the result with nexus_program_errors_is_error or
compare its code with GLOBAL_NEXUS_ERROR_SUCCESS.

**Thread-safety:** inherits the NexusError pool's synchronization policy.

**See:** nexus_strings_decimal_format

### `nexus_strings_decimal_format`

```c
extern NEXUS_NODISCARD uint_large nexus_strings_decimal_format(char *string, uint_large max_string_length, int64 units, uint32 scale);
```

writes units of 10^-scale as a decimal amount with exactly scale decimals.

1234 at scale 2 is "12.34", -5 is "-0.05", and at scale 0 there is no '.'.
The text reads back through nexus_strings_decimal_parse at the same scale.

**Params:**

- `string` out, caller-owned; max_string_length bytes, NUL-terminated
- `max_string_length` above 0; NEXUS_STRINGS_DECIMAL_TEXT_CAPACITY always suffices
- `scale` 0 to NEXUS_STRINGS_DECIMAL_SCALE_MAX

**Returns:**

the length of the whole text without its NUL, snprintf-style; it was
cut off when that is not below max_string_length.

**Errors:**

a NULL string, a zero max_string_length or a scale above the maximum is
a programmer error (asserts).

converts a bounded string into the specified numeric type.

does not require null termination. Embedded null characters
are rejected. Uses stack storage where possible.

**Params:**

- `string` beginning of the readable string range
- `string_size` number of characters, excluding any null terminator
- `out_value` assigned only on success

**Errors:**

NULL arguments assert. Returns INVALID_NUMBER for empty strings
or embedded null characters, CAPACITY_EXCEEDED if the required buffer
size overflows, or an error from the underlying conversion.
Allocation failure follows nexus_memory_allocate's contract.

**Thread-safety:** inherits the Nexus memory and error systems' policies.

### `NEXUS_INTERNAL_STRINGS_SIZED_CONVERSION`

```c
#define NEXUS_INTERNAL_STRINGS_SIZED_CONVERSION(type) ...
```

## TIME

### `NEXUS_NANOSECONDS_PER_MICROSECOND`, `NEXUS_NANOSECONDS_PER_MILLISECOND`, `NEXUS_NANOSECONDS_PER_SECOND`

Unsigned 64-bit, spelled with a cast as NEXUS_MEMORY_BYTE_SIZE is.

```c
#define NEXUS_NANOSECONDS_PER_MICROSECOND ((uint64)1000U)
#define NEXUS_NANOSECONDS_PER_MILLISECOND ((uint64)1000000U)
#define NEXUS_NANOSECONDS_PER_SECOND      ((uint64)1000000000U)
```

### `NexusTimePrecision`

```c
typedef enum NexusTimePrecision {
  NTP_NANO_SECOND,
  NTP_MICRO_SECOND,
  NTP_MILLI_SECOND,
  NTP_SECOND,

  /*
  NTP_UNKNOWN: the source can't vouch for any precision at all -- e.g. a filesystem timestamp,
  where nothing in a stat() call reports the filesystem's own timestamp granularity (ext4 tracks
  nanoseconds, FAT32 only ~2-second steps, and stat() never says which). Claiming NTP_NANO_SECOND
  just because the struct field has nanosecond width would assert a precision that isn't real.
  */
  NTP_UNKNOWN,

  NTP_COUNT
} NexusTimePrecision;
```

precision an operation can actually vouch for in a NexusTime/NexusDuration's sub-second field.

### `NexusClockOrigin`

```c
typedef enum NexusClockOrigin {
  NCO_REAL,
  NCO_MONOTONIC,

  NCO_COUNT
} NexusClockOrigin;
```

which OS clock produced a NexusTime value -- NCO_REAL (UTC epoch) vs. NCO_MONOTONIC (arbitrary, boot-relative).

this is the field's whole job: telling UTC-epoch values apart from monotonic
counters, since combining the two in arithmetic is meaningless (a monotonic value has no
epoch to compare against a UTC one). It's about what the number \*means\*, not about how or
when it was obtained -- a stat()-sourced timestamp is NCO_REAL, exactly like
nexus_time_get_real()'s result, because its content is genuinely a UTC epoch value; that's
what lets nexus_time_duration_between(file_mtime, nexus_time_get_real()) mean something.

### `NexusTime`

```c
typedef struct NexusTime {
  timestamp          time;
  NexusTimePrecision precision;
  NexusClockOrigin   clock_origin;
} NexusTime;
```

an absolute, timezone-agnostic point in time (Machine Time) -- nanoseconds since either the UTC epoch or an arbitrary monotonic reference, per clock_origin.

must strictly hold a pure UTC epoch or a pure monotonic count -- never shifted to
represent a local timezone offset. Timezone/DST is exclusively NexusDateTime's concern, the
presentation layer.

**Fields:**

- `time` the raw timestamp; UTC epoch or monotonic count per clock_origin
- `precision` the reported precision of the source (see NexusTimePrecision) -- how far the
  sub-second field can actually be trusted
- `clock_origin` which clock produced this value -- operations combining two NexusTime values
  expect matching origins (NEXUS_PROGRAM_ASSERT in NEXUS_DEVELOPER_MODE)

### `nexus_time_get_real`

```c
extern NexusTime nexus_time_get_real(void);
```

the current wall-clock time as a pure UTC epoch.

### `nexus_time_get_monotonic`

```c
extern NexusTime nexus_time_get_monotonic(void);
```

an absolute monotonic count since an arbitrary hardware boot-time reference.

only meaningful for measuring durations between two of its own results -- never
for calendar dates, and never combined with a NexusTime carrying NCO_REAL.

### `nexus_time_from_timespec`

```c
extern NexusTime nexus_time_from_timespec(struct timespec timespec_value, NexusClockOrigin clock_origin, NexusTimePrecision precision);
```

builds a NexusTime from a POSIX struct timespec (e.g. one read out of struct stat) and an explicit precision.

unlike nexus_time_get_real/get_monotonic, this never queries a clock itself -- it
just packs an already-obtained timespec's seconds+nanoseconds into a NexusTime, so the
caller decides both clock_origin (NCO_REAL for anything UTC-epoch-based, which a filesystem
timestamp is) and precision (NTP_UNKNOWN for a stat() timestamp -- see NexusTimePrecision).

**Params:**

- `timespec_value` seconds+nanoseconds, already read from the source (e.g. st_mtim)
- `clock_origin` see NexusClockOrigin
- `precision` see NexusTimePrecision -- the caller's honest claim, not derived here

### `NexusDateTime`

```c
typedef struct NexusDateTime {
  int32              year;
  uint8              month;
  uint8              day;
  uint8              hour;
  uint8              minute;
  uint8              second;
  uint32             nanosecond;
  NexusTimePrecision precision;
  int8               is_dst;
} NexusDateTime;
```

a broken-down calendar date and time (Human Time) -- the presentation layer; the only structure that ever reflects a local timezone or DST.

**Fields:**

- `year` full year, e.g. 2026; negative supports dates before 1 AD
- `month, day` month \[1, 12\], day of month \[1, 31\]
- `hour, minute, second` \[0, 23\], \[0, 59\], \[0, 60\] (60 accommodates a leap second)
- `nanosecond` sub-second \[0, 999999999\]
- `precision` the originating NexusTime's precision, carried through
- `is_dst` \-1 unknown, 0 no, 1 yes

### `NexusDuration`

```c
typedef struct NexusDuration {
  int64              nanoseconds;
  NexusTimePrecision precision;
} NexusDuration;
```

a signed time interval, independent of any absolute point in time.

**Fields:**

- `nanoseconds` signed duration in nanoseconds
- `precision` the minimal granularity used to calculate this duration

### `nexus_time_duration_from_nanoseconds`, `nexus_time_duration_from_microseconds`, `nexus_time_duration_from_milliseconds`, `nexus_time_duration_from_seconds`

```c
extern NexusDuration nexus_time_duration_from_nanoseconds(int64 nanoseconds);
extern NexusDuration nexus_time_duration_from_microseconds(int64 microseconds);
extern NexusDuration nexus_time_duration_from_milliseconds(int64 milliseconds);
extern NexusDuration nexus_time_duration_from_seconds(int64 seconds);
```

constructs a NexusDuration from a plain integer count -- one of these four per unit (nanoseconds/microseconds/milliseconds/seconds), precision set to match the unit given.

### `nexus_time_duration_between`

```c
extern NexusDuration nexus_time_duration_between(NexusTime start, NexusTime end);
```

the signed interval from start to end (negative if end precedes start).

**Errors:** NEXUS_PROGRAM_ASSERT (NEXUS_DEVELOPER_MODE only): start.clock_origin must equal end.clock_origin.

### `nexus_time_elapsed_get`

```c
static NEXUS_INLINE NexusDuration nexus_time_elapsed_get(NexusTime since);
```

nexus_time_elapsed_get gives the time passed since a moment nexus_time_get_monotonic gave.

**Errors:** a moment of another clock asserts (NEXUS_DEVELOPER_MODE only).

### `nexus_time_timeout_ms_get`

```c
extern int32 nexus_time_timeout_ms_get(NexusTime deadline);
```

the milliseconds left until a monotonic deadline, for a call that waits.

rounded up, so that a wait of that length does not end before the deadline and spin.

**Returns:** 0 when the deadline has passed; at most INT32_MAX.

**Errors:** as nexus_time_duration_between: the deadline is of the monotonic clock.

### `nexus_time_timeout_ms_shorter`

Summary: the shorter of two wait limits in milliseconds, of which -1 is none.

```c
static NEXUS_INLINE int32 nexus_time_timeout_ms_shorter(int32 first_ms, int32 second_ms);
```

### `nexus_time_add_duration`

```c
extern NexusTime nexus_time_add_duration(NexusTime time, NexusDuration duration);
```

time offset by duration, saturating to TIMESTAMP_MAX_VAL / 0 instead of wrapping on overflow/underflow.

### `nexus_time_sub_duration`

```c
extern NexusTime nexus_time_sub_duration(NexusTime time, NexusDuration duration);
```

time offset by the negation of duration -- see nexus_time_add_duration.

### `nexus_time_duration_add`, `nexus_time_duration_sub`, `nexus_time_duration_mul`

```c
extern NexusDuration nexus_time_duration_add(NexusDuration duration1, NexusDuration duration2);
extern NexusDuration nexus_time_duration_sub(NexusDuration duration1, NexusDuration duration2);
extern NexusDuration nexus_time_duration_mul(NexusDuration duration, int64 scalar);
```

### `nexus_time_duration_mul_f`

```c
extern NexusDuration nexus_time_duration_mul_f(NexusDuration duration, f_real scalar);
```

like nexus_time_duration_mul, but by a floating-point scalar.

truncates precision for durations exceeding roughly 104 days (f_real's mantissa
can't represent a nanosecond count that large exactly).

### `nexus_time_duration_div`

```c
extern NexusDuration nexus_time_duration_div(NexusDuration duration, int64 scalar);
```

like nexus_time_duration_mul, but division; scalar must not be 0 (NEXUS_PROGRAM_ASSERT, NEXUS_DEVELOPER_MODE only).

### `nexus_time_to_local_datetime`

```c
extern NexusDateTime nexus_time_to_local_datetime(NexusTime utc_time);
```

converts a UTC NexusTime into this process's local broken-down calendar time.

**Errors:**

NEXUS_PROGRAM_ASSERT (NEXUS_DEVELOPER_MODE only): utc_time.clock_origin must be NCO_REAL.
A conversion failure (out-of-range seconds, or the underlying localtime_r call failing) yields
a zeroed NexusDateTime rather than a NexusError.

### `nexus_time_from_local_datetime`

```c
extern NexusTime nexus_time_from_local_datetime(NexusDateTime date_time);
```

the inverse of nexus_time_to_local_datetime -- a local broken-down time back to a UTC NexusTime.

**Errors:** a conversion failure (the underlying mktime call failing) yields a zeroed NexusTime.

### `nexus_time_to_utc_datetime`

```c
extern NexusDateTime nexus_time_to_utc_datetime(NexusTime utc_time);
```

converts a UTC NexusTime into its broken-down calendar time in UTC (the proleptic Gregorian calendar), the same on every machine and in every time zone.

pure arithmetic, so it needs no operating-system time zone data and is the conversion to use when a result must agree on every machine (a daily or
weekly boundary, a stored date). The nanosecond and precision fields are carried over, and is_dst is 0: UTC has no daylight saving.

**Errors:** NEXUS_PROGRAM_ASSERT (NEXUS_DEVELOPER_MODE only): utc_time.clock_origin must be NCO_REAL.

### `nexus_time_from_utc_datetime`

```c
extern NexusTime nexus_time_from_utc_datetime(NexusDateTime date_time);
```

the inverse of nexus_time_to_utc_datetime: a broken-down UTC calendar time back to a UTC NexusTime.

**Errors:**

a time before 1970, after the last second a 64-bit count of nanoseconds holds (2554-07-21 23:34:33), or a field out of range (month 1 to 12, a day the month has, hour below 24, minute and second below 60,
nanosecond below one second) yields a zeroed NexusTime.

### `nexus_time_datetime_parse`

```c
extern boolean nexus_time_datetime_parse(const char *string, NexusDateTime *out_date_time);
```

parses "YYYY-MM-DD HH:MM:SS\[.nanosecond\]" into out_date_time.

**Returns:** FALSE on a NULL argument or fewer than 6 parsed fields (date+time; the fractional part is optional).

### `nexus_time_date_parse`

```c
extern boolean nexus_time_date_parse(const char *string, NexusDateTime *out_date_time);
```

parses a calendar date written exactly as "YYYY-MM-DD" that exists in the proleptic Gregorian calendar.

**Params:**

- `string` NUL-terminated, not NULL
- `out_date_time` out, not NULL; on TRUE the date at 00:00:00, precision NTP_SECOND, is_dst -1. Unchanged on FALSE.

**Returns:** FALSE for another shape, anything before or after the date, or a day its month does not have (2026-02-29).

**Errors:** a NULL argument is a programmer error (asserts).

The years are 0000 to 9999. nexus_time_from_utc_datetime counts time from 1970 only, so a caller that goes on to a NexusTime checks the year.

### `NexusWeekday`

Summary: the days of the week, in ISO 8601 order.

```c
typedef enum NexusWeekday {
  NWD_MONDAY,
  NWD_TUESDAY,
  NWD_WEDNESDAY,
  NWD_THURSDAY,
  NWD_FRIDAY,
  NWD_SATURDAY,
  NWD_SUNDAY,

  NWD_COUNT
} NexusWeekday;
```

### `NEXUS_TIME_DATE_TEXT_CAPACITY`

Bytes that hold any nexus_time_date_format text, with its NUL.

```c
#define NEXUS_TIME_DATE_TEXT_CAPACITY 11U
```

### `nexus_time_month_days`

```c
extern uint32 nexus_time_month_days(int32 year, uint32 month);
```

the number of days of a month, 28 to 31; also the day number of its last day.

**Errors:** a month outside 1 to 12 is a programmer error (asserts, in every build).

### `nexus_time_date_to_days`

```c
extern int64 nexus_time_date_to_days(NexusDateTime date);
```

the days from 1970-01-01 to date, negative before it.

dates compare, subtract and step by weeks as these numbers.

**Errors:**

a date that is not of the years 0000 to 9999 is a programmer error
(asserts).

**See:** nexus_time_date_from_days

### `nexus_time_date_from_days`

```c
extern NEXUS_NODISCARD boolean nexus_time_date_from_days(int64 days, NexusDateTime *out_date);
```

the date that many days from 1970-01-01.

**Params:**

- `out_date` out; written only on success

**Returns:** FALSE when the date is outside the years 0000 to 9999.

**Errors:** a NULL out_date is a programmer error (asserts).

### `nexus_time_date_add_months`

```c
extern NEXUS_NODISCARD boolean nexus_time_date_add_months(NexusDateTime date, int64 months, NexusDateTime *out_date);
```

the same day of the month months later than date, earlier when months is negative.

A month without that day gives its last day: 2026-01-31 and 1 month is
2026-02-28. The clamped day is what a further step starts from, so 1 month
twice gives 2026-03-28 where 2 months give 2026-03-31: a repeating date is
counted from its first one. For the last day of a month, set the day of the
result to nexus_time_month_days.

**Params:**

- `out_date` out; written only on success

**Returns:** FALSE when the result is outside the years 0000 to 9999.

**Errors:** a NULL out_date is a programmer error (asserts).

### `nexus_time_date_weekday`

```c
extern NexusWeekday nexus_time_date_weekday(NexusDateTime date);
```

the day of the week date falls on.

**Errors:**

a date that is not of the years 0000 to 9999 is a programmer error
(asserts).

### `nexus_time_weekday_name`

```c
static NEXUS_INLINE const char *nexus_time_weekday_name(NexusWeekday weekday);
```

the English name of a weekday, such as "Monday" for NWD_MONDAY.

**Returns:** a static string.

**Errors:** a weekday that is none of NexusWeekday is a programmer error (asserts, in every build).

### `nexus_time_date_format`

```c
extern NEXUS_NODISCARD uint_large nexus_time_date_format(char *string, uint_large max_string_length, NexusDateTime date);
```

writes date as "YYYY-MM-DD", the text nexus_time_date_parse reads.

**Params:**

- `string` out, caller-owned; max_string_length bytes, NUL-terminated
- `max_string_length` above 0; NEXUS_TIME_DATE_TEXT_CAPACITY always suffices

**Returns:**

the length of the whole text without its NUL, 10, snprintf-style; it
was cut off when that is not below max_string_length.

**Errors:** a NULL string or a zero max_string_length is a programmer error (asserts).

### `NexusDateShape`

```c
typedef enum NexusDateShape {
  NDS_DAY_SHORT_MONTH_YEAR, /* 6 Sep 2026 */
  NDS_DAY_MONTH_NAME_YEAR,  /* 6 September 2026 */
  NDS_DAY_FIRST_DASHES,     /* 06-09-2026 */
  NDS_DAY_FIRST_SLASHES,    /* 06/09/2026 */
  NDS_DAY_FIRST_DOTS,       /* 06.09.2026 */
  NDS_MONTH_FIRST_SLASHES,  /* 09/06/2026 */
  NDS_ISO,                  /* 2026-09-06 */

  NDS_COUNT
} NexusDateShape;
```

the ways of writing a date out. Each is shown as it writes 6 September 2026.

A shape's pattern has dd or d, mm, mmm or mmmm and yyyy where its parts stand: dd and mm are two
digits, d has no leading zero, mmmm is the month's English name and mmm its first three letters.

### `NEXUS_TIME_DATE_SHAPE_TEXT_CAPACITY`

Bytes that hold any nexus_time_date_shape_format text, with its NUL: "30 September 2026" is the longest.

```c
#define NEXUS_TIME_DATE_SHAPE_TEXT_CAPACITY 18U
```

### `nexus_time_date_shape_pattern`

```c
static NEXUS_MAYBE_UNUSED const char *nexus_time_date_shape_pattern(NexusDateShape shape);
```

the pattern of a shape, such as "dd-mm-yyyy" for NDS_DAY_FIRST_DASHES.

**Returns:** a static string.

**Errors:** a shape that is none of NexusDateShape is a programmer error (asserts, in every build).

### `nexus_time_date_shape_format`

```c
extern NEXUS_NODISCARD uint_large nexus_time_date_shape_format(char *string, uint_large max_string_length, NexusDateTime date, NexusDateShape shape);
```

writes date in a shape.

**Params:**

- `string` out, caller-owned; max_string_length bytes, NUL-terminated
- `max_string_length` above 0; NEXUS_TIME_DATE_SHAPE_TEXT_CAPACITY always suffices
- `date` a day as under CALENDAR DATES

**Returns:**

the length of the whole text without its NUL, snprintf-style; it was cut off when that is
not below max_string_length.

**Errors:**

a NULL string, a zero max_string_length, a date that does not exist or a shape that is none
of NexusDateShape is a programmer error (asserts).

### `nexus_time_from_local_datetime_string`

```c
extern boolean nexus_time_from_local_datetime_string(const char *string, NexusTime *out_time);
```

nexus_time_datetime_parse followed by nexus_time_from_local_datetime, in one call.

### `nexus_time_duration_format`

```c
extern NEXUS_NODISCARD uint_large nexus_time_duration_format(char *string, uint_large max_string_length, NexusDuration duration);
```

formats duration as a human-readable magnitude with an auto-selected unit ("1.500 ms", "12.000 s", ...).

returns uint_large (the length that would have been written, snprintf-style),
matching nexus_program_errors_error_print's return convention.

### `nexus_time_duration_format_f64`

```c
extern NEXUS_NODISCARD uint_large nexus_time_duration_format_f64(char *string, uint_large max_string_length, real64 nanoseconds);
```

formats real64 nanoseconds with an automatically selected duration unit.

accepts fractional nanoseconds, as produced by statistical means
and quantiles, without converting them to an integer duration first. Uses
the same three decimal places and ns/us/ms/s units as
nexus_time_duration_format.

**Params:**

- `string` borrowed output buffer of max_string_length bytes

**Returns:** the length that would have been written, snprintf-style.

**Ownership:** the output buffer remains caller-owned; nothing is retained.

**Errors:** NULL string or zero max_string_length asserts.

**Thread-safety:** independent output buffers may be formatted concurrently.

### `nexus_time_datetime_format`

```c
extern NEXUS_NODISCARD uint_large nexus_time_datetime_format(char *string, uint_large max_string_length, NexusDateTime date_time);
```

formats date_time as "YYYY-MM-DD HH:MM:SS.nanosecond". See nexus_time_duration_format's Description re: return type.

### `NEXUS_TIME_ISO8601_SIZE`

Summary: the bytes nexus_time_iso8601_format writes for the years 1970 to 9999, the NUL included.

```c
#define NEXUS_TIME_ISO8601_SIZE 25U
```

### `nexus_time_iso8601_format`

```c
extern NEXUS_NODISCARD uint_large nexus_time_iso8601_format(char *string, uint_large max_string_length, NexusTime utc_time);
```

nexus_time_iso8601_format writes a UTC time as "YYYY-MM-DDTHH:MM:SS.mmmZ".

finer digits than milliseconds are cut off, not rounded.

**Params:**

- `string` out; a text longer than max_string_length is cut short

**Returns:** the length of the whole text, snprintf-style; NEXUS_TIME_ISO8601_SIZE bytes are never cut short before the year 10000.

**Ownership:** writes into the caller's string.

**Errors:**

a NULL string or a zero max_string_length asserts, as does a utc_time of another clock
(NEXUS_DEVELOPER_MODE only).

### `nexus_time_iso8601_parse`

```c
extern boolean nexus_time_iso8601_parse(const char *string, NexusTime *out_utc_time);
```

nexus_time_iso8601_parse reads "YYYY-MM-DDTHH:MM:SS\[.fraction\]Z" as a UTC time.

the fraction is one to nine digits. Nothing may precede or follow the text, and
no other zone than Z is taken.

**Params:**

- `out_utc_time` out; unchanged on FALSE

**Ownership:** borrows string for the call.

**Returns:**

FALSE for another shape, a date or time that does not exist, or one that NexusTime cannot hold
(before 1970 or after 2554-07-21 23:34:33).

**Errors:** a NULL argument asserts.

## FILESYSTEM

### `lstat`, `mkdir`, `S_ISLNK`, `S_ISSOCK` and 2 more

The Windows C runtime has no lstat, a one-argument mkdir, and no S_ISLNK/S_ISSOCK. Nexus supplies an lstat that reports symbolic links and
junctions as links (mode bits 0120000, the POSIX value of S_IFLNK) so that a walk or a recursive delete never follows them, and a rename that
replaces an existing destination like POSIX rename does (both are defined in n_filesystem.c).

```c
#define lstat(path, info) _nexus_filesystem_lstat(path, info)
#define mkdir(path, mode) _mkdir(path)
#define S_ISLNK(mode) (((mode) & 0170000) == 0120000)
#define S_ISSOCK(mode) 0
#define S_ISFIFO(mode) 0
#define S_ISBLK(mode) 0
```

### `NEXUS_FILESYSTEM_MAX_PATH_LENGTH`

```c
#define NEXUS_FILESYSTEM_MAX_PATH_LENGTH 4096
```

### `NexusPath`

```c
typedef struct NexusPath {
  char   buffer[NEXUS_FILESYSTEM_MAX_PATH_LENGTH + 1];
  uint64 path_length;
} NexusPath;
```

### `nexus_filesystem_path_create`

```c
static NEXUS_INLINE NexusPath nexus_filesystem_path_create(const char *path);
```

### `nexus_filesystem_path_join`

```c
static NEXUS_INLINE void nexus_filesystem_path_join(NexusPath *base, const char *addition);
```

### `nexus_filesystem_path_create_joined`

```c
static NEXUS_INLINE NexusPath nexus_filesystem_path_create_joined(const NexusPath *base, const char *addition);
```

base with addition joined to it, as a new path; base stays as it was.

**Errors:** as nexus_filesystem_path_join: a result too long for a NexusPath asserts.

### `nexus_filesystem_path_parent`

```c
static NEXUS_INLINE NexusPath nexus_filesystem_path_parent(const NexusPath *path);
```

### `nexus_filesystem_path_root`

```c
static NEXUS_INLINE NexusPath nexus_filesystem_path_root(const NexusPath *path);
```

### `nexus_filesystem_path_exists`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_exists(const NexusPath *path, boolean *path_exists, boolean follow_symlinks);
```

### `NexusPathType`

```c
typedef enum NexusPathType {
  NPT_UNKNOWN,
  NPT_FILE,
  NPT_DIRECTORY,
  NPT_SYMLINK,
  NPT_CHARACTER_DEVICE,
  NPT_BLOCK_DEVICE,
  NPT_FIFO,
  NPT_SOCKET,

  NPT_COUNT
} NexusPathType;
```

which kind of filesystem entry a path names.

exhaustive over struct stat's S_ISxxx type bits -- NEXUS_PATH_TYPE_UNKNOWN exists
only as a defensive fallback (POSIX's format bits are already exhaustive, so this should be
unreachable in practice), not a real category a caller should expect to see.
Every function below that produces one uses lstat, never stat -- lstat is a strict superset
for a single path (identical to stat's result for anything that isn't itself a symlink, and
the only way to ever observe NPT_SYMLINK at all), so there's no follow_symlinks parameter to
get wrong here the way there would be with stat.

### `NexusPathInfo`

```c
typedef struct NexusPathInfo {
  NexusPathType type;
  uint64        size;
  uint32        owner_user_id;
  uint32        owner_group_id;
  uint64        hard_link_count;
  NexusTime     access_time;
  NexusTime     modification_time;
  NexusTime     change_time;
} NexusPathInfo;
```

struct stat's standard information about a path, in Nexus's own portable types -- never the raw platform dev_t/ino_t/mode_t/off_t/etc, which vary in width across platforms.

**Fields:**

- `type` numeric type. See NexusPathType.
- `size` size in bytes -- meaningful for NPT_FILE; filesystem-defined for other types
- `owner_user_id, owner_group_id` numeric uid/gid that own the path
- `hard_link_count` number of hard links to this inode
- `access_time` last read
- `modification_time` last content write
- `change_time` last inode-metadata change (permissions, ownership, link
  count, or content) -- NOT creation time; POSIX stat has
  no creation-time field at all (only statx()'s
  STATX_BTIME does, on filesystems that track it)

### `NexusFilesystemEntry`

```c
typedef struct NexusFilesystemEntry {
  const char   *path;
  NexusPathType type;
} NexusFilesystemEntry;
```

NexusFilesystemEntry is one entry of a collected directory.

**Fields:**

- `path` relative to the collected directory, with "/" between its parts; first, for nexus_strings_string_pointer_compare
- `type` what it is; a symbolic link is named as one

### `nexus_filesystem_path_type_from_mode_bits`

```c
static NEXUS_INLINE NexusPathType nexus_filesystem_path_type_from_mode_bits(uint32 mode_bits);
```

internal -- classifies a raw st_mode bit pattern into a NexusPathType. Shared by every function below instead of repeating the S_ISxxx chain per call site.

**Params:**

- `mode_bits` path_stat.st_mode, widened to Nexus's own portable type -- cast back to mode_t internally, POSIX-only.

### `nexus_filesystem_path_type_get`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_type_get(const NexusPath *path, NexusPathType *type);
```

this path's NexusPathType (file/directory/symlink/device/fifo/socket) -- one lstat call.

unlike path_exists, a nonexistent path is a real NEXUS_PROGRAM_ERROR_FROM_ERRNO here
\-- there's no type to report if there's nothing there, unlike path_exists where nonexistence
is itself the (successful) answer.

**See:**

nexus_filesystem_path_info_get, if more than just the type is needed -- one lstat call
either way, so calling both back to back costs two.

### `nexus_filesystem_path_is_file`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_is_file(const NexusPath *path, boolean *is_file);
```

TRUE if path names a regular file. See nexus_filesystem_path_type_get's Description re: nonexistence.

### `nexus_filesystem_path_is_directory`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_is_directory(const NexusPath *path, boolean *is_directory);
```

TRUE if path names a directory. See nexus_filesystem_path_type_get's Description re: nonexistence.

### `nexus_filesystem_path_is_symlink`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_is_symlink(const NexusPath *path, boolean *is_symlink);
```

TRUE if path itself is a symlink (never resolved -- lstat, not stat). See nexus_filesystem_path_type_get's Description re: nonexistence.

### `nexus_filesystem_path_info_get`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_info_get(const NexusPath *path, NexusPathInfo *info);
```

struct stat's standard information about path, in one lstat call -- see NexusPathInfo.

a nonexistent path is a real NEXUS_PROGRAM_ERROR_FROM_ERRNO, same as
nexus_filesystem_path_type_get -- see its Description. Timestamps are built via
nexus_time_from_timespec with clock_origin=NCO_REAL (a filesystem timestamp's content is
genuinely UTC-epoch) and precision=NTP_UNKNOWN (nothing in a stat() call reports the
filesystem's actual timestamp granularity, so claiming otherwise would assert a precision
that isn't real -- see NexusTimePrecision's NTP_UNKNOWN).

### `nexus_filesystem_path_is_inside`

```c
extern boolean nexus_filesystem_path_is_inside(const NexusPath *directory, const NexusPath *path);
```

TRUE when path is directory or lies below it, judged by the text alone.

nothing is looked up, so give both resolved (nexus_filesystem_path_resolve): "." and ".."
and links are not followed.

**Returns:** whether it is.

**Ownership:** borrows both for the call.

**Errors:** a NULL argument asserts.

### `nexus_filesystem_path_is_present`

```c
extern boolean nexus_filesystem_path_is_present(const NexusPath *path);
```

nexus_filesystem_path_is_present tells whether something is at path, giving no error.

Follows symbolic links, so a dangling link is not present. A path that cannot be looked at, say for lack of
permission, counts as not present; use nexus_filesystem_path_exists where that must be told apart.

**Returns:** TRUE only when something was found there.

**Errors:** a NULL path is a programmer error (asserts).

**See:** nexus_filesystem_path_exists

### `nexus_filesystem_path_name_get`

```c
extern const char *nexus_filesystem_path_name_get(const NexusPath *path);
```

nexus_filesystem_path_name_get gives the last component of path, what follows its last '/'.

the whole path when it has no '/', and empty when it ends in one. Does not access the filesystem.

**Ownership:** returned pointer borrows storage from path; do not free.

**Errors:** a NULL path is a programmer error (asserts).

### `nexus_filesystem_path_is_absolute`

```c
static NEXUS_INLINE boolean nexus_filesystem_path_is_absolute(const NexusPath *path);
```

TRUE if path is absolute (starts with '/' on POSIX).

### `nexus_filesystem_path_resolve`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_path_resolve(const NexusPath *path, NexusPath *out_path);
```

resolves path to an absolute pathname with all symlinks followed.

Resolves relative input against the process working directory, follows links
in every component, and removes redundant separators and . and .. components.
All components must exist; a dangling link is an error. Ordinary files and
directories are accepted too. The result is a pathname snapshot, not protection
against filesystem changes before a later open. Implemented on Linux;
other platforms raise unsupported.

**Params:**

- `path` borrowed input; may be the same object as out_path
- `out_path` caller-owned output; empty on failure, never silently truncated

**Ownership:** no storage is retained or transferred; the output needs no cleanup.

**Errors:**

NULL path or out_path asserts. Returns OS errors for missing components,
denied access, link cycles or native length limits; FILE_SIZE_OUT_OF_RANGE
if the resolved pathname exceeds NexusPath capacity.

**Thread-safety:**

Safe for distinct output objects; callers synchronize process cwd changes
when resolving relative paths. Filesystem contents may change concurrently.

**See:** nexus_filesystem_path_is_symlink, adr/0018-symlink-path-resolution

### `nexus_filesystem_path_has_extension`

```c
extern boolean nexus_filesystem_path_has_extension(const NexusPath *path);
```

TRUE if the path's filename has a nonempty extension.

leading dots alone do not constitute an extension (e.g. ".gitignore"), and dots in parent directories are ignored. Does not access the filesystem.

### `nexus_filesystem_path_extension_get`

```c
extern const char *nexus_filesystem_path_extension_get(const NexusPath *path);
```

returns the path's extension without the leading dot, or NULL if absent.

**Ownership:** returned pointer borrows storage from path; do not free.

### `nexus_filesystem_path_extension_equals`

```c
extern boolean nexus_filesystem_path_extension_equals(const NexusPath *path, const char *extension);
```

TRUE if the path has the specified extension (without the leading dot).

comparison is case-sensitive.

### `nexus_filesystem_path_extension_is_any_of`

```c
extern boolean nexus_filesystem_path_extension_is_any_of(const NexusPath *path, const NexusDataArray *extensions);
```

TRUE if the path's extension matches any string in extensions.

extensions is a NexusDataArray of const char \* values, without leading dots. Comparison is case-sensitive.

### `nexus_filesystem_path_rename`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_path_rename(const NexusPath *old_path, const NexusPath *new_path);
```

renames or moves old_path to new_path -- one rename() call, works identically for files and directories (POSIX rename() doesn't distinguish them, so Nexus doesn't invent a separate "move" name for the same operation).

fails with a real NEXUS_PROGRAM_ERROR_FROM_ERRNO (errno EXDEV) if old_path and
new_path are on different filesystems -- deliberately no copy+delete fallback. Nexus is a
foundational library, not a framework: it surfaces the OS's actual semantics rather than
silently paying for a slow path the caller didn't ask for. A caller that needs to move across
filesystems composes it themselves from nexus_filesystem_file_copy /
nexus_filesystem_directory_collect_allocated + nexus_filesystem_file_delete /
nexus_filesystem_directory_delete.

### `nexus_filesystem_directory_create`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_directory_create(const NexusPath *directory_path);
```

creates directory_path -- EEXIST is not an error (the directory existing is the caller's actual goal).

does not create missing parent directories -- see nexus_filesystem_directory_create_parents.

### `nexus_filesystem_file_delete`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_filesystem_file_delete(const NexusPath *file_path);
```

deletes file_path if it exists -- nonexistence is not an error (the file being gone is the caller's actual goal).

### `NexusFileMode`

```c
typedef enum NexusFileMode {
  NFM_READ,
  NFM_READ_BINARY,
  NFM_WRITE,
  NFM_WRITE_BINARY,
  NFM_APPEND,
  NFM_APPEND_BINARY,
  NFM_READ_PLUS,
  NFM_READ_BINARY_PLUS,
  NFM_WRITE_PLUS,
  NFM_WRITE_BINARY_PLUS,
  NFM_APPEND_PLUS,
  NFM_APPEND_BINARY_PLUS,

  NFM_COUNT
} NexusFileMode;
```

how nexus_filesystem_file_open opens a file -- maps 1:1 onto fopen's mode strings.

### `NexusPathList`

```c
typedef struct NexusPathList {
  NexusPath *paths;
  uint64     count;
} NexusPathList;
```

a caller-owned or Nexus-allocated array of paths -- see nexus_filesystem_directory_collect / collect_allocated.

**Ownership:**

paths==NULL, count==0 is the empty/uninitialized state. A list produced by
collect_allocated owns its paths array and must go through nexus_filesystem_path_list_destroy;
a list produced by collect into a caller-supplied array never does (the caller owns that
storage however they created it).

### `nexus_filesystem_path_list_destroy`

```c
static NEXUS_INLINE void nexus_filesystem_path_list_destroy(NexusPathList *path_list);
```

releases a NexusPathList's paths array, if collect_allocated produced it. Safe to call on an already-empty/destroyed list.

called once per direct child during nexus_filesystem_directory_visit.

**Returns:** a real NexusError to stop the visit and propagate it; NEXUS_PROGRAM_ERROR_SUCCESS() to continue.

called once per entry during nexus_filesystem_directory_walk.

entry_type comes for free -- directory_walk already has to determine it to decide
whether to recurse into the entry, so passing it to the callback costs nothing extra (unlike
directory_visit, which never stats an entry at all and so has no type to offer).

**Returns:** a real NexusError to stop the walk and propagate it; NEXUS_PROGRAM_ERROR_SUCCESS() to continue.

called once per entry during a directory_collect\* function to decide whether it belongs in the result. TRUE includes the entry. entry_type comes for free -- see NexusFilesystemWalkCallback's Description.

### `NEXUS_ERROR_FILESYSTEM_FACILITY`

```c
#define NEXUS_ERROR_FILESYSTEM_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('F', 'S', 'Y', 'S')
```

the facility identifier for synthetic filesystem-subsystem errors -- conditions that aren't an OS errno at all, so they can't go through NEXUS_ERROR_OS_FACILITY's passthrough.

e.g. a regex pattern failing to compile: regcomp reports failure via its own
return code, not errno, so NEXUS_PROGRAM_ERROR_FROM_ERRNO has nothing to convert.

### `NexusFilesystemErrorCategory`

```c
typedef enum NexusFilesystemErrorCategory {
  NFSEC_GENERIC,

  NFSEC_COUNT
} NexusFilesystemErrorCategory;
```

categories within NexusFilesystemError; currently just NFSEC_GENERIC.

### `NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM`

```c
#define NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM 4096U /* of nexus_filesystem_bytes_read_private */
```

### `NEXUS_FILESYSTEM_ERROR_LIST`

```c
#define NEXUS_FILESYSTEM_ERROR_LIST(X, library, facility)                                                                                            \
  X(NEXUS_FILESYSTEM_ERROR_REGEX_PATTERN_INVALID, NFSEC_GENERIC, 1, library, facility)                                                               \
  X(NEXUS_FILESYSTEM_ERROR_FILE_TOO_SMALL, NFSEC_GENERIC, 2, library, facility)                                                                      \
  X(NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE, NFSEC_GENERIC, 4, library, facility)                                                                    \
  X(NEXUS_FILESYSTEM_ERROR_FILE_CHANGED, NFSEC_GENERIC, 5, library, facility)                                                                        \
  X(NEXUS_FILESYSTEM_ERROR_FILE_NOT_SEALED, NFSEC_GENERIC, 6, library, facility)                                                                     \
  X(NEXUS_FILESYSTEM_ERROR_SNAPSHOT_COPY_FAILURE, NFSEC_GENERIC, 7, library, facility)                                                               \
  X(NEXUS_FILESYSTEM_ERROR_NOEXEC_SOURCE, NFSEC_GENERIC, 8, library, facility)                                                                       \
  X(NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG, NFSEC_GENERIC, 9, library, facility)                                                                       \
  X(NEXUS_FILESYSTEM_ERROR_NOT_PRIVATE_FILE, NFSEC_GENERIC, 10, library, facility)                                                                   \
  X(NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE, NFSEC_GENERIC, 3, library, facility)
```

the filesystem subsystem's own synthetic error list, defining NexusFilesystemError via NEXUS_ERROR_FACILITY_DEFINE below.

### `NexusFilesystemError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusFilesystemError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_FILESYSTEM_FACILITY, NEXUS_FILESYSTEM_ERROR_LIST)
```

### `nexus_filesystem_file_open`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_open(const NexusPath *file_path, NexusFileMode mode, NexusFileHandle **out_file_handle);
```

opens file_path with the requested stream mode.

NFM_READ_BINARY_PLUS preserves existing contents and size;
NFM_WRITE_BINARY_PLUS creates or truncates the file to zero bytes.
Neither mode extends a file for mapping. Call nexus_filesystem_file_resize
explicitly before mapping more bytes than the file currently contains.

**Ownership:**

caller owns the returned handle; close with nexus_filesystem_file_close. On POSIX a
program this process starts does not inherit the open file.

**Errors:** invalid mode asserts; returns an OS error if fopen fails.

### `nexus_filesystem_file_open_beneath`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_open_beneath(const NexusPath *directory, const NexusPath *path, NexusFileHandle **out_handle,
                                                                      NexusPathInfo *out_info);
```

opens a regular file below a directory for reading, following no link on the way down.

For a path that was resolved and then checked, such as with
nexus_filesystem_path_is_inside: a link put in its place since is refused
rather than followed, so the file opened is below the directory. Never blocks,
whatever the path names. Linux 5.6 or newer.

**Params:**

- `directory` a resolved directory, itself followed as given
- `path` a resolved path below directory
- `out_handle` out; open as NFM_READ_BINARY; NULL on failure
- `out_info` out, nullable; what was opened; unchanged on failure

**Ownership:** borrows the paths for the call. Release the handle with nexus_filesystem_file_close.

**Errors:**

a NULL directory, path or out_handle asserts. Returns NEXUS_FILESYSTEM_ERROR_NOT_REGULAR_FILE for
what is not a file, and an OS error for a path that is not below directory, has a
link in it or cannot be opened.

### `nexus_filesystem_file_size_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_size_get(NexusFileHandle *file_handle, uint_large *out_size);
```

queries the OS-visible byte length of an open file.

does not move the stream position or flush buffered writes;
flush first when pending output must be included. Intended for regular
files and anonymous memory-backed files; device sizes need not describe
mappable ranges.

**Params:**

- `out_size` out; byte length on success, zero on returned failure

**Ownership:** borrows file_handle; does not retain or close it.

**Errors:**

NULL file_handle or out_size assert. Returns an OS error on fstat failure,
or NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE for an unrepresentable size.

**Thread-safety:** a size snapshot; synchronize with writes and resizing as needed.

### `nexus_filesystem_file_resize`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_resize(NexusFileHandle *file_handle, uint_large size);
```

grows or shrinks an open writable file to exactly size bytes.

Synchronizes buffered I/O before resizing. Growth preserves the existing
prefix and makes new bytes read as zero; shrink discards the removed data.
Zero size is valid. The stream position is unchanged, even beyond the new
EOF. Does not clear stream error/EOF indicators, remap existing views, or
reserve physical storage. A resize failure may follow a successful flush.
Shrinking a mapped file requires all users to stop accessing the removed
range first; later accesses may cause SIGBUS.

**Ownership:** borrows file_handle; does not retain or close it.

**Errors:**

NULL file_handle asserts. Returns NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE
when size exceeds off_t, or an OS error on flush/ftruncate failure.

**Thread-safety:** caller must synchronize stream I/O, resizing, and mapped access.

**See:** nexus_memory_map

### `nexus_filesystem_file_anonymous_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_anonymous_create(uint_large initial_size, NexusFileHandle **out_file_handle);
```

creates an anonymous, unnamed file backed by memory rather than a path -- readable,
writable, and resizable through the same nexus_filesystem_file\_\* functions as any file opened
by nexus_filesystem_file_open, and mappable via nexus_memory_map by passing the resulting
handle. Its content exists only as long as something holds the handle or a mapping of it open;
there is no NexusPath for it and nothing to unlink.

Linux-only for now (memfd_create; see nexus/adr/0004 for the precedent of shipping
a Linux-only capability rather than blocking on macOS's/BSD's shm_open, which is named and
needs an explicit unlink, or Windows's CreateFileMapping, a different API shape entirely) --
outside NEXUS_PLATFORM_LINUX this is NEXUS_PLATFORM_UNSUPPORTED_RAISE, same as everything else
in this file outside NEXUS_PLATFORM_POSIX.

**Params:**

- `initial_size` the file's starting size in bytes; grow or shrink it later the same way you
  would any other open file.

**Ownership:**

\*out_file_handle is owned by the caller; release it with nexus_filesystem_file_close,
same as a path-backed handle.

**Errors:**

NEXUS_PROGRAM_PRECONDITION: initial_size must be greater than 0; out_file_handle must be
non-NULL.
Returns NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE when initial_size
exceeds off_t, or an OS error on creation, sizing, or fdopen failure.

### `nexus_filesystem_file_executable_snapshot_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_executable_snapshot_create(const NexusPath *source_path, uint_large maximum_size,
                                                                                    boolean allow_noexec_source, NexusFileHandle **out_snapshot);
```

captures a nonempty regular file in an immutable executable snapshot.

Opens the source once without following its final symlink, then copies its
initially observed length into a private memory-backed file. Seals its bytes
and length before publishing a read-only stream positioned at zero. A
source longer than maximum_size is refused before any backing memory exists,
and no more than the observed length is ever copied. The
descriptor is close-on-exec. Other aliases cannot write, grow or truncate it.
Does not map or execute source bytes. Intermediate directory symlinks are
permitted; this is not a path-confinement API.
Concurrent source edits may produce a mixed copy; this is not an atomic
filesystem-version capture. Callers must authenticate the frozen result.
Linux-only; other platforms raise unsupported. Executable-memfd policy denial
is an error, never a request to weaken policy.
The copy does not inherit the source mount's noexec flag, so a source on such
a mount is refused unless allow_noexec_source is TRUE.

**Params:**

- `source_path` borrowed source pathname; not retained
- `maximum_size` largest accepted source length in bytes
- `allow_noexec_source` TRUE accepts a source on a noexec mount
- `out_snapshot` out; owned sealed handle on success, NULL on returned failure

**Ownership:**

Caller closes \*out_snapshot with nexus_filesystem_file_close. A native loader
consuming its descriptor must keep the handle alive until it retires that
descriptor's identity, including any retained native-loader aliases.

**Errors:**

NULL source_path or out_snapshot, or a zero maximum_size, assert. Returns NOT_REGULAR_FILE for other
source types, NOEXEC_SOURCE for a
refused noexec mount, FILE_TOO_SMALL for empty input, FILE_SIZE_OUT_OF_RANGE for a
length above maximum_size or not representable, FILE_CHANGED for observed length changes or early
EOF, SNAPSHOT_COPY_FAILURE for a write making no progress, FILE_NOT_SEALED
when seal verification fails, or an OS error on acquisition/copy/seal failure.
All synthetic reasons belong to NexusFilesystemError. Failure publishes no
handle and releases construction resources; secondary close failures are
reported without discarding the primary diagnostic.

**Thread-safety:**

Independent captures are concurrent. Synchronize handle use against close;
bytes and length remain immutable even when the source changes afterward.

**See:** adr/0016-executable-file-snapshots, nexus_memory_map

### `nexus_filesystem_file_descriptor_get`

```c
extern NEXUS_NODISCARD int32 nexus_filesystem_file_descriptor_get(NexusFileHandle *file_handle);
```

returns file_handle's raw platform file descriptor.

the one deliberate crack in NexusFileHandle's opacity (see its own Summary) -- for
a caller that has to hand the descriptor to something outside Nexus entirely, such as another
process (a Wayland compositor receiving a shared memory-backed buffer's fd, say). Nexus's own
functions never need this; reach for nexus_filesystem_file_read/write/etc. instead unless the
raw descriptor itself is genuinely the thing required.

**Errors:** NEXUS_PROGRAM_PRECONDITION: file_handle must be non-NULL.

### `nexus_filesystem_file_close`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_close(NexusFileHandle *file_handle);
```

closes file_handle. NULL is not an error (mirrors fclose(NULL) being a no-op contract elsewhere in this header, e.g. nexus_filesystem_file_flush).

on Linux a lock taken with nexus_filesystem_file_lock ends here, even while a process
started meanwhile still holds a copy of the descriptor. fclose can fail even after every prior
read/write succeeded (a buffered write's error surfacing late) -- returning NexusError\* here, like
every other function in this section, rather than discarding that the way a void return would.

### `nexus_filesystem_file_read`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_read(NexusFileHandle *file_handle, byte *buffer, uint_large byte_length,
                                                              uint_large *out_bytes_read, boolean *out_reached_eof);
```

reads up to byte_length bytes sequentially from file_handle's current position.

**Params:**

- `out_reached_eof` set TRUE only when the stream is actually exhausted, never on a mere short read that isn't EOF

### `nexus_filesystem_file_read_at`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_read_at(NexusFileHandle *file_handle, byte *buffer, uint_large byte_length,
                                                                 uint32 start_byte, uint_large *out_bytes_read);
```

reads up to byte_length bytes starting at start_byte, seeking there first -- random access, independent of the handle's current position.

### `nexus_filesystem_file_read_line`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_read_line(NexusFileHandle *file_handle, char *buffer, uint_large buffer_max_length,
                                                                   uint_large *out_bytes_read);
```

reads one line (delimiter stripped, not included) into a caller-owned fixed buffer -- truncates silently if the line doesn't fit, same as fgets.

### `nexus_filesystem_file_read_line_allocated`, `nexus_filesystem_file_write`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_read_line_allocated(NexusFileHandle *file_handle, char **io_buffer,
                                                                             uint_large *io_buffer_capacity, uint_large *out_bytes_read,
                                                                             boolean *out_reached_eof);
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_write(NexusFileHandle *file_handle, const byte *bytes, uint_large length,
                                                               uint_large *out_bytes_written);
```

reads one line of any length into a Nexus-owned, growable buffer -- never truncates.

handles \\n, \\r\\n, and a bare trailing \\r as line endings, none of which end up in
the returned text. \*io_buffer is allocated/grown via nexus_memory_allocate/reallocate as
needed; it is the caller's to nexus_memory_deallocate whenever they're done reusing it across
calls (this function only ever grows it, never frees it).

**Params:**

- `io_buffer` in/out -- pass \*io_buffer=NULL, \*io_buffer_capacity=0 the first time; reuse both across repeated calls to amortize growth
- `io_buffer_capacity` in/out -- current allocated size of \*io_buffer

### `nexus_filesystem_file_flush`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_flush(NexusFileHandle *file_handle);
```

flushes file_handle's buffered writes to the OS. NULL is a no-op, not an error.

### `nexus_filesystem_file_sync`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_sync(NexusFileHandle *file_handle);
```

makes everything written to file_handle durable on the storage device.

Flushes buffered writes, then waits until the operating system reports the
file's contents and size on stable storage. This is the barrier a journal
needs before it may rely on what it wrote.

**Errors:**

NULL file_handle asserts. Returns an OS error when flushing or syncing fails;
what reached the device is then unknown.

**Thread-safety:** caller synchronizes access to the handle.

### `nexus_filesystem_file_write_at`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_write_at(NexusFileHandle *file_handle, const byte *bytes, uint_large length,
                                                                  uint_large offset);
```

writes all of length bytes at offset, independently of the stream position.

Writes through the descriptor, past the stream buffer: flush before mixing
with nexus_filesystem_file_write on one handle. Writing beyond the end
extends the file.

**Errors:**

NULL file_handle, or NULL bytes with a non-zero length, asserts. Returns
NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE when offset + length is not a
file offset, or an OS error, after which part of the range may be written.

**Thread-safety:** concurrent calls on disjoint ranges are safe.

### `nexus_filesystem_file_lock`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_lock(NexusFileHandle *file_handle, boolean exclusive, boolean *out_acquired);
```

takes an advisory lock on the whole file without waiting.

A shared lock admits other shared locks; an exclusive lock admits none. The
lock belongs to this open file and ends when it is closed. Only processes
that also lock are held off.

**Params:**

- `out_acquired` out; FALSE when another holder prevents the lock

**Errors:**

NULL arguments assert. Returns an OS error for any failure other than the
lock being held.

### `nexus_filesystem_directory_sync`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_sync(const NexusPath *directory_path);
```

makes a directory's entries durable, such as a file just created or renamed in it.

**Errors:**

NULL directory_path asserts. Returns an OS error if the directory cannot be
opened or synced.

### `nexus_filesystem_file_copy`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_copy(const NexusPath *source_path, const NexusPath *destination_path);
```

copies source_path's contents onto destination_path, creating destination_path's parent directories if needed. Overwrites destination_path if it already exists.

### `nexus_filesystem_file_ensure_parent_directory`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_ensure_parent_directory(const NexusPath *file_path);
```

creates every missing ancestor directory of file_path (not file_path itself) -- see nexus_filesystem_directory_create_parents.

### `nexus_filesystem_text_write`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_text_write(const NexusPath *path, const char *text, uint_large length);
```

writes text to a file whole, creating the folders above it: into a file beside it that is renamed over path when
complete, so that a file that exists is never left half written.

**Params:**

- `length` bytes of text to write

**Errors:** NULL arguments assert; an OS error leaves the file as it was.

### `nexus_filesystem_text_read_allocated`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_text_read_allocated(const NexusPath *path, char **out_text, uint_large *out_length);
```

reads a whole file into memory, with a 0 after its last byte.

**Params:**

- `out_text` out; release with nexus_memory_deallocate
- `out_length` optional out; the bytes read, without the 0

**Errors:** NULL arguments assert; an OS error leaves out_text NULL.

### `nexus_filesystem_bytes_read_allocated`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_read_allocated(const NexusPath *path, byte **out_bytes, uint_large *out_length);
```

reads a whole file into memory as bytes, with a 0 after the last byte that the length does not count.

Opens the file, reads all of it and closes it, so a caller holds no handle and has nothing to clean up on any path. The size is
taken when the file is opened: a file that grows afterwards is read only up to that size, and one that shrinks gives the bytes that
were still there. A symbolic link is followed. The allocation is as large as the file, so a file that is not trusted to be small
is read with nexus_filesystem_bytes_read_into (a bound the caller sets) or mapped with nexus_filesystem_file_map.

**Params:**

- `out_bytes` out; release with nexus_memory_deallocate, also for an empty file, whose block is the one byte of the 0
- `out_length` optional out; the bytes read, without the 0

**Ownership:** the caller owns \*out_bytes on success; it is NULL on failure.

**Errors:** NULL path or out_bytes asserts; an OS error (no such file, a directory, no permission) leaves \*out_bytes NULL.

**See:** nexus_filesystem_text_read_allocated, nexus_filesystem_bytes_read_into, nexus_filesystem_file_map

### `nexus_filesystem_bytes_read_into`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_read_into(const NexusPath *path, byte *buffer, uint_large capacity, uint_large *out_length);
```

reads a whole file into a buffer that the caller supplies, without allocating.

The call for a hot path or for a file that is not trusted to be small: nothing is allocated, and a file larger than the buffer is
refused after capacity bytes were read, so the cost is bounded by the caller's own size. A symbolic link is followed.

**Params:**

- `buffer` destination; may be NULL only when capacity is 0
- `capacity` bytes that buffer holds
- `out_length` out; the bytes stored; 0 on failure

**Errors:**

NULL path or out_length asserts, as does a NULL buffer with a capacity above 0. GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE
when the file holds more than capacity bytes (the buffer then holds an unspecified part of it); an OS error otherwise.

**See:** nexus_filesystem_bytes_read_allocated

### `nexus_filesystem_bytes_write`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_write(const NexusPath *path, const byte *bytes, uint_large length);
```

writes bytes to a file whole, creating the folders above it: into a file beside it that is renamed over path when complete,
so that a file that exists is never left half written.

The file beside it is named path followed by .tmp. It is replaced if it is already there, is followed if it is a symbolic link, and
is deleted again when the write fails. Two writers of one path at once are not supported; the caller serializes them. When path
is itself a symbolic link, the link is replaced and not the file it points to. The replacement is atomic but not durable: use
nexus_filesystem_bytes_write_durable where a power failure must not lose it.

**Params:**

- `bytes` may be NULL only when length is 0, which writes an empty file; length  bytes to write

**Errors:**

NULL path asserts, as does NULL bytes with a length above 0; a path too long to take .tmp is
GLOBAL_NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE; an OS error leaves the file as it was.

**See:** nexus_filesystem_text_write, nexus_filesystem_bytes_append

### `nexus_filesystem_bytes_write_durable`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_write_durable(const NexusPath *path, const byte *bytes, uint_large length);
```

nexus_filesystem_bytes_write that survives a power failure: the bytes are synced before the rename, and the
folder that holds path after it.

folders it has to create above path are not themselves synced.

**Params:**

- `bytes` may be NULL only when length is 0; length  bytes to write

**Errors:** as nexus_filesystem_bytes_write. An error from syncing the folder leaves path already replaced.

**See:** nexus_filesystem_bytes_write, nexus_filesystem_directory_sync

### `nexus_filesystem_bytes_append`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_append(const NexusPath *path, const byte *bytes, uint_large length);
```

appends bytes to the end of a file, creating the file, and the folders above it, when they are missing.

Opens for appending, writes every byte and closes. It is not atomic: a failure part-way leaves the bytes already written, and
writers that append to one file at once may interleave their bytes. A symbolic link is followed.

**Params:**

- `bytes` may be NULL only when length is 0, which creates the file if it is missing; length  bytes to append

**Errors:** NULL path asserts, as does NULL bytes with a length above 0; an OS error.

**See:** nexus_filesystem_text_append, nexus_filesystem_bytes_write

### `nexus_filesystem_text_append`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_text_append(const NexusPath *path, const char *text, uint_large length);
```

like nexus_filesystem_bytes_append, for text.

**Params:**

- `text` may be NULL only when length is 0; length  bytes of text to append

### `NexusFileMapping`

```c
typedef struct NexusFileMapping {
  const byte *data;
  uint_large  size;
  void       *base;
} NexusFileMapping;
```

a whole file mapped into memory, read-only, from nexus_filesystem_file_map.

**Fields:**

- `data` the bytes of the file, to read; NULL for an empty file
- `size` their count; 0 for an empty file
- `base` private: the address that nexus_filesystem_file_unmap releases (equal to data); leave it alone

**Ownership:**

a mapping that holds data is released once with nexus_filesystem_file_unmap, which clears it. The zero state
{NULL, 0, NULL} is a valid empty mapping.

### `nexus_filesystem_file_map`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_map(const NexusPath *path, NexusFileMapping *out_mapping);
```

maps a whole file into memory, read-only, in one call.

Opens the file, maps all of it as private read-only pages and closes it again; the mapping stays valid without the file open. Pages
are read from the file as they are touched, so a large file costs address space and not memory up front. An empty file gives a
mapping with data NULL and size 0 and needs no release, since nothing can be mapped at size 0. A symbolic link is followed.
Whether a change that another process makes to the file shows in the mapping is up to the OS. A file that is made shorter
while it is mapped makes reads of the part that was cut off raise SIGBUS: map files that nothing else shrinks, and copy with
nexus_filesystem_bytes_read_allocated where that cannot be promised.

**Params:**

- `out_mapping` out; the zero state on failure

**Errors:**

NULL path or out_mapping asserts; an OS error from opening, sizing or mapping; NEXUS_FILESYSTEM_ERROR_FILE_TOO_SMALL when the
file shrank between the size query and the mapping.

**See:** nexus_filesystem_file_unmap, nexus_memory_map, adr/0011-explicit-file-sizing-for-memory-maps

### `nexus_filesystem_file_unmap`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_unmap(NexusFileMapping *mapping);
```

releases a mapping from nexus_filesystem_file_map and clears it.

a mapping that holds no data (an empty file, or one already released) is left as it is and reports success, so releasing
twice is harmless.

**Ownership:** on success the pointers into the mapping are invalid and the mapping is the zero state.

**Errors:** NULL mapping asserts; an OS error from the unmap leaves the mapping as it was.

**Thread-safety:** the caller stops every access to the mapping first.

### `nexus_filesystem_directory_create_parents`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_create_parents(const NexusPath *directory_path);
```

like nexus_filesystem_directory_create, but creates every missing ancestor directory too (mkdir -p).

### `nexus_filesystem_directory_temporary_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_temporary_create(const char *prefix, NexusPath *out_path);
```

creates a new, empty directory under the system's temporary directory, open to this user alone.

**Params:**

- `prefix` the start of its name, without '/'
- `out_path` out; resolved, as nexus_filesystem_path_resolve gives; left unchanged on failure

**Ownership:** the directory is the caller's to delete.

**Errors:** a NULL argument or a prefix with '/' asserts. Returns an OS error. Linux only.

### `nexus_filesystem_directory_delete`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_delete(const NexusPath *directory_path, boolean recursive);
```

deletes directory_path. Nonexistence is not an error. recursive=FALSE only removes an empty directory (same failure as POSIX rmdir on a non-empty one); recursive=TRUE deletes its contents first.

the recursive case classifies each entry via nexus_filesystem_path_is_directory
(lstat-based) specifically so a symlink to a directory is never followed and recursed into --
it is deleted as the leaf (the link itself) it is, exactly like a real "rm -rf" never
descending through a symlink.

### `nexus_filesystem_path_delete`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_path_delete(const NexusPath *path);
```

deletes what is at path, whatever it is: a directory with all in it, anything else as a file. Nonexistence is not an error.

for a caller that does not know which of the two is there. A symlink is deleted itself, whatever it points at, as
nexus_filesystem_directory_delete does with the links it meets.

**Params:**

- `path` what to delete

**Errors:** NULL path asserts. Returns the OS error of looking at or deleting it; what was deleted before the error stays deleted.

**See:** nexus_filesystem_file_delete, nexus_filesystem_directory_delete

### `nexus_filesystem_bytes_read_private`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_read_private(const NexusPath *path, byte *out_bytes, uint_large size);
```

nexus_filesystem_bytes_read_private reads a secret of a known size from a file that only its owner can reach, such as a
signing key.

The file must be a regular file of exactly size bytes, owned by the effective user, with no permission for group or others. A
symbolic link to such a file is followed. The bytes pass through no memory tracing, and buffers that held them are cleared.

**Params:**

- `out_bytes` out; size bytes, unchanged on failure. Clear them with nexus_memory_bytes_clear_secure.
- `size` the file's exact size, above 0 and at most NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM

**Ownership:** borrows path; the caller owns the buffer.

**Errors:**

NULL arguments and a size out of range assert. Returns NEXUS_FILESYSTEM_ERROR_NOT_PRIVATE_FILE for a file that is not as
above, and an OS error for I/O. Raises unsupported outside POSIX.

### `nexus_filesystem_bytes_write_private`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_write_private(const NexusPath *path, const byte *bytes, uint_large size);
```

nexus_filesystem_bytes_write_private writes a secret to a file that only its owner can reach, such as a signing key.

The file has permission 0600 from its creation, whatever the umask, so that nexus_filesystem_bytes_read_private accepts it. It is
written beside path, under path followed by .tmp, and renamed over it when complete: what was at path, a symbolic link included,
is replaced, and whatever was at the .tmp name is removed, never written through. Missing folders above it are made, with the
permissions any folder gets. The bytes pass through no memory tracing and no buffer of Nexus. Two writers of one path at once
are not supported.

**Params:**

- `size` bytes to write, above 0 and at most NEXUS_FILESYSTEM_PRIVATE_SIZE_MAXIMUM

**Ownership:** borrows path and bytes.

**Errors:**

NULL arguments and a size out of range assert. A path too long to take .tmp is
NEXUS_FILESYSTEM_ERROR_FILE_SIZE_OUT_OF_RANGE; an OS error leaves what was at path. Raises unsupported outside POSIX.

### `nexus_filesystem_file_digest`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_file_digest(NexusHashAlgorithm algorithm, const NexusPath *path, byte *out_digest,
                                                                uint_large capacity);
```

nexus_filesystem_file_digest hashes a file's bytes, as nexus_hash_digest hashes them in memory.

the file is read a piece at a time, so its size costs no memory. A symbolic link is followed. A file that changes
while it is read gives the digest of what was read.

**Params:**

- `out_digest` caller-owned buffer of at least capacity bytes

**Errors:** as nexus_hash_digest, and NULL path asserts; an OS error for a file that cannot be read. out_digest is unchanged on failure.

### `nexus_filesystem_symlink_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_symlink_create(const NexusPath *target, const NexusPath *link_path);
```

nexus_filesystem_symlink_create makes link_path a symbolic link to target.

**Params:**

- `target` what the link holds; it need not exist

**Ownership:** borrows both paths for the call.

**Errors:** NULL arguments assert. An OS error, such as for a link_path that exists. Raises unsupported outside POSIX.

### `nexus_filesystem_directory_visit`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_visit(const NexusPath *directory_path, NexusFilesystemVisitCallback *callback,
                                                                    void *user_data);
```

calls callback once for each direct child of directory_path (one level, never recurses). "." and ".." are never visited.

### `nexus_filesystem_directory_walk`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_walk(const NexusPath *directory_path, boolean recursive,
                                                                   NexusFilesystemWalkCallback *callback, void *user_data);
```

like nexus_filesystem_directory_visit, but optionally descends into subdirectories -- callback receives each entry's type for free (see NexusFilesystemWalkCallback). Never follows a symlink to recurse into it (see nexus_filesystem_directory_delete's Description -- same lstat-based reasoning).

**Errors:**

the OS errors of reading; NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG for an entry whose path does not fit a NexusPath, as
nexus_filesystem_directory_visit and a recursive nexus_filesystem_directory_delete return it too.

### `nexus_filesystem_directory_entries_collect`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_entries_collect(NexusDataArena *arena, const NexusPath *directory, boolean recursive,
                                                                              NexusDataList **out_entries);
```

nexus_filesystem_directory_entries_collect lists a directory into an arena, sorted by the bytes of the paths.

as nexus_filesystem_directory_walk, which follows no link, but with relative paths in one list.

**Params:**

- `directory` borrowed
- `out_entries` out; a list of NexusFilesystemEntry, empty for an empty directory; NULL on failure

**Ownership:** the list, its entries and their paths live in the arena.

**Errors:** NULL arguments assert. Returns what nexus_filesystem_directory_walk returns; a failed call may leave memory in the arena.

### `nexus_filesystem_bytes_read_beneath`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_bytes_read_beneath(NexusDataArena *arena, const NexusPath *directory, const char *relative,
                                                                       byte **out_bytes, uint_large *out_length);
```

nexus_filesystem_bytes_read_beneath reads a regular file below a directory into an arena, following no link.

the file is opened as by nexus_filesystem_file_open_beneath. A 0 follows the bytes, which the length does not count.

**Params:**

- `directory` a resolved directory
- `relative` the file's path below it
- `out_bytes` out; NULL on failure
- `out_length` out; 0 on failure

**Ownership:** borrows directory and relative; the bytes live in the arena.

**Errors:**

NULL arguments assert. Returns NEXUS_FILESYSTEM_ERROR_PATH_TOO_LONG for a path that does not fit a NexusPath, and what
nexus_filesystem_file_open_beneath and nexus_filesystem_file_read return.

### `nexus_filesystem_directory_collect`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_collect(const NexusPath *directory_path, boolean recursive,
                                                                      NexusFilesystemFilterCallback *filter, const void *filter_user_data,
                                                                      NexusPathList *out_path_list);
```

like nexus_filesystem_directory_walk, but collects matching entries into a list instead of calling a callback per entry.

filter is nullable (NULL means "everything matches"). Two calling shapes: pass an
already-sized out_path_list->paths (out_path_list->count as its capacity) to fill a
caller-owned buffer -- NEXUS_PROGRAM_PRECONDITION_ALWAYS if it turns out too small; or pass
out_path_list->paths==NULL to only count matches into out_path_list->count, so the caller can
size a buffer (or just call nexus_filesystem_directory_collect_allocated instead). Costs one
full walk per call either way -- calling it once to count then again to fill costs two.

### `nexus_filesystem_directory_collect_allocated`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_collect_allocated(const NexusPath *directory_path, boolean recursive,
                                                                                NexusFilesystemFilterCallback *filter, const void *filter_user_data,
                                                                                NexusPathList *out_path_list);
```

like nexus_filesystem_directory_collect, but allocates out_path_list->paths itself (via nexus_memory_allocate) sized exactly to the match count -- walks twice internally (count, then fill).

**Ownership:** caller must nexus_filesystem_path_list_destroy(out_path_list) when done.

### `nexus_filesystem_directory_collect_matching_allocated`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_directory_collect_matching_allocated(const NexusPath *directory_path, boolean recursive,
                                                                                         const char *regex_pattern, NexusPathList *out_path_list);
```

like nexus_filesystem_directory_collect_allocated, but the filter is a POSIX extended regular expression matched against each entry's full path, instead of a callback.

**Errors:** a NEXUS_ERROR_OS_FACILITY error carrying regcomp's own message if regex_pattern fails to compile.

### `NexusSpecialDirectory`

```c
typedef enum NexusSpecialDirectory {
  NSD_HOME,
  NSD_TEMP,
  NSD_CONFIG,
  NSD_CACHE,
  NSD_DATA,
  NSD_OPT,

  NSD_COUNT
} NexusSpecialDirectory;
```

which standard, well-known directory nexus_filesystem_special_directory_get should resolve.

POSIX/Linux only -- e.g. NSD_OPT (the FHS's /opt) has no Windows equivalent at all,
and Nexus doesn't implement Windows regardless (see the getter's own NEXUS_PLATFORM_POSIX
guard). The set below is the common, standard subset worth having a foundational library
resolve for you: user-specific locations POSIX/XDG already standardizes, so getting them
wrong (or reinventing the fallback chain per-caller) is pure risk with no offsetting benefit.

**Fields:**

- `NSD_HOME` $HOME, or the current user's passwd entry if HOME isn't set (e.g. under cron)
- `NSD_TEMP` $TMPDIR, $TMP, $TEMP, or /tmp -- first one set wins
- `NSD_CONFIG` $XDG_CONFIG_HOME, or $HOME/.config -- where a well-behaved program keeps its config
- `NSD_CACHE` $XDG_CACHE_HOME, or $HOME/.cache -- disposable, regeneratable data
- `NSD_DATA` $XDG_DATA_HOME, or $HOME/.local/share -- persistent, non-disposable application data
- `NSD_OPT` /opt -- the FHS's fixed location for self-contained third-party packages; not
  sourced from an environment variable, there isn't one

### `nexus_filesystem_special_directory_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_special_directory_get(NexusSpecialDirectory directory, NexusPath *out_path);
```

### `nexus_filesystem_executable_path_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_filesystem_executable_path_get(NexusPath *out_path);
```

returns the absolute path of this process's executable, independently of cwd.

**Ownership:** writes caller-owned storage; clears it on failure.

**Errors:**

NULL output asserts; returns OS or FILE_SIZE_OUT_OF_RANGE errors.
Currently implemented on Linux; other platforms raise unsupported.

**Thread-safety:** independent calls are safe; no cached paths or allocations.

## STDIO

### `nexus_stdio_stdout_write`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdout_write(const byte *bytes, uint_large byte_length, uint_large *out_bytes_written);
```

writes byte_length bytes from bytes to stdout.

**Params:**

- `out_bytes_written` out; bytes actually written before any error

**Errors:** NEXUS_PROGRAM_ERROR_FROM_ERRNO if the underlying stream reports a write error.

### `nexus_stdio_stdout_write_cstring`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdout_write_cstring(const char *text);
```

writes a NUL-terminated string to stdout.

### `nexus_stdio_stdout_write_formatted`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdout_write_formatted(const char *format, ...);
```

formats format+... printf-style and writes the result to stdout.

formats into a fixed 4096-byte internal buffer -- a formatted message longer than
that is silently truncated, same as nexus_strings_string_format_with_truncation.

### `nexus_stdio_stdout_flush`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdout_flush(void);
```

flushes stdout's buffered writes to the OS.

### `nexus_stdio_stderr_write`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stderr_write(const byte *bytes, uint_large byte_length, uint_large *out_bytes_written);
```

writes byte_length bytes from bytes to stderr.

**Params:**

- `out_bytes_written` out; bytes actually written before any error

**Errors:** NEXUS_PROGRAM_ERROR_FROM_ERRNO if the underlying stream reports a write error.

### `nexus_stdio_stderr_write_cstring`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stderr_write_cstring(const char *text);
```

writes a NUL-terminated string to stderr.

### `nexus_stdio_stderr_write_formatted`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stderr_write_formatted(const char *format, ...);
```

formats format+... printf-style and writes the result to stderr.

formats into a fixed 4096-byte internal buffer -- a formatted message longer than
that is silently truncated, same as nexus_strings_string_format_with_truncation.

### `nexus_stdio_stderr_flush`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stderr_flush(void);
```

flushes stderr's buffered writes to the OS.

### `nexus_stdio_stdin_read_line`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdin_read_line(char *buffer, uint_large buffer_max_length, boolean *out_reached_eof);
```

reads one line from stdin into buffer (delimiter stripped, not included) -- truncates silently if the line doesn't fit, same as fgets.

**Params:**

- `out_reached_eof` set TRUE only when stdin is actually exhausted, never on a mere short read that isn't EOF

flushes stdout first, so a prompt printed just before this call appears before the read blocks.

**Errors:** NEXUS_PROGRAM_ERROR_FROM_ERRNO if the underlying stream reports a read error.

### `nexus_stdio_stdin_is_terminal`

```c
extern boolean nexus_stdio_stdin_is_terminal(void);
```

TRUE when stdin is connected to an interactive terminal device rather than a pipe/file/redirect.

### `NEXUS_ERROR_STDIO_FACILITY`, `NEXUS_STDIO_ERROR_LIST`

```c
#define NEXUS_ERROR_STDIO_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('S', 'T', 'D', 'I')
#define NEXUS_STDIO_ERROR_LIST(X, library, facility)                                                                                                 \
  X(NEXUS_STDIO_ERROR_CLEANUP_REGISTRATION_FAILED, 0u, 1u, library, facility)                                                                        \
  X(NEXUS_STDIO_ERROR_EDIT_UNAVAILABLE, 0u, 2u, library, facility)
```

### `NexusStdioError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusStdioError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_STDIO_FACILITY, NEXUS_STDIO_ERROR_LIST)
```

### `nexus_stdio_stdout_is_terminal`

```c
extern boolean nexus_stdio_stdout_is_terminal(void);
```

TRUE when stdout is connected to a terminal device.

### `nexus_stdio_stderr_is_terminal`

```c
extern boolean nexus_stdio_stderr_is_terminal(void);
```

TRUE when stderr is connected to a terminal device.

### `nexus_stdio_stdin_read_byte`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdin_read_byte(byte *out_byte, boolean *out_reached_eof);
```

reads one byte from stdin without line interpretation.

**Params:**

- `out_byte` out; unchanged at EOF or on error
- `out_reached_eof` out; TRUE only at clean EOF

**Ownership:** borrows output storage only for this call.

**Errors:** NULL outputs assert; stream failures return an errno-derived error.

**Thread-safety:** serialize with other stdin readers and terminal editing.

### `nexus_stdio_stdin_edit_begin`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdin_edit_begin(void);
```

starts one process-wide Linux terminal editing scope on stdin.

Saves terminal attributes, disables canonical input, echo, signal handling,
input CR/LF translation and software flow control, and reads one byte at
a time. Pending input is preserved. Registers best-effort restoration at
normal process exit; callers still end each scope explicitly.

**Ownership:** caller owns the scope until stdin_edit_end succeeds.

**Errors:**

An already active scope asserts. Terminal failures return errno-derived
errors; cleanup registration failure returns CLEANUP_REGISTRATION_FAILED.
Nonterminal stdin returns EDIT_UNAVAILABLE. Unsupported platforms raise.

**Thread-safety:** process-global; serialize begin/end and all stdin readers.

### `nexus_stdio_stdin_edit_end`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdin_edit_end(void);
```

restores stdin's saved terminal attributes; an inactive scope is a no-op.

**Ownership:** ends the editing scope on success; failure leaves it available for retry.

**Errors:** returns an errno-derived error if restoration fails; unsupported platforms raise.

**Thread-safety:** process-global; serialize with editing and stdin readers.

### `nexus_stdio_stdin_read`

```c
extern NEXUS_NODISCARD NexusError *nexus_stdio_stdin_read(byte *buffer, uint_large byte_length, uint_large *out_bytes_read);
```

reads exactly byte_length bytes from stdin (binary), blocking until they arrived or stdin ended.

for framed protocols whose messages are not line-terminated. A short result means stdin reached its end.

**Params:**

- `out_bytes_read` the number of bytes stored; less than byte_length only at the end of stdin

**Errors:** NEXUS_PROGRAM_ERROR_FROM_ERRNO if the underlying stream reports a read error.

### `nexus_stdio_stdout_columns_get`

```c
extern NEXUS_NODISCARD uint32 nexus_stdio_stdout_columns_get(void);
```

the width of the terminal behind stdout, in columns.

0 when stdout is not a terminal or the platform does not say. Currently answered on Linux only.

**Thread-safety:** independent calls are safe.

## LINE EDITOR

### `NexusLineEditor`

```c
typedef struct NexusLineEditor NexusLineEditor;
```

one line of terminal input being edited, which other threads can print above.

Cursor movement, deletion, history and a single screen row that scrolls
sideways for long lines. Keys: arrows, Home, End, Delete, Backspace, Enter,
Ctrl-A/E/B/F (move), Ctrl-P/N (history), Ctrl-K/U/W (delete), Ctrl-L (clear
the screen), Ctrl-C (interrupt), Ctrl-D (end, on an empty line).
Every character counts as one column.

### `NexusLineEditorEvent`

```c
typedef enum NexusLineEditorEvent {
  NLEE_NONE,     /* the line is still being edited */
  NLEE_LINE,     /* a line was entered */
  NLEE_END,      /* the input ended */
  NLEE_INTERRUPT /* Ctrl-C, or a captured interrupt or termination signal */
} NexusLineEditorEvent;
```

where the editor's screen output goes.

**Params:**

- `bytes` borrowed for the call; text and terminal control sequences

### `NexusLineEditorConfiguration`

```c
typedef struct NexusLineEditorConfiguration {
  const char             *prompt;           /* copied; may hold terminal colour sequences */
  NexusLineEditorWriteFn *write;            /* NULL writes to stdout */
  void                   *write_user_data;  /* borrowed until the editor is destroyed */
  uint32                  columns;          /* 0 asks the terminal before each redraw */
  uint32                  history_capacity; /* entered lines kept; 0 keeps none */
} NexusLineEditorConfiguration;
```

### `nexus_line_editor_configuration_default`

```c
extern NEXUS_NODISCARD NexusLineEditorConfiguration nexus_line_editor_configuration_default(void);
```

a "> " prompt on stdout, the terminal's own width and 200 lines of history.

### `nexus_line_editor_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_line_editor_create(const NexusLineEditorConfiguration *configuration, NexusLineEditor **out_editor);
```

creates an editor; the terminal is not touched until a line is read.

**Params:**

- `configuration` borrowed for the call
- `out_editor` out; owned by the caller, NULL on failure

**Errors:** NULL arguments assert. Returns a threads error when no lock can be made.

### `nexus_line_editor_destroy`

```c
extern void nexus_line_editor_destroy(NexusLineEditor *editor);
```

releases an editor nobody is using; NULL is accepted.

### `nexus_line_editor_line_begin`

```c
extern NEXUS_NODISCARD NexusError *nexus_line_editor_line_begin(NexusLineEditor *editor);
```

shows the prompt for a new, empty line.

**Errors:** returns the writer's error.

### `nexus_line_editor_byte_feed`

```c
extern NEXUS_NODISCARD NexusError *nexus_line_editor_byte_feed(NexusLineEditor *editor, byte value, NexusLineEditorEvent *out_event);
```

applies one input byte to the line and redraws it.

for input that does not come from stdin; nexus_line_editor_read does this itself.

**Params:**

- `out_event` out; what the byte completed

**Errors:** returns the writer's error.

### `nexus_line_editor_line_get`

```c
extern NEXUS_NODISCARD const char *nexus_line_editor_line_get(const NexusLineEditor *editor, uint_large *out_length);
```

the line as it stands, NUL-terminated.

**Params:**

- `out_length` optional; its length in bytes

**Ownership:** borrowed until the next call that changes the line.

### `nexus_line_editor_read`

```c
extern NEXUS_NODISCARD NexusError *nexus_line_editor_read(NexusLineEditor *editor, NexusLineEditorEvent *out_event);
```

shows the prompt and reads from the terminal on stdin until the line is done.

Puts the terminal into editing mode for the call. Input that arrived after
the line, as when several lines are pasted, is kept for the next call.

**Errors:**

Returns EDIT_UNAVAILABLE when stdin is not a terminal, and terminal, read or
writer errors. Currently implemented on Linux; other platforms raise.

**Thread-safety:** one reader at a time; nexus_line_editor_print may run meanwhile.

### `nexus_line_editor_print`

```c
extern NEXUS_NODISCARD NexusError *nexus_line_editor_print(NexusLineEditor *editor, const char *text);
```

writes text above the line being edited, which is then redrawn intact.

a newline is added when text does not end with one.

**Errors:** returns the writer's error.

**Thread-safety:** safe from any thread.

## ENVIRONMENT

### `nexus_environment_variable_get`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_environment_variable_get(const char *name, char *buffer, uint_large buffer_max_length,
                                                                               boolean *out_found);
```

reads environment variable name into buffer.

does not cache -- another part of the process (or, via nexus_environment_variable_set,
this one) can change the environment between calls, so a cached value could go stale; see
adr/00XX. A client that wants to avoid repeated lookups owns that decision and that cache.

**Params:**

- `out_found` set FALSE (buffer left empty) when name isn't set at all -- not an error

**Errors:** NEXUS_PROGRAM_PRECONDITION if buffer is too small for a variable that IS set

### `nexus_environment_variable_set`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_environment_variable_set(const char *name, const char *value);
```

sets (or replaces) environment variable name to value in the current process.

### `nexus_environment_variable_unset`

```c
static NEXUS_INLINE NEXUS_NODISCARD NexusError *nexus_environment_variable_unset(const char *name);
```

removes environment variable name from the current process, if it exists.

## SIGNALS

### `NexusSignal`

```c
typedef enum NexusSignal {
  NEXUS_SIGNAL_INTERRUPT, /* SIGINT */
  NEXUS_SIGNAL_TERMINATE, /* SIGTERM */

  NEXUS_SIGNAL_COUNT
} NexusSignal;
```

a process-level signal Nexus can capture portably.

### `nexus_signals_capture`

```c
extern NEXUS_NODISCARD NexusError *nexus_signals_capture(NexusSignal signal);
```

installs Nexus's handling for signal -- received afterward, it's recorded (see nexus_signals_received_get/exchange), never acted on inside the handler itself.

### `nexus_signals_release`

```c
extern NEXUS_NODISCARD NexusError *nexus_signals_release(NexusSignal signal);
```

restores the platform's default handling for signal and clears its received state.

### `nexus_signals_received_get`

```c
extern boolean nexus_signals_received_get(NexusSignal signal);
```

TRUE if signal has been received since capture or the most recent clear/exchange. Does not clear it.

### `nexus_signals_received_exchange`

```c
extern boolean nexus_signals_received_exchange(NexusSignal signal);
```

like nexus_signals_received_get, but also clears the received state -- an atomic check-and-clear.

### `nexus_signals_received_clear`

```c
extern void nexus_signals_received_clear(NexusSignal signal);
```

clears signal's received state without reporting it first.

## PROCESS

### `NexusProcess`

```c
typedef struct NexusProcess NexusProcess;
```

a child OS process spawned by nexus_process_spawn.

Linux-only (see nexus/adr/0004) -- outside NEXUS_PLATFORM_LINUX every function
below is NEXUS_PLATFORM_UNSUPPORTED_RAISE. Owns a pidfd and, for each stream opened with
NEXUS_PROCESS_STREAM_PIPE, the parent-side end of that pipe. Reaping the child (via
nexus_process_poll, nexus_process_wait, or nexus_process_communicate) is the caller's
responsibility, same as any spawned process -- an exited-but-never-reaped child is a zombie
until either something reaps it or this process itself exits.

### `NexusProcessStreamMode`

```c
typedef enum NexusProcessStreamMode {
  NEXUS_PROCESS_STREAM_INHERIT, /* shares this process's own fd, e.g. visible in the same terminal */
  NEXUS_PROCESS_STREAM_PIPE,    /* a pipe nexus_process_communicate writes to / reads from */
  NEXUS_PROCESS_STREAM_DISCARD, /* redirected to /dev/null */

  NEXUS_PROCESS_STREAM_MODE_COUNT
} NexusProcessStreamMode;
```

how one of a spawned process's three standard streams is connected.

### `NexusProcessSpawnOptions`

```c
typedef struct NexusProcessSpawnOptions {
  const char *const     *argv;
  const char *const     *envp;
  const char            *working_directory;
  NexusProcessStreamMode stdin_mode;
  NexusProcessStreamMode stdout_mode;
  NexusProcessStreamMode stderr_mode;
} NexusProcessSpawnOptions;
```

nexus_process_spawn's specification for the child to start.

**Params:**

- `argv` borrowed, not retained past the call; NULL-terminated; argv\[0\] is the
  program: executed as given when it contains a '/', otherwise looked up
  through PATH by nexus_process_spawn (see there for which PATH); the child
  sees argv\[0\] unchanged, whatever file the lookup found;
  NexusProcessArguments builds one without sizing it by hand
- `envp` nullable, borrowed, not retained; NULL-terminated when given; NULL means
  the child inherits this process's current environment; an empty array
  means an empty environment, not an inherited one; NexusProcessEnvironment
  builds one, such as the current environment with a few changes; its PATH
  entry, or this process's PATH when NULL, is where a bare argv\[0\] is looked up
- `working_directory` nullable, borrowed, not retained; NULL means the child inherits this
  process's current working directory

### `NexusProcessExitKind`

```c
typedef enum NexusProcessExitKind {
  NEXUS_PROCESS_EXIT_NORMAL,   /* ran to completion or called exit()/_exit(); detail is the exit code */
  NEXUS_PROCESS_EXIT_SIGNALED, /* terminated by a signal, e.g. a crash or an external kill; detail is the signal number */

  NEXUS_PROCESS_EXIT_KIND_COUNT
} NexusProcessExitKind;
```

how a reaped process finished.

### `NexusProcessExitStatus`

```c
typedef struct NexusProcessExitStatus {
  NexusProcessExitKind kind;
  int32                detail;
} NexusProcessExitStatus;
```

a reaped process's outcome -- the mechanism nexus_process_wait/poll/communicate use to
report a crash (NEXUS_PROCESS_EXIT_SIGNALED) exactly like any other outcome, with no dependency
on whether the child itself made any C-level distinction between an assert, a precondition, or
a raw segfault -- from here, all of those are just "terminated by a signal".

### `nexus_process_exit_status_is_success`

```c
static NEXUS_INLINE boolean nexus_process_exit_status_is_success(const NexusProcessExitStatus *status);
```

TRUE when the process ran to its end and said it succeeded: it exited, with status 0.

**Errors:** NULL status asserts.

### `NexusProcessSignal`

```c
typedef enum NexusProcessSignal {
  NEXUS_PROCESS_SIGNAL_INTERRUPT, /* SIGINT */
  NEXUS_PROCESS_SIGNAL_TERMINATE, /* SIGTERM */
  NEXUS_PROCESS_SIGNAL_KILL,      /* SIGKILL -- cannot be caught, blocked, or ignored by the child */

  NEXUS_PROCESS_SIGNAL_COUNT
} NexusProcessSignal;
```

a signal nexus_process_signal can send to a running child.

deliberately a separate type from NexusSignal (SIGNALS section above): NexusSignal
models a signal delivered TO this process; this type models a signal THIS process sends TO a
child -- same underlying platform signal numbers, opposite direction, different contract (that
section captures and defers; this one fires immediately via pidfd_send_signal).

### `NexusProcessArguments`

```c
typedef struct NexusProcessArguments NexusProcessArguments;
```

a growable argument list that yields the NULL-terminated array NexusProcessSpawnOptions.argv wants.

each argument is a private copy, so a caller can append literals, formatted text and
buffers it reuses afterward. Every append is exactly one argument: nothing is split on spaces and
no shell interprets quotes or metacharacters, so untrusted text appended here stays one argv
element. The list has no fixed capacity.

**Ownership:** owned by the caller, released with nexus_process_arguments_destroy.

**Thread-safety:** callers synchronize access to one list; distinct lists are independent.

**See:** nexus_process_spawn

### `NexusProcessEnvironment`

```c
typedef struct NexusProcessEnvironment NexusProcessEnvironment;
```

a growable environment that yields the NULL-terminated NAME=value array NexusProcessSpawnOptions.envp wants.

starts empty or as a snapshot of this process's environment, then takes changes by name:
set replaces an existing entry in place or appends a new one, unset removes it. Each entry is a
private copy, so nothing here touches this process's own environment.

**Ownership:** owned by the caller, released with nexus_process_environment_destroy.

**Thread-safety:** callers synchronize access to one environment; distinct environments are independent.

**See:** nexus_process_spawn, nexus_environment_variable_set

### `nexus_process_arguments_create`

```c
extern NEXUS_NODISCARD NexusProcessArguments *nexus_process_arguments_create(void);
```

creates an empty argument list.

**Returns:** an owned list; never NULL.

**Errors:** allocation follows Nexus's panic-on-exhaustion contract.

### `nexus_process_arguments_append`

```c
extern void nexus_process_arguments_append(NexusProcessArguments *arguments, const char *argument);
```

appends a copy of argument as the next argument.

**Params:**

- `argument` borrowed, copied before return; may be empty

**Errors:** a NULL arguments or argument is a programmer error (asserts).

### `nexus_process_arguments_append_formatted`

```c
extern void nexus_process_arguments_append_formatted(NexusProcessArguments *arguments, const char *format, ...);
```

appends the printf-style format+... result as the next argument, always one argument.

formats with the same engine as nexus_strings_string_format_with_truncation but into an
exactly sized copy, so there is no buffer to size and no truncation. Spaces, quotes and any other
character in the result stay inside that one argument.

**Example:**

```c
nexus_process_arguments_append_formatted(arguments, "--%s", option_name);
nexus_process_arguments_append_formatted(arguments, "--jobs=%u", job_count);
```

**Errors:** a NULL arguments or format is a programmer error (asserts).

### `nexus_process_arguments_array_get`

```c
extern NEXUS_NODISCARD const char *const *nexus_process_arguments_array_get(const NexusProcessArguments *arguments);
```

the argument array for NexusProcessSpawnOptions.argv: every argument in order, then NULL.

an empty list yields an array holding only NULL, which nexus_process_spawn rejects as a
programmer error because argv\[0\] names the program. The array and its strings stay owned by
arguments, so it can be handed to nexus_process_spawn directly; spawn does not retain it, so the
list may be destroyed as soon as spawn returns.

**Returns:** borrowed; valid until the next append to arguments or its destruction.

**Errors:** a NULL arguments is a programmer error (asserts).

**Example:**

```c
arguments = nexus_process_arguments_create();
nexus_process_arguments_append(arguments, "/usr/bin/python3");
nexus_process_arguments_append(arguments, "tool.py");
options.argv = nexus_process_arguments_array_get(arguments);
error        = nexus_process_spawn(&options, &process);
nexus_process_arguments_destroy(arguments);
```

### `nexus_process_arguments_destroy`

```c
extern void nexus_process_arguments_destroy(NexusProcessArguments *arguments);
```

releases arguments, every argument copy and every array nexus_process_arguments_array_get returned.

**Params:**

- `arguments` NULL is accepted as a no-op

### `nexus_process_environment_create`

```c
extern NEXUS_NODISCARD NexusProcessEnvironment *nexus_process_environment_create(void);
```

creates an empty environment: a child spawned with it sees no variables at all.

**Returns:** an owned environment; never NULL.

**Errors:** allocation follows Nexus's panic-on-exhaustion contract.

### `nexus_process_environment_create_inherited`

```c
extern NEXUS_NODISCARD NexusProcessEnvironment *nexus_process_environment_create_inherited(void);
```

creates an environment holding a snapshot of this process's variables as they are now.

later changes to this process's own environment, such as nexus_environment_variable_set,
do not show up in the snapshot. Linux only: NEXUS_PLATFORM_UNSUPPORTED_RAISE elsewhere.

**Returns:** an owned environment; never NULL.

**Errors:** allocation follows Nexus's panic-on-exhaustion contract.

**Thread-safety:** not safe while another thread changes this process's environment.

**Complexity:** O(n) time and space for n variables.

### `nexus_process_environment_set`

```c
extern void nexus_process_environment_set(NexusProcessEnvironment *environment, const char *name, const char *value);
```

sets name to value, replacing the existing entry for name in place, else appending one.

an inherited environment that somehow lists name twice ends with one entry, the first
one replaced, since that is the one getenv would report.

**Params:**

- `name` borrowed, copied before return; non-empty and without '='
- `value` borrowed, copied before return; may be empty

**Errors:**

a NULL environment, name or value, or a name that is empty or contains '=', is a programmer
error (asserts).

**Complexity:** O(n) time for n entries.

### `nexus_process_environment_set_formatted`

```c
extern void nexus_process_environment_set_formatted(NexusProcessEnvironment *environment, const char *name, const char *format, ...);
```

like nexus_process_environment_set, but the value is the printf-style format+... result.

**Example:**

```c
nexus_process_environment_set_formatted(environment, "PATH", "%s/bin:%s", tool_root, search_path);
```

**Params:**

- `name` as nexus_process_environment_set

**Errors:**

a NULL environment, name or format, or a name that is empty or contains '=', is a programmer
error (asserts).

**Complexity:** O(n) time for n entries.

### `nexus_process_environment_unset`

```c
extern void nexus_process_environment_unset(NexusProcessEnvironment *environment, const char *name);
```

removes every entry named name; a name that is not present is not an error.

**Params:**

- `name` borrowed; non-empty and without '='

**Errors:**

a NULL environment or name, or a name that is empty or contains '=', is a programmer error
(asserts).

**Complexity:** O(n) time for n entries.

### `nexus_process_environment_array_get`

```c
extern NEXUS_NODISCARD const char *const *nexus_process_environment_array_get(const NexusProcessEnvironment *environment);
```

the environment array for NexusProcessSpawnOptions.envp: every NAME=value entry in order, then NULL.

an empty environment yields an array holding only NULL, which gives the child an empty
environment; only a NULL envp inherits. The array and its strings stay owned by environment, so
it can be handed to nexus_process_spawn directly; spawn does not retain it.

**Returns:** borrowed; valid until the next set or unset on environment or its destruction.

**Errors:** a NULL environment is a programmer error (asserts).

**Example:**

```c
environment = nexus_process_environment_create_inherited();
nexus_process_environment_set(environment, "PYTHONUNBUFFERED", "1");
nexus_process_environment_unset(environment, "DISPLAY");
options.envp = nexus_process_environment_array_get(environment);
error        = nexus_process_spawn(&options, &process);
nexus_process_environment_destroy(environment);
```

### `nexus_process_environment_destroy`

```c
extern void nexus_process_environment_destroy(NexusProcessEnvironment *environment);
```

releases environment, every entry copy and every array nexus_process_environment_array_get returned.

**Params:**

- `environment` NULL is accepted as a no-op

### `nexus_process_spawn`

```c
extern NEXUS_NODISCARD NexusError *nexus_process_spawn(const NexusProcessSpawnOptions *options, NexusProcess **out_process);
```

spawns options->argv\[0\] as a child process.

forks, then in the child only calls async-signal-safe operations (dup2/close/chdir/
execve/\_exit) before either exec succeeds or \_exit(127) runs -- never anything from Nexus's own
error/context/allocation machinery, which is not safe to touch between fork and exec. A setup
failure in the child (a bad working_directory, a stream that can't be redirected, or execve
itself failing, e.g. ENOENT) is relayed back to the parent over a close-on-exec pipe and
reported here as an ordinary errno-based NexusError -- the same failure a direct, unforked
execve would have reported, just observed from the parent instead of losing it in an unreachable
child. On any failure, no child is left running and every descriptor this call opened is closed.
Program lookup: execve never searches PATH, so a bare argv\[0\] such as "clang" is resolved here,
in the parent, before the fork. A name containing '/' is executed as given. Any other name is
looked up in the PATH of the environment the child receives -- options->envp's PATH when envp is
given, this process's PATH when it is NULL, the lookup \`env PATH=... name\` makes -- and an unset
PATH falls back to confstr(\_CS_PATH), as execvp does. The first entry holding a regular file this
process may execute wins; a directory or a file without execute permission is skipped. A relative
or empty entry means this process's working directory, even when working_directory starts the
child elsewhere. When nothing matches, the call fails before any fork, with ENOENT, or EACCES
when candidates existed but none could be executed. The aliases and functions of an interactive
shell are not involved: only PATH is.

**Params:**

- `out_process` out; on success, an owned handle this process later releases with
  nexus_process_destroy

**Ownership:** \*out_process is owned by the caller on success, untouched on failure.

**Errors:**

a NULL options/out_process, a NULL or empty options->argv, or a NULL options->argv\[0\] is
a programmer error (asserts). Every other failure (program lookup/pipe/fork/dup2/chdir/execve,
all real errno conditions) is a NexusError via NEXUS_PROGRAM_ERROR_FROM_ERRNO.

**Thread-safety:**

safe to call concurrently for distinct calls; like fork() generally, avoid calling
this while another thread might be mutating state this process's child-side setup depends on.
With envp NULL the program lookup reads this process's environment, so it must not race with
nexus_environment_variable_set or nexus_environment_variable_unset.

**See:** adr/0004

### `nexus_process_id_get`

```c
extern int32 nexus_process_id_get(const NexusProcess *process);
```

process's OS process ID.

**Errors:** NULL process is a programmer error (asserts).

### `nexus_process_stdin_fd_get`

```c
extern int32 nexus_process_stdin_fd_get(const NexusProcess *process);
```

process's parent-side stdin pipe write-fd, for direct incremental writes while process
is still running.

an alternative to nexus_process_communicate's one-shot write, for a caller that needs
multiple write/read round-trips against a still-running child (e.g. dispatching more than one
request to a long-lived worker process) rather than draining it once to exit. The fd's lifecycle
stays owned by process -- nexus_process_destroy closes it; the caller must never close it
independently. Once nexus_process_communicate is called on this process, that call takes over
the fd (may close it itself on EPIPE) -- do not mix communicate with direct use of this fd on
the same process.

**Errors:**

a NULL process, or a process whose stdin_mode was not NEXUS_PROCESS_STREAM_PIPE at spawn
time, is a programmer error (asserts).

**See:** adr/0004

### `nexus_process_stdout_fd_get`

```c
extern int32 nexus_process_stdout_fd_get(const NexusProcess *process);
```

process's parent-side stdout pipe read-fd -- see nexus_process_stdin_fd_get.

**Errors:**

a NULL process, or a process whose stdout_mode was not NEXUS_PROCESS_STREAM_PIPE at spawn
time, is a programmer error (asserts).

**See:** adr/0004

### `nexus_process_poll`

```c
extern NEXUS_NODISCARD NexusError *nexus_process_poll(NexusProcess *process, NexusProcessExitStatus *out_status, boolean *out_has_exited);
```

checks whether process has exited yet, without blocking.

once a process is observed to have exited (by this, nexus_process_wait, or
nexus_process_communicate), it is reaped immediately and the same NexusProcessExitStatus is
cached and returned again on every later call -- never re-waited, never re-reaped.

**Params:**

- `out_status` untouched when \*out_has_exited comes back FALSE

**Errors:**

NULL process/out_status/out_has_exited is a programmer error (asserts). A real poll/wait
failure (not "still running") is a NexusError via NEXUS_PROGRAM_ERROR_FROM_ERRNO.

### `nexus_process_wait`

```c
extern NEXUS_NODISCARD NexusError *nexus_process_wait(NexusProcess *process, int32 timeout_milliseconds, NexusProcessExitStatus *out_status,
                                                      boolean *out_has_exited);
```

like nexus_process_poll, but blocks until process exits or timeout_milliseconds elapses.

a signal the process handles does not end the wait, nor nexus_process_communicate's: a caller that
must react to one passes a finite timeout.

**Params:**

- `timeout_milliseconds` negative waits with no time limit; zero polls once without blocking

**Errors:** same as nexus_process_poll.

### `nexus_process_communicate`

```c
extern NEXUS_NODISCARD NexusError *nexus_process_communicate(NexusProcess *process, const void *stdin_data, uint_large stdin_size,
                                                             NexusDataList *out_stdout, NexusDataList *out_stderr, int32 timeout_milliseconds,
                                                             NexusProcessExitStatus *out_status, boolean *out_has_exited);
```

writes stdin_data to process, drains its stdout/stderr as they arrive, and waits for it
to exit -- all in one bounded loop, avoiding the classic pipe deadlock of writing a large stdin
in full before ever reading a child's output (a child that fills its own stdout pipe waiting
for a reader, while the parent is still blocked writing stdin, deadlocks both sides).

a stream only accumulates into out_stdout/out_stderr if its spawn-time mode was
NEXUS_PROCESS_STREAM_PIPE; otherwise the corresponding out parameter must be NULL and is left
untouched. If process's stdin was not piped, stdin_data/stdin_size must be 0/NULL. Once process
exits, any stdin_data left unwritten is simply discarded, including when the child closes its
stdin read end early (EPIPE) without consuming everything offered -- a partial consumer is not
a failure of this call, matching every mainstream language's "communicate" primitive.

**Params:**

- `stdin_data` borrowed, not retained; ignored if stdin_size is 0
- `out_stdout` nullable; must be non-NULL exactly when process's stdout_mode was
  NEXUS_PROCESS_STREAM_PIPE; bytes are appended via nexus_data_list_append_uninitialized
  (element_size 1), not cleared first
- `out_stderr` like out_stdout, for stderr
- `timeout_milliseconds` negative waits with no time limit; see nexus_process_wait

**Errors:**

NULL process/out_status/out_has_exited, an out_stdout/out_stderr that doesn't match its
stream's spawn-time mode, or stdin_data/stdin_size given for a non-piped stdin is a programmer
error (asserts). A real poll/read/write failure (not EPIPE while writing stdin, see Description)
is a NexusError via NEXUS_PROGRAM_ERROR_FROM_ERRNO.

### `nexus_process_signal`

```c
extern NEXUS_NODISCARD NexusError *nexus_process_signal(NexusProcess *process, NexusProcessSignal signal);
```

sends signal to process via pidfd_send_signal -- race-free even if process's pid has
since been reused by an unrelated process, unlike kill(pid, ...) against a stored pid number.

**Errors:**

NULL process or signal >= NEXUS_PROCESS_SIGNAL_COUNT is a programmer error (asserts). A
real send failure, including ESRCH because process already exited, is a NexusError via
NEXUS_PROGRAM_ERROR_FROM_ERRNO.

### `nexus_process_group_signal`

```c
extern NEXUS_NODISCARD NexusError *nexus_process_group_signal(NexusProcess *process, NexusProcessSignal signal);
```

nexus_process_group_signal sends signal to every process of the group that process leads.

The child is meant to lead a process group of its own, as one started through "setsid" or one
that called setpgid does. Where no group has its id and the child is not yet reaped, the child
itself is signalled: just after spawning, "setsid" may not have made the group, and there is
nothing else to reach. A group outlives its leader, so this still reaches what the child started
after the child has ended. Signal before the child is reaped: once the group is then empty, the
system may give the id to another.

**Ownership:** borrows process for the call.

**Errors:** as nexus_process_signal; a missing group of a child already reaped is a NexusError.

### `nexus_process_destroy`

```c
extern void nexus_process_destroy(NexusProcess *process);
```

releases process's Nexus-side resources (pidfd, any open pipe fds, the handle itself).

never sends any signal and never blocks waiting for exit, regardless of whether
process has exited yet -- destroy is resource release, not a lifecycle action. If process is
still running when destroyed, it keeps running untouched; if it later exits with nothing left
to reap it (nexus_process_poll/wait/communicate were never called first), it becomes a zombie
until this program exits, same as any orphaned unreaped child -- a caller that needs a
running process actually stopped calls nexus_process_signal first and reaps the result before
destroying.

**Params:**

- `process` NULL is accepted as a no-op.

## THREADS

### `NEXUS_THREAD_SAFE`

```c
#define NEXUS_THREAD_SAFE TRUE
```

### `NEXUS_ERROR_THREADS_FACILITY`

```c
#define NEXUS_ERROR_THREADS_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('T', 'H', 'R', 'D')
```

the facility identifier for the threads subsystem's own errors, those not passed through from errno.

### `NexusThreadsErrorCategory`

```c
typedef enum NexusThreadsErrorCategory {
  NTEC_GENERIC,

  NTEC_COUNT
} NexusThreadsErrorCategory;
```

categories within NexusThreadsError; currently just NTEC_GENERIC.

### `NEXUS_THREADS_ERROR_LIST`

```c
#define NEXUS_THREADS_ERROR_LIST(X, library, facility)                                                                                               \
  X(NEXUS_THREADS_ERROR_CHANNEL_CLOSED, NTEC_GENERIC, 1, library, facility)                                                                          \
  X(NEXUS_THREADS_ERROR_PRIORITY_NOT_LOWERED, NTEC_GENERIC, 2, library, facility)
```

### `NexusThreadsError`

```c
NEXUS_ERROR_FACILITY_DEFINE(NexusThreadsError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_THREADS_FACILITY, NEXUS_THREADS_ERROR_LIST)
```

### `NexusThread`

```c
typedef struct NexusThread NexusThread;
```

an OS thread created by nexus_threads_create.

### `NexusMutex`

```c
typedef struct NexusMutex NexusMutex;
```

a recursive-capable OS mutex.

### `NexusCond`

```c
typedef struct NexusCond NexusCond;
```

an OS condition variable, used together with a NexusMutex.

### `NexusSemaphore`

```c
typedef struct NexusSemaphore NexusSemaphore;
```

a counting OS semaphore.

### `NexusThreadsWaitGroup`

```c
typedef struct NexusThreadsWaitGroup NexusThreadsWaitGroup;
```

a Go-style WaitGroup -- a counter that nexus_threads_waitgroup_wait blocks on until it reaches zero.

### `NexusThreadFunc`

```c
typedef void (*NexusThreadFunc)(void *user_data);
```

a function nexus_threads_create runs on the new thread, receiving the user_data it was given.

### `nexus_threads_sleep`

```c
extern void nexus_threads_sleep(NexusDuration duration);
```

suspends the calling thread for at least duration (zero or negative returns immediately).

### `nexus_threads_spin_wait`

```c
extern void nexus_threads_spin_wait(NexusDuration duration);
```

like nexus_threads_sleep, but busy-waits instead of yielding to the scheduler -- only for durations short enough that a context switch would cost more than the wait itself.

### `nexus_threads_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_create(NexusThread **out_thread, NexusThreadFunc entry_func, void *user_data);
```

spawns a new thread running entry_func(user_data).

### `nexus_threads_join`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_join(NexusThread *thread);
```

blocks until thread finishes, then frees its handle.

every created thread must eventually be joined, or both the OS
thread and its handle leak.

**Ownership:** success consumes thread; failure preserves it for a later join.

**Errors:** NULL thread asserts; otherwise returns the OS join error.

### `nexus_threads_priority_lower`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_priority_lower(void);
```

lowers the calling thread's scheduling priority, for background work such as a long search.

The thread then gives way to the process's other threads when they want the same processors.
It stays low until it ends; an unprivileged thread cannot raise itself again on every platform, so
there is no call that does. Call it from a thread you own, never from a NexusThreadsPool job:
nexus_threads_pool_group_wait and range_run also run jobs on the calling thread, which would stay
low. Calling it again changes nothing.
Linux: nice 19. Windows: THREAD_PRIORITY_LOWEST. macOS: QOS_CLASS_UTILITY. Other platforms are not
supported. Whether a thread created by a lowered thread starts low differs between platforms (it
does on Linux): call this in each thread that must be low.

**Errors:**

GLOBAL_NEXUS_THREADS_ERROR_PRIORITY_NOT_LOWERED when the operating system refuses; the
message carries its error number.

**Thread-safety:** affects only the calling thread.

**Example:**

```c
static void search_worker(void *user_data) {
  NexusError *error = nexus_threads_priority_lower();
  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) { ... log it and search at normal priority ... }
  ...
}
```

### `nexus_threads_mutex_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_mutex_create(NexusMutex **out_mutex);
```

allocates and initializes a recursive-capable mutex.

### `nexus_threads_mutex_lock`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_mutex_lock(NexusMutex *mutex);
```

blocks until exclusive ownership of mutex is acquired.

### `nexus_threads_mutex_try_lock`

```c
extern boolean nexus_threads_mutex_try_lock(NexusMutex *mutex);
```

acquires exclusive ownership of mutex without blocking. Returns TRUE if acquired.

### `nexus_threads_mutex_unlock`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_mutex_unlock(NexusMutex *mutex);
```

releases exclusive ownership of mutex.

### `nexus_threads_mutex_destroy`

```c
extern void nexus_threads_mutex_destroy(NexusMutex *mutex);
```

frees mutex. mutex must be unlocked first.

### `nexus_threads_cond_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_cond_create(NexusCond **out_cond);
```

allocates and initializes a condition variable.

### `nexus_threads_cond_wait`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_cond_wait(NexusCond *cond, NexusMutex *mutex);
```

atomically unlocks mutex and blocks until signaled, then re-acquires mutex before returning.

### `nexus_threads_cond_wait_timeout`

```c
extern boolean nexus_threads_cond_wait_timeout(NexusCond *cond, NexusMutex *mutex, NexusDuration duration);
```

like nexus_threads_cond_wait, but gives up after duration. Returns TRUE if signaled, FALSE if it timed out.

### `nexus_threads_cond_wait_until`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_cond_wait_until(NexusCond *cond, NexusMutex *mutex, NexusTime deadline, boolean *out_signaled);
```

waits on a condition until an absolute monotonic deadline.

**Params:**

- `mutex` borrowed; held once on entry, held again on return
- `out_signaled` out; FALSE on timeout or error, TRUE on wake (possibly spurious)

**Ownership:** retains neither synchronization handle nor output storage.

**Errors:**

NULL arguments or a non-monotonic deadline assert. Returns an OS wait
error separately from timeout; callers must recheck their predicate.

**Thread-safety:** follows the associated mutex and condition's lifetime.

### `nexus_threads_cond_signal`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_cond_signal(NexusCond *cond);
```

wakes at least one thread waiting on cond.

### `nexus_threads_cond_broadcast`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_cond_broadcast(NexusCond *cond);
```

wakes every thread waiting on cond.

### `nexus_threads_cond_destroy`

```c
extern void nexus_threads_cond_destroy(NexusCond *cond);
```

frees cond.

### `nexus_threads_semaphore_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_semaphore_create(NexusSemaphore **out_semaphore, uint32 initial_count);
```

allocates and initializes a counting semaphore starting at initial_count.

### `nexus_threads_semaphore_wait`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_semaphore_wait(NexusSemaphore *sem);
```

decrements sem's counter, blocking while it's zero.

### `nexus_threads_semaphore_post`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_semaphore_post(NexusSemaphore *sem);
```

increments sem's counter, unblocking one waiter if any.

### `nexus_threads_semaphore_destroy`

```c
extern void nexus_threads_semaphore_destroy(NexusSemaphore *sem);
```

frees sem.

### `nexus_threads_waitgroup_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_waitgroup_create(NexusThreadsWaitGroup **out_waitgroup);
```

allocates and initializes a waitgroup at counter 0.

### `nexus_threads_waitgroup_add`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_waitgroup_add(NexusThreadsWaitGroup *waitgroup, int32 delta);
```

adds delta (may be negative) to waitgroup's counter -- unblocks every waiter once it reaches zero.

**Errors:** NEXUS_PROGRAM_ASSERT (NEXUS_DEVELOPER_MODE only) if the counter would drop below zero.

### `nexus_threads_waitgroup_done`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_waitgroup_done(NexusThreadsWaitGroup *waitgroup);
```

nexus_threads_waitgroup_add(waitgroup, -1).

### `nexus_threads_waitgroup_wait`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_waitgroup_wait(NexusThreadsWaitGroup *waitgroup);
```

blocks until waitgroup's counter reaches zero (returns immediately if it's already there).

### `nexus_threads_waitgroup_try_wait`

```c
extern boolean nexus_threads_waitgroup_try_wait(NexusThreadsWaitGroup *waitgroup);
```

TRUE if waitgroup's counter is currently zero. Never blocks; the result is only a snapshot.

### `nexus_threads_waitgroup_destroy`

```c
extern void nexus_threads_waitgroup_destroy(NexusThreadsWaitGroup *waitgroup);
```

frees waitgroup. Nothing may still be waiting on it.

### `NexusChannel`

```c
typedef struct NexusChannel NexusChannel;
```

a bounded, fixed-capacity FIFO for passing fixed-size elements between threads -- a Go-style buffered channel.

element_size is fixed at creation and every element is copied by value in and out
of an internal ring buffer -- there is no per-message allocation, so there's no per-message
ownership question either (unlike a channel of raw pointers, where every message needs someone
to eventually free whatever it points to, exactly once). Passing a pointer through is still
possible and exactly as cheap: create with element_size = sizeof(void\*), send &your_pointer --
this is a superset of a pointer-only channel, not a different, more restrictive thing.
Capacity must be at least 1 -- an unbuffered/rendezvous channel (capacity 0, a direct
sender-meets-receiver handoff) needs genuinely different internal logic and isn't implemented
yet.

### `nexus_threads_channel_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_channel_create(NexusChannel **out_channel, uint_large element_size, uint_large capacity);
```

allocates a channel holding up to capacity elements of element_size bytes each.

### `nexus_threads_channel_create_recursive`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_channel_create_recursive(NexusChannel **out_channel, uint_large element_size, uint_large capacity);
```

like nexus_threads_channel_create, but the channel's internal mutex is recursive.

lets the same thread safely call nexus_threads_channel_send/try_send/receive/try_receive
on this channel again from inside a callback triggered by its own first call (e.g. a diagnostic
hook that itself logs through the same channel) instead of self-deadlocking on a second,
same-thread lock attempt. Plain nexus_threads_channel_create is the right default -- prefer it
unless a caller specifically needs same-thread reentrancy; the recursive path costs a little
more per lock/unlock and turns an accidental double-lock elsewhere into silent success instead
of a loud deadlock.

### `nexus_threads_channel_send`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_channel_send(NexusChannel *channel, const void *element);
```

copies element_size bytes from element into the channel, blocking while it's full.

**Errors:** a real NexusError if the channel has been closed (whether or not it was already full) -- sending on a closed channel never succeeds.

### `nexus_threads_channel_try_send`

```c
extern boolean nexus_threads_channel_try_send(NexusChannel *channel, const void *element);
```

like nexus_threads_channel_send, but returns FALSE immediately instead of blocking (full, or closed) rather than sending.

### `nexus_threads_channel_receive`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_channel_receive(NexusChannel *channel, void *out_element, boolean *out_closed);
```

copies the oldest buffered element_size bytes into out_element, blocking while the channel is empty and not yet closed.

closed does not mean "nothing more to receive" by itself -- a closed channel still
drains whatever was already buffered before out_closed is finally reported TRUE. Every
already-sent element is always delivered; closing only ever stops further sends.

**Params:**

- `out_closed` set FALSE whenever an element was actually delivered; TRUE only once the
  channel is both closed and empty (out_element is untouched in that case)

### `nexus_threads_channel_try_receive`

```c
extern boolean nexus_threads_channel_try_receive(NexusChannel *channel, void *out_element);
```

like nexus_threads_channel_receive, but returns FALSE immediately instead of blocking (empty and not yet closed) rather than receiving.

unlike the blocking form, does not distinguish "empty, try again later" from
"closed and drained" -- both return FALSE. Use nexus_threads_channel_receive when that
distinction matters.

### `nexus_threads_channel_close`

```c
extern void nexus_threads_channel_close(NexusChannel *channel);
```

marks channel closed -- every blocked/future send fails, every blocked/future receive still drains whatever's buffered first. Safe to call from any thread, exactly once semantically (a second close is a no-op).

### `nexus_threads_channel_destroy`

```c
extern void nexus_threads_channel_destroy(NexusChannel *channel);
```

frees channel. Nothing may still be sending to or receiving from it.

### `NEXUS_THREADS_ATOMIC_ALIGN`

```c
#define NEXUS_THREADS_ATOMIC_ALIGN(bytes) __attribute__((aligned(bytes)))
```

concrete, allocation-free atomic values -- may be embedded directly in a struct and zero-initialized with ordinary C aggregate initialization ({0}).

every operation is sequentially consistent. Once a value is reachable from more
than one thread, it must only ever be touched through this API, never its .storage field
directly.

### `NexusAtomicInt32`, `NexusAtomicUint32`, `NexusAtomicInt64`, `NexusAtomicUint64`

```c
typedef struct NEXUS_THREADS_ATOMIC_ALIGN(4) NexusAtomicInt32 {
  volatile int32 storage;
} NexusAtomicInt32;
typedef struct NEXUS_THREADS_ATOMIC_ALIGN(4) NexusAtomicUint32 {
  volatile uint32 storage;
} NexusAtomicUint32;
typedef struct NEXUS_THREADS_ATOMIC_ALIGN(8) NexusAtomicInt64 {
  volatile int64 storage;
} NexusAtomicInt64;
typedef struct NEXUS_THREADS_ATOMIC_ALIGN(8) NexusAtomicUint64 {
  volatile uint64 storage;
} NexusAtomicUint64;
```

### `NexusAtomicBoolean`, `NexusAtomicPointer`

```c
typedef struct NEXUS_THREADS_ATOMIC_ALIGN(4) NexusAtomicBoolean {
  volatile uint32 storage;
} NexusAtomicBoolean;
typedef struct NexusAtomicPointer {
  void *volatile storage;
} NexusAtomicPointer;
```

uses a 32-bit word rather than boolean's byte-sized representation -- 32-bit atomics are universally well-supported; byte-sized ones are not.

### `NexusAtomicIntLarge`, `NexusAtomicUintLarge`

```c
typedef NexusAtomicInt64  NexusAtomicIntLarge;
typedef NexusAtomicUint64 NexusAtomicUintLarge;
```

### `nexus_threads_atomic_int32_load`

```c
static NEXUS_INLINE int32 nexus_threads_atomic_int32_load(NexusAtomicInt32 *atomic);
```

### `nexus_threads_atomic_int32_store`

```c
static NEXUS_INLINE void nexus_threads_atomic_int32_store(NexusAtomicInt32 *atomic, int32 value);
```

### `nexus_threads_atomic_int32_swap`

```c
static NEXUS_INLINE int32 nexus_threads_atomic_int32_swap(NexusAtomicInt32 *atomic, int32 value);
```

### `nexus_threads_atomic_int32_compare_exchange`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_int32_compare_exchange(NexusAtomicInt32 *atomic, int32 old_value, int32 new_value);
```

### `nexus_threads_atomic_int32_add`

```c
static NEXUS_INLINE int32 nexus_threads_atomic_int32_add(NexusAtomicInt32 *atomic, int32 delta);
```

### `nexus_threads_atomic_uint32_load`

```c
static NEXUS_INLINE uint32 nexus_threads_atomic_uint32_load(NexusAtomicUint32 *atomic);
```

### `nexus_threads_atomic_uint32_store`

```c
static NEXUS_INLINE void nexus_threads_atomic_uint32_store(NexusAtomicUint32 *atomic, uint32 value);
```

### `nexus_threads_atomic_uint32_swap`

```c
static NEXUS_INLINE uint32 nexus_threads_atomic_uint32_swap(NexusAtomicUint32 *atomic, uint32 value);
```

### `nexus_threads_atomic_uint32_compare_exchange`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_uint32_compare_exchange(NexusAtomicUint32 *atomic, uint32 old_value, uint32 new_value);
```

### `nexus_threads_atomic_uint32_add`

```c
static NEXUS_INLINE uint32 nexus_threads_atomic_uint32_add(NexusAtomicUint32 *atomic, uint32 delta);
```

### `nexus_threads_atomic_int64_load`

```c
static NEXUS_INLINE int64 nexus_threads_atomic_int64_load(NexusAtomicInt64 *atomic);
```

### `nexus_threads_atomic_int64_store`

```c
static NEXUS_INLINE void nexus_threads_atomic_int64_store(NexusAtomicInt64 *atomic, int64 value);
```

### `nexus_threads_atomic_int64_swap`

```c
static NEXUS_INLINE int64 nexus_threads_atomic_int64_swap(NexusAtomicInt64 *atomic, int64 value);
```

### `nexus_threads_atomic_int64_compare_exchange`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_int64_compare_exchange(NexusAtomicInt64 *atomic, int64 old_value, int64 new_value);
```

### `nexus_threads_atomic_int64_add`

```c
static NEXUS_INLINE int64 nexus_threads_atomic_int64_add(NexusAtomicInt64 *atomic, int64 delta);
```

### `nexus_threads_atomic_uint64_load`

```c
static NEXUS_INLINE uint64 nexus_threads_atomic_uint64_load(NexusAtomicUint64 *atomic);
```

### `nexus_threads_atomic_uint64_store`

```c
static NEXUS_INLINE void nexus_threads_atomic_uint64_store(NexusAtomicUint64 *atomic, uint64 value);
```

### `nexus_threads_atomic_uint64_swap`

```c
static NEXUS_INLINE uint64 nexus_threads_atomic_uint64_swap(NexusAtomicUint64 *atomic, uint64 value);
```

### `nexus_threads_atomic_uint64_compare_exchange`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_uint64_compare_exchange(NexusAtomicUint64 *atomic, uint64 old_value, uint64 new_value);
```

### `nexus_threads_atomic_uint64_add`

```c
static NEXUS_INLINE uint64 nexus_threads_atomic_uint64_add(NexusAtomicUint64 *atomic, uint64 delta);
```

### `nexus_threads_atomic_boolean_load`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_boolean_load(NexusAtomicBoolean *atomic);
```

### `nexus_threads_atomic_boolean_store`

```c
static NEXUS_INLINE void nexus_threads_atomic_boolean_store(NexusAtomicBoolean *atomic, boolean value);
```

### `nexus_threads_atomic_boolean_swap`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_boolean_swap(NexusAtomicBoolean *atomic, boolean value);
```

### `nexus_threads_atomic_boolean_compare_exchange`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_boolean_compare_exchange(NexusAtomicBoolean *atomic, boolean old_value, boolean new_value);
```

### `nexus_threads_atomic_pointer_load`

```c
static NEXUS_INLINE void *nexus_threads_atomic_pointer_load(NexusAtomicPointer *atomic);
```

### `nexus_threads_atomic_pointer_store`

```c
static NEXUS_INLINE void nexus_threads_atomic_pointer_store(NexusAtomicPointer *atomic, void *value);
```

### `nexus_threads_atomic_pointer_swap`

```c
static NEXUS_INLINE void *nexus_threads_atomic_pointer_swap(NexusAtomicPointer *atomic, void *value);
```

### `nexus_threads_atomic_pointer_compare_exchange`

```c
static NEXUS_INLINE boolean nexus_threads_atomic_pointer_compare_exchange(NexusAtomicPointer *atomic, void *old_value, void *new_value);
```

### `nexus_threads_processor_count_get`

```c
extern NEXUS_NODISCARD uint32 nexus_threads_processor_count_get(void);
```

the number of processors the system offers.

**Returns:** at least 1.

## THREAD POOL

### `NexusThreadsPool`

```c
typedef struct NexusThreadsPool NexusThreadsPool;
```

worker threads that run submitted jobs and parallel loops.

A thread waiting on a group or a loop runs only work of what it waits for, so
nested waiting from inside jobs cannot deadlock and never disturbs unrelated
work on the same thread.

**Thread-safety:**

submitting, waiting and loops may be called from any thread,
jobs included; destruction needs exclusive access.

### `NexusThreadsPoolGroup`

```c
typedef struct NexusThreadsPoolGroup {
  uint32 pending;
} NexusThreadsPoolGroup;
```

counts the unfinished jobs submitted to it; zero-initialize before use.

**Fields:**

- `pending` managed by the pool; read only after waiting

**Thread-safety:** use one group with one pool.

### `NexusThreadsPoolJobFunc`

```c
typedef void (*NexusThreadsPoolJobFunc)(void *user_data);
```

a job the pool runs once.

### `NexusThreadsPoolRangeFunc`

```c
typedef void (*NexusThreadsPoolRangeFunc)(uint_large begin, uint_large end, uint32 participant, void *user_data);
```

one chunk of a parallel loop over the indices begin up to end.

**Params:**

- `participant` below the pool's worker count plus 1, and unique among the
  threads running one loop at once, so it can index per-thread scratch memory

### `nexus_threads_pool_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_threads_pool_create(uint32 worker_count, NexusThreadsPool **out_pool);
```

starts a pool.

**Params:**

- `worker_count` threads to start; 0 starts one fewer than there are processors,
  and at least 1, since callers of loops and waits work too
- `out_pool` out; written only on success

**Ownership:** release with nexus_threads_pool_destroy.

**Errors:**

A NULL out_pool asserts. Returns an OS error when a thread or lock cannot be
created; nothing is left running.

### `nexus_threads_pool_destroy`

```c
extern void nexus_threads_pool_destroy(NexusThreadsPool *pool);
```

runs every submitted job, stops the workers and frees the pool.

**Errors:** a NULL pool asserts.

**Thread-safety:** no other call on the pool may run or follow.

### `nexus_threads_pool_worker_count_get`

```c
extern NEXUS_NODISCARD uint32 nexus_threads_pool_worker_count_get(const NexusThreadsPool *pool);
```

how many worker threads the pool runs.

**Errors:** a NULL pool asserts.

### `nexus_threads_pool_job_submit`

```c
extern void nexus_threads_pool_job_submit(NexusThreadsPool *pool, NexusThreadsPoolGroup *group, NexusThreadsPoolJobFunc function, void *user_data);
```

queues a job for the workers, in submission order.

**Params:**

- `group` optional; counts the job until it returns
- `user_data` borrowed until the job returns

**Errors:** a NULL pool or function asserts; Nexus allocation aborts on exhaustion.

### `nexus_threads_pool_group_wait`

```c
extern void nexus_threads_pool_group_wait(NexusThreadsPool *pool, NexusThreadsPoolGroup *group);
```

returns once every job counted by group has finished, running its queued
jobs on the calling thread meanwhile.

**Errors:** NULL arguments assert.

### `nexus_threads_pool_range_run`

```c
extern void nexus_threads_pool_range_run(NexusThreadsPool *pool, uint_large count, uint_large grain, NexusThreadsPoolRangeFunc function,
                                         void *user_data);
```

calls function over the indices 0 up to count, in chunks of at most grain,
on the calling thread and idle workers, and returns once all have finished.

**Params:**

- `pool` nullable: without one, every chunk runs on the calling thread

**Errors:**

a NULL function, or a grain of 0 with a nonzero count, asserts; Nexus
allocation aborts on exhaustion.

**Complexity:**

one queue operation per participating worker; chunks are claimed
without locks.

## PLATFORM DESCRIPTORS

### `nexus_platform_descriptor_wait_readable`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_wait_readable(int32 descriptor, int32 timeout_ms, boolean *out_readable);
```

waits until a native descriptor is readable, or a timeout passes.

For descriptors another library owns, such as a display connection; Nexus
sockets use nexus_network_wait. timeout_ms is -1 for an unlimited wait, 0 to
poll, positive for a relative timeout that signals do not restart. Hang-up
and error conditions also count as readable, so the owner's next read
reports them.

**Params:**

- `descriptor` borrowed open descriptor
- `out_readable` out; FALSE when the timeout passed first, and on failure

**Errors:**

A negative descriptor, NULL out_readable or timeout below -1 assert.
Returns an OS errno error if polling fails or the descriptor is not open.

**Thread-safety:** the descriptor must stay open for the call; shared errors.

### `nexus_platform_descriptor_wait_writable`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_wait_writable(int32 descriptor, int32 timeout_ms, boolean *out_writable);
```

waits until a native descriptor can be written to, as nexus_platform_descriptor_wait_readable waits to read.

a pipe that is writable takes PIPE_BUF bytes (4096 on Linux) without blocking, so a writer that must not
hang waits here and writes no more than that at a time. Hang-up and error conditions also count as writable, so
the next write reports them.

**Params:**

- `descriptor` borrowed open descriptor
- `out_writable` out; FALSE when the timeout passed first, and on failure

**Errors:** as nexus_platform_descriptor_wait_readable.

### `nexus_platform_descriptor_close`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_close(int32 descriptor);
```

closes a native descriptor the caller owns.

For descriptors another library hands over, such as a keymap file; a Nexus
handle closes through its own function. The descriptor is released even when
an error is returned, so never close it again.

**Params:**

- `descriptor` owned by the caller; invalid after the call

**Errors:** A negative descriptor asserts. Returns an OS errno error if closing fails.

**Thread-safety:** nobody else may use the descriptor; shared errors.

### `nexus_platform_descriptor_duplicate`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_duplicate(int32 descriptor, int32 *out_descriptor);
```

duplicates a native descriptor, not inherited by processes spawned later.

For handing a descriptor to a library that takes ownership of it, while the
original stays open.

**Params:**

- `descriptor` borrowed open descriptor
- `out_descriptor` out; owned by the caller on success, -1 on failure

**Errors:**

A negative descriptor or NULL out_descriptor assert.
Returns an OS errno error if the descriptor cannot be duplicated.

**Thread-safety:** the descriptor must stay open for the call; shared errors.

### `nexus_platform_descriptor_pipe_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_pipe_create(int32 *out_read, int32 *out_write);
```

makes a pipe: bytes written to one descriptor are read from the other. Neither is inherited by processes
spawned later.

for handing one end to another process or library, such as a clipboard transfer.

**Params:**

- `out_read` out; owned by the caller on success, -1 on failure
- `out_write` out; likewise

**Errors:** NULL outputs assert. Returns an OS errno error if no pipe can be made.

**Thread-safety:** shared errors.

### `nexus_platform_descriptor_read`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_read(int32 descriptor, byte *buffer, uint_large capacity, uint_large *out_taken,
                                                                  boolean *out_ended);
```

reads what a native descriptor holds, waiting for at least a byte unless it was opened not to block.

**Params:**

- `descriptor` borrowed open descriptor
- `buffer` room for capacity bytes
- `out_taken` out; how many bytes were read, 0 at the end and on failure
- `out_ended` out; TRUE when the writing end closed and nothing is left

**Errors:**

a negative descriptor, a NULL buffer or output, or a zero capacity assert. Returns an OS errno error if reading
fails. Interrupted reads restart.

**Thread-safety:** the descriptor must stay open for the call; shared errors.

### `nexus_platform_descriptor_write`

```c
extern NEXUS_NODISCARD NexusError *nexus_platform_descriptor_write(int32 descriptor, const byte *bytes, uint_large length, uint_large *out_given);
```

writes all of some bytes to a native descriptor, waiting as long as it takes.

a reader that has gone is an error, not a signal that ends the program.

**Params:**

- `descriptor` borrowed open descriptor
- `bytes` the bytes to write
- `length` their number
- `out_given` out; how many bytes were written, which is less than length only on failure

**Errors:**

a negative descriptor or NULL arguments assert. Returns an OS errno error, EPIPE once the reader is gone, if
writing fails.

**Thread-safety:** the descriptor must stay open for the call; shared errors.

### `NexusCpuFeature`

```c
typedef enum NexusCpuFeature {
  NCF_AVX2,
  NCF_FMA
} NexusCpuFeature;
```

processor features a library may choose a faster path for.

### `nexus_platform_cpu_has`

```c
extern NEXUS_NODISCARD boolean nexus_platform_cpu_has(NexusCpuFeature feature);
```

TRUE when this processor and operating system can run the feature's instructions.

always FALSE on architectures without the feature, so callers need no
architecture test of their own before asking.

**Errors:** none.

**Thread-safety:** safe from any thread.

**Complexity:** constant; the processor is examined once, before main.

### `NexusDenormalPolicy`

```c
typedef enum NexusDenormalPolicy {
  NDP_PRESERVE,
  NDP_GRADUAL,
  NDP_FLUSH
} NexusDenormalPolicy;
```

how a thread treats subnormal numbers, those below the smallest normal one.
NDP_PRESERVE  as the thread is already set; changes nothing
NDP_GRADUAL   IEEE 754 gradual underflow
NDP_FLUSH     subnormal results become zero and subnormal operands are read as zero

### `nexus_platform_denormal_policy_push`

```c
extern NEXUS_NODISCARD uint32 nexus_platform_denormal_policy_push(NexusDenormalPolicy policy);
```

apply a denormal policy to the calling thread until the matching pop.

no library changes this setting on its own; flushing is the
caller's choice. On x86 arithmetic on subnormals is many times slower than on
other values, which shows in loops whose values decay toward zero (recursive
filters, some iterative solvers). Flushing removes that cost and changes
results: two different normal numbers can then subtract to zero, and a
subnormal intermediate is lost even when the final result would be normal.
Pairs may nest. Does nothing where the processor has no such control.
Thread pool jobs and loops run under the setting of the thread that
submitted them.

**Returns:** the previous floating-point control word, for the matching pop.

**Errors:** none.

**Thread-safety:**

per thread. A thread created inside the pair starts with its
creator's setting.

### `nexus_platform_denormal_policy_pop`

```c
extern void nexus_platform_denormal_policy_pop(uint32 previous_control);
```

sets the calling thread's denormal setting to the one in a control word
that nexus_platform_denormal_policy_push returned; rounding mode and exception
flags stay as they are.

## NETWORK

### `NexusNetworkFamily`

```c
typedef enum NexusNetworkFamily {
  NNF_ANY,
  NNF_IPV4,
  NNF_IPV6
} NexusNetworkFamily;
```

Internet address families; NNF_ANY is only a resolver filter.

### `NexusNetworkProtocol`

```c
typedef enum NexusNetworkProtocol {
  NNP_TCP,
  NNP_UDP
} NexusNetworkProtocol;
```

transport selected at socket creation and address resolution.

### `NexusNetworkAddress`

```c
typedef struct NexusNetworkAddress {
  NexusNetworkFamily family;
  byte               bytes[16];
  uint16             port;
  uint32             scope_id;
} NexusNetworkAddress;
```

caller-owned Internet endpoint independent of native socket layouts.

bytes holds 4 IPv4 or 16 IPv6 bytes in network order; unused IPv4 bytes
are zero. port and scope_id are host-order integers. scope_id is zero
for IPv4; IPv6 interface indices are explicit, never parsed from a zone
suffix. No native headers or byte-order conversions are needed by clients.

**Ownership:** value type; no resources or borrowed storage.

### `NEXUS_NETWORK_ADDRESS_TEXT_CAPACITY`

```c
#define NEXUS_NETWORK_ADDRESS_TEXT_CAPACITY 46U
```

room for any numeric IPv4/IPv6 host text, including its terminator.

### `NEXUS_ERROR_NETWORK_FACILITY`, `NexusNetworkErrorCategory`, `NEXUS_NETWORK_ERROR_LIST`, `NexusNetworkError`

```c
#define NEXUS_ERROR_NETWORK_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('N', 'E', 'T', 'W')
typedef enum NexusNetworkErrorCategory {
  NNEC_ADDRESS,
  NNEC_RESOLUTION,
  NNEC_CAPACITY,
  NNEC_COUNT
} NexusNetworkErrorCategory;
#define NEXUS_NETWORK_ERROR_LIST(X, library, facility)                                                                                               \
  X(NEXUS_NETWORK_ERROR_INVALID_ADDRESS, NNEC_ADDRESS, 1, library, facility)                                                                         \
  X(NEXUS_NETWORK_ERROR_RESOLUTION_FAILED, NNEC_RESOLUTION, 1, library, facility)                                                                    \
  X(NEXUS_NETWORK_ERROR_RESOLUTION_TEMPORARY, NNEC_RESOLUTION, 2, library, facility)                                                                 \
  X(NEXUS_NETWORK_ERROR_NAME_NOT_FOUND, NNEC_RESOLUTION, 3, library, facility)                                                                       \
  X(NEXUS_NETWORK_ERROR_BUFFER_TOO_SMALL, NNEC_CAPACITY, 1, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusNetworkError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_NETWORK_FACILITY, NEXUS_NETWORK_ERROR_LIST)
```

synthetic network failures; real syscall errors retain OS errno codes.

### `nexus_network_address_parse`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_address_parse(const char *host, uint16 port, uint32 scope_id, NexusNetworkAddress *out_address);
```

parses a numeric host into an endpoint without DNS or allocation.

**Params:**

- `host` borrowed, terminated IPv4/IPv6 literal; no brackets, port, or zone
- `out_address` out; changes only on success

**Ownership:** borrows pointers for the call.

**Errors:**

NULL pointers assert. INVALID_ADDRESS for malformed text or an IPv4
address with nonzero scope_id. Linux backend; other platforms raise via
NEXUS_PLATFORM_UNSUPPORTED_RAISE, as do all non-inline network operations.

**Thread-safety:** subject to Nexus error-pool synchronization on failure.

### `nexus_network_address_format`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_address_format(const NexusNetworkAddress *address, char *out_host, uint_large capacity);
```

formats only the numeric host, without port, brackets, or IPv6 zone.

**Params:**

- `address` borrowed endpoint with concrete family
- `out_host` borrowed output; empty on failure
- `capacity` bytes available, including terminator; must be positive

**Ownership:** borrows pointers for the call.

**Errors:**

NULL pointers, invalid family, or zero capacity assert. Returns
BUFFER_TOO_SMALL for insufficient capacity; otherwise OS errno on failure.

**Thread-safety:** subject to Nexus error-pool synchronization on failure.

### `nexus_network_addresses_resolve`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_addresses_resolve(const char *host, uint16 port, NexusNetworkFamily family,
                                                                   NexusNetworkProtocol protocol, boolean passive, NexusNetworkAddress *out_addresses,
                                                                   uint32 capacity, uint32 *out_count);
```

resolves a host into caller-owned endpoints using the OS resolver.

Blocking operation; libc may allocate. No cache, service-name lookup, or
implicit connection attempt. NNF_ANY permits both families. A NULL host
selects wildcard addresses when passive is TRUE, loopback otherwise.
All results use port. Retry with larger storage after BUFFER_TOO_SMALL;
separate calls may observe different DNS results. No addresses are written
unless the entire result fits. Result order follows the OS resolver.

**Params:**

- `host` borrowed terminated hostname/literal, or NULL
- `out_addresses` borrowed output; may be NULL only for zero capacity
- `out_count` out; required count on success/BUFFER_TOO_SMALL, zero otherwise

**Ownership:** returned addresses are values; retains no pointers.

**Errors:**

invalid family/protocol, NULL out_count, or inconsistent output
pointer/capacity assert. Returns BUFFER_TOO_SMALL, NAME_NOT_FOUND,
RESOLUTION_TEMPORARY, RESOLUTION_FAILED, or OS errno for EAI_SYSTEM.

**Thread-safety:** caller synchronizes Nexus's shared error/memory machinery.

**Complexity:** O(number of results) space in libc; no Nexus allocation.

### `NexusNetworkSocket`

```c
typedef struct NexusNetworkSocket NexusNetworkSocket;
```

owned socket, closed with nexus_network_socket_close.

Linux backend. No hidden buffering, framing, event loop, thread, or retries
beyond interrupted I/O. All socket calls borrow their handle; no operation
retains caller buffers. I/O and waits allocate no Nexus memory on success.
Errors use Nexus's shared pool. Socket creation/accept and wait-set lifecycle
also use the shared memory tracker. These facilities require caller
synchronization as documented by the error and memory subsystems.

**Ownership:** unique owner; successful create/accept returns a new handle.

**Thread-safety:**

synchronize lifecycle, connect, mode/options changes, and
waits against close. Independent send and receive need no socket-local lock,
but shared Nexus diagnostics still require external synchronization.

**See:** adr/0010-low-level-internet-networking

### `NexusNetworkOutcome`

```c
typedef enum NexusNetworkOutcome {
  NNO_COMPLETE,
  NNO_WOULD_BLOCK,
  NNO_IN_PROGRESS,
  NNO_END_OF_STREAM,
  NNO_TRUNCATED
} NexusNetworkOutcome;
```

ordinary operation outcomes, independent of genuine failures.

**Values:**

- `NNO_COMPLETE` success, including zero-byte UDP messages and short TCP I/O
- `NNO_WOULD_BLOCK` retry after readiness; no data/connection transferred
- `NNO_IN_PROGRESS` connect started or remains pending
- `NNO_END_OF_STREAM` TCP peer has shut down its send side
- `NNO_TRUNCATED` one UDP datagram consumed; reported size exceeds capacity

### `nexus_network_socket_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_create(NexusNetworkFamily family, NexusNetworkProtocol protocol, boolean nonblocking,
                                                               NexusNetworkSocket **out_socket);
```

creates a close-on-exec TCP/UDP socket in the requested mode.

IPv6 sockets initially use IPV6_V6ONLY; change explicitly before
bind if dual-stack operation is wanted. No automatic bind or connect.

**Params:**

- `out_socket` out; NULL on failure

**Ownership:** caller closes the returned handle.

**Errors:**

invalid family/protocol or NULL output asserts; OS errno on failure.
Allocation follows Nexus memory's abort-on-exhaustion contract.

**Thread-safety:** caller synchronizes shared Nexus memory/error machinery.

### `nexus_network_socket_close`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_close(NexusNetworkSocket **socket);
```

closes once and consumes the handle even when close reports failure.

never retries close after EINTR; Linux has already released the
descriptor. Does not change SIGPIPE policy or wait for peer acknowledgement.

**Params:**

- `socket` borrowed handle slot; set to NULL on every return

**Ownership:** consumes \*socket; concurrent users must already be quiescent.

**Errors:** NULL slot/handle assert. OS errno on close failure.

**Thread-safety:** exclusive access to handle and shared Nexus memory/errors.

### `nexus_network_socket_nonblocking_set`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_nonblocking_set(NexusNetworkSocket *socket, boolean nonblocking);
```

changes blocking mode, preserving unrelated native descriptor flags.

**Ownership:** borrows socket for the call.

**Errors:** NULL socket asserts; OS errno on failure.

**Thread-safety:** exclusive mode/lifecycle access; shared error synchronization.

### `nexus_network_socket_bind`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_bind(NexusNetworkSocket *socket, const NexusNetworkAddress *address);
```

binds a socket to an explicit local endpoint; port zero is ephemeral.

**Ownership:** borrows socket and address for the call.

**Errors:** NULL pointers or family mismatch assert; OS errno on failure.

**Thread-safety:** exclusive configuration/lifecycle access; shared errors.

### `nexus_network_socket_listen`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_listen(NexusNetworkSocket *socket, int32 backlog);
```

enables TCP listening with the caller's positive backlog.

**Ownership:** borrows socket for the call.

**Errors:**

NULL socket, non-TCP protocol, or nonpositive backlog assert;
OS errno on failure.

**Thread-safety:** exclusive configuration/lifecycle access; shared errors.

### `nexus_network_socket_accept`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_accept(NexusNetworkSocket *listener, boolean nonblocking, NexusNetworkSocket **out_socket,
                                                               NexusNetworkAddress *out_peer, NexusNetworkOutcome *out_outcome);
```

accepts one TCP peer into a close-on-exec socket of explicit mode.

**Params:**

- `out_socket` out; NULL unless an acceptance completes
- `out_peer` optional borrowed output; changes only on completed acceptance
- `out_outcome` out; COMPLETE or WOULD_BLOCK on success, COMPLETE on error

**Ownership:** caller closes the new socket; all pointer inputs are borrowed.

**Errors:**

NULL listener/out_socket/out_outcome or non-TCP listener assert;
OS errno on failure. Allocation follows Nexus memory's exhaustion contract.

**Thread-safety:** synchronize lifecycle and shared memory/errors.

### `nexus_network_socket_connect`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_connect(NexusNetworkSocket *socket, const NexusNetworkAddress *address,
                                                                NexusNetworkOutcome *out_outcome);
```

initiates TCP connection or sets a UDP socket's default peer.

COMPLETE means connected. IN_PROGRESS requires connect_finish after a
readable/writable/error/hangup notification. Do not call connect again
while pending. A failed TCP connection must be closed, not reused.
An interrupted TCP connect remains IN_PROGRESS, even on a blocking socket.

**Params:**

- `out_outcome` out; COMPLETE or IN_PROGRESS; COMPLETE on error

**Ownership:** borrows socket, address, and output for the call.

**Errors:**

NULL pointers, family mismatch, or already pending connect assert;
OS errno on failure.

**Thread-safety:** exclusive connect/lifecycle access; shared errors.

### `nexus_network_socket_connect_finish`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_connect_finish(NexusNetworkSocket *socket, NexusNetworkOutcome *out_outcome);
```

checks pending connection readiness and its SO_ERROR result.

never blocks. Early calls return IN_PROGRESS. A ready socket's
SO_ERROR is consumed once; COMPLETE means the connection succeeded.

**Params:**

- `out_outcome` out; COMPLETE or IN_PROGRESS; COMPLETE on error

**Ownership:** borrows socket and output for the call.

**Errors:** NULL pointers or no pending connect assert; OS errno on failure.

**Thread-safety:** exclusive connect/lifecycle access; shared errors.

### `nexus_network_socket_local_address_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_local_address_get(NexusNetworkSocket *socket, NexusNetworkAddress *out_address);
```

queries the current local endpoint, including assigned ephemeral port.

**Params:**

- `out_address` borrowed output; changes only on success

**Ownership:** borrows socket and output for the call.

**Errors:** NULL pointers assert; OS errno on failure.

**Thread-safety:** synchronize lifecycle and shared errors.

### `nexus_network_socket_peer_address_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_peer_address_get(NexusNetworkSocket *socket, NexusNetworkAddress *out_address);
```

queries a connected socket's remote endpoint.

**Params:**

- `out_address` borrowed output; changes only on success

**Ownership:** borrows socket and output for the call.

**Errors:** NULL pointers assert; OS errno on failure, including no connected peer.

**Thread-safety:** synchronize connect/lifecycle and shared errors.

### `nexus_network_socket_send`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_send(NexusNetworkSocket *socket, const void *bytes, uint_large size, uint_large *out_size,
                                                             NexusNetworkOutcome *out_outcome);
```

sends once to a connected TCP/UDP socket, suppressing SIGPIPE locally.

TCP may send fewer bytes than requested. No send-all loop or
allocation. A zero-size request completes; UDP transmits an empty datagram.

**Params:**

- `bytes` borrowed input; NULL allowed only for zero size
- `out_size` borrowed output; transferred bytes, zero on error/WOULD_BLOCK
- `out_outcome` borrowed output; COMPLETE or WOULD_BLOCK, COMPLETE on error

**Ownership:** borrows socket and all pointers for the call.

**Errors:**

NULL socket/outputs, invalid input pointer, or size beyond the native
signed I/O limit assert. OS errno on failure.

**Thread-safety:** synchronize lifecycle and shared errors.

### `nexus_network_socket_receive`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_receive(NexusNetworkSocket *socket, void *bytes, uint_large capacity, uint_large *out_size,
                                                                NexusNetworkOutcome *out_outcome);
```

receives once from TCP or UDP, discarding UDP sender information.

TCP reports short reads or END_OF_STREAM. UDP consumes exactly one message,
reports empty datagrams as COMPLETE and oversized ones as TRUNCATED.
out_size is the full UDP message size, even if only capacity bytes fit.

**Params:**

- `bytes` borrowed output; non-NULL with positive capacity
- `out_size` borrowed output; received/full message size, zero on error/would-block
- `out_outcome` borrowed output; COMPLETE/WOULD_BLOCK/END_OF_STREAM/TRUNCATED;
  COMPLETE on error

**Ownership:** borrows socket and all pointers for the call.

**Errors:**

NULL pointers, zero capacity, or capacity beyond the native signed I/O
limit assert. OS errno on failure; discard output bytes after failure.

**Thread-safety:** synchronize lifecycle and shared errors.

### `nexus_network_socket_send_to`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_send_to(NexusNetworkSocket *socket, const NexusNetworkAddress *address, const void *bytes,
                                                                uint_large size, uint_large *out_size, NexusNetworkOutcome *out_outcome);
```

sends one UDP datagram to an explicit destination, including empty ones.

**Params:**

- `bytes` borrowed input; NULL allowed only for zero size
- `out_size` borrowed output; sent bytes, zero on error/WOULD_BLOCK
- `out_outcome` borrowed output; COMPLETE/WOULD_BLOCK, COMPLETE on error

**Ownership:** borrows socket, address, and all buffers for the call.

**Errors:**

NULL socket/address/outputs, non-UDP socket, family mismatch, invalid
input pointer, or size beyond the native signed I/O limit assert.
OS errno on failure; datagrams are never split into separate sends.

**Thread-safety:** synchronize lifecycle and shared errors.

### `nexus_network_socket_receive_from`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_receive_from(NexusNetworkSocket *socket, void *bytes, uint_large capacity,
                                                                     NexusNetworkAddress *out_sender, uint_large *out_size,
                                                                     NexusNetworkOutcome *out_outcome);
```

consumes one UDP datagram, returning its full size and optional sender.

same truncation/empty-message semantics as socket_receive.

**Params:**

- `bytes` borrowed output; non-NULL with positive capacity
- `out_sender` optional borrowed output; changes only after a received message
- `out_size` borrowed output; full datagram size, zero on error/WOULD_BLOCK
- `out_outcome` borrowed output; COMPLETE/WOULD_BLOCK/TRUNCATED; COMPLETE on error

**Ownership:** borrows socket and all pointers for the call.

**Errors:**

NULL socket/bytes/size/outcome, non-UDP socket, zero capacity, or
capacity beyond the native signed I/O limit assert. OS errno on failure;
discard buffer bytes after failure.

**Thread-safety:** synchronize lifecycle and shared errors.

### `NexusNetworkShutdown`

```c
typedef enum NexusNetworkShutdown {
  NNS_RECEIVE,
  NNS_SEND,
  NNS_BOTH
} NexusNetworkShutdown;
```

socket directions that an explicit shutdown operation disables.

### `nexus_network_socket_shutdown`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_shutdown(NexusNetworkSocket *socket, NexusNetworkShutdown direction);
```

shuts down selected directions without closing the owned socket.

**Ownership:** borrows socket for the call.

**Errors:** NULL socket or invalid direction assert; OS errno on failure.

**Thread-safety:** synchronize shutdown/lifecycle and shared errors.

### `NexusNetworkSocketOption`

```c
typedef enum NexusNetworkSocketOption {
  NNSO_REUSE_ADDRESS,
  NNSO_REUSE_PORT,
  NNSO_KEEP_ALIVE,
  NNSO_TCP_NO_DELAY,
  NNSO_IPV6_ONLY,
  NNSO_BROADCAST,
  NNSO_RECEIVE_BUFFER_SIZE,
  NNSO_SEND_BUFFER_SIZE
} NexusNetworkSocketOption;
```

integer socket options, independent of native constants.

**Values:**

- `NNSO_*_BUFFER_SIZE` positive byte counts; Linux getters include kernel overhead
- `NNSO_TCP_NO_DELAY` TCP only
- `NNSO_IPV6_ONLY` IPv6 only; set before binding
- Remaining options are booleans, set with exactly 0 or 1.

### `nexus_network_socket_option_set`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_option_set(NexusNetworkSocket *socket, NexusNetworkSocketOption option, int32 value);
```

sets a boolean or byte-count socket option before its next use.

**Ownership:** borrows socket for the call.

**Errors:**

NULL socket, invalid option/value, TCP-only option on UDP, or IPv6-only
option on IPv4 assert. OS errno on failure.

**Thread-safety:** exclusive configuration/lifecycle access; shared errors.

### `nexus_network_socket_option_get`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_socket_option_get(NexusNetworkSocket *socket, NexusNetworkSocketOption option, int32 *out_value);
```

reads a current socket option as a boolean or byte count.

**Params:**

- `out_value` borrowed output; changes only on success

**Ownership:** borrows socket and output for the call.

**Errors:**

NULL pointers, invalid option, TCP-only option on UDP, or IPv6-only
option on IPv4 assert. OS errno on failure.

**Thread-safety:** synchronize configuration/lifecycle and shared errors.

### `NexusNetworkWaitSet`

```c
typedef struct NexusNetworkWaitSet NexusNetworkWaitSet;
```

reusable native readiness storage allocated once for a fixed capacity.

readiness is a hint, not a reservation; use nonblocking sockets
after waiting. Each wait scans its supplied entries; no event loop or retained
socket registrations. timeout_ms uses a monotonic deadline across EINTR.

**Ownership:** caller destroys the set; it never owns sockets or entry storage.

**Thread-safety:**

one waiter per set; callers synchronize shared memory/errors.
Only nexus_network_wait_set_wake may be called from another thread.

### `NNE_READABLE`

```c
typedef enum NexusNetworkEvent {
  NNE_READABLE = 1,
  NNE_WRITABLE = 2,
  NNE_ERROR    = 4,
  NNE_HANGUP   = 8,
  NNE_INVALID  = 16
} NexusNetworkEvent;
```

socket readiness flags; ERROR/HANGUP/INVALID are output-only.

HANGUP can coexist with READABLE while TCP data remains buffered.

### `NexusNetworkWaitEntry`

```c
typedef struct NexusNetworkWaitEntry {
  NexusNetworkSocket *socket;
  uint32              events;
  uint32              ready_events;
  int32               descriptor;
} NexusNetworkWaitEntry;
```

one borrowed socket, or native descriptor, and its requested/returned readiness bitmasks.

**Fields:**

- `socket` always set it; NULL: descriptor is waited on instead
- `descriptor` read only when socket is NULL: an open native descriptor, such as a
  pipe end or what nexus_process_stdout_fd_get gives

**Ownership:** caller owns the entry; what it names must stay open throughout the wait.

### `nexus_network_wait_set_create`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_wait_set_create(uint32 capacity, NexusNetworkWaitSet **out_set);
```

allocates readiness scratch space for capacity entries.

**Params:**

- `out_set` out; NULL on failure

**Ownership:** release with nexus_network_wait_set_destroy.

**Errors:**

zero capacity, allocation-size overflow or a NULL out_set assert. Allocation
follows Nexus memory's abort-on-exhaustion contract. Returns the OS error when it
refuses the descriptor nexus_network_wait_set_wake signals through.

**Thread-safety:** caller synchronizes shared memory machinery.

**Complexity:** O(capacity) storage, allocated only here.

### `nexus_network_wait_set_destroy`

```c
extern void nexus_network_wait_set_destroy(NexusNetworkWaitSet **set);
```

releases readiness storage and nulls the owner's handle slot.

**Ownership:** consumes \*set; borrows slot.

**Errors:** NULL slot/handle assert.

**Thread-safety:** exclusive access, including no active wait; shared memory.

### `nexus_network_wait`

```c
extern NEXUS_NODISCARD NexusError *nexus_network_wait(NexusNetworkWaitSet *set, NexusNetworkWaitEntry *entries, uint32 count, int32 timeout_ms,
                                                      uint32 *out_ready_count);
```

waits for readiness on at most the set's configured capacity.

timeout_ms is -1 for unlimited wait, 0 for polling, positive for a relative
timeout. Signals do not restart that timeout. Zero entries are allowed.
nexus_network_wait_set_wake ends the wait early.
All ready_events and out_ready_count are cleared before waiting, including
on failure. Error/hangup/invalid are returned even if not requested.

**Params:**

- `entries` borrowed mutable array; NULL only when count is zero
- `out_ready_count` borrowed output; number of entries with any ready event

**Ownership:** borrows set, entries, their sockets, and output for the call.

**Errors:**

NULL set/output, invalid entries, excessive count, invalid input
event bits, or timeout below -1 assert, as does an unexpected failure to
clear a wake. OS errno on poll/clock failure.

**Thread-safety:**

exclusive set access; sockets must not be closed during wait;
shared error synchronization on failure.

**Complexity:** O(count) time per scan, O(1) extra space; no Nexus allocation.

### `nexus_network_wait_set_wake`

```c
extern void nexus_network_wait_set_wake(NexusNetworkWaitSet *set);
```

makes the current or next nexus_network_wait on set return at once.

wakes made before a wait ends merge into one. The ended wait
succeeds and still reports any ready entries; the wake is not counted in
out_ready_count and uses none of the set's capacity.

**Ownership:** borrows set for the call.

**Errors:** NULL set asserts, as does an unexpected OS failure to signal.

**Thread-safety:**

callable from any thread, including during a wait; the set
must not be destroyed before the call returns.

### `nexus_network_wait_set_woken_take`

```c
extern boolean nexus_network_wait_set_woken_take(NexusNetworkWaitSet *set);
```

reports whether a wake has ended a wait on set, and clears that state.

a wake made before a wait is reported once that wait has ended;
until then it stays pending and this returns FALSE. The state persists over
later waits until taken.

**Returns:** TRUE when a wake ended a wait since the last take.

**Ownership:** borrows set for the call.

**Errors:** NULL set asserts.

**Thread-safety:** exclusive set access, as for nexus_network_wait.

## VERSION

### `NEXUS_VERSION_PACK`

```c
#define NEXUS_VERSION_PACK(variant, major, minor, patch) ...
```

### `NexusSemanticVersion`

NexusSemanticVersion stores packed variant/major/minor/patch fields in a uint64.

```c
typedef uint64 NexusSemanticVersion;
```

### `nexus_version_pack`

nexus_version_pack packs variant/major/minor/patch into a semantic version.

```c
static NEXUS_INLINE NexusSemanticVersion nexus_version_pack(uint16 variant, uint16 major, uint16 minor, uint16 patch);
```

### `nexus_version_unpack`

nexus_version_unpack unpacks a semantic version into its component fields.

```c
static NEXUS_INLINE void nexus_version_unpack(NexusSemanticVersion version, uint16 *out_variant, uint16 *out_major, uint16 *out_minor,
                                              uint16 *out_patch);
```

### `nexus_version_format`

nexus_version_format writes a semantic version as "major.minor.patch (variant=variant)".

```c
static NEXUS_INLINE void nexus_version_format(NexusSemanticVersion version, char *out_buffer, uint_large out_buffer_size);
```

## SIGNATURES

### `NEXUS_ERROR_SIGNATURE_FACILITY`, `NEXUS_SIGNATURE_ERROR_LIST`, `NexusSignatureError`

```c
#define NEXUS_ERROR_SIGNATURE_FACILITY NEXUS_PROGRAM_ERROR_FACILITY_IDENTIFIER_CREATE('S', 'I', 'G', 'N')
#define NEXUS_SIGNATURE_ERROR_LIST(X, library, facility)                                                                                             \
  X(NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, 0U, 1U, library, facility)                                                                                 \
  X(NEXUS_SIGNATURE_ERROR_INPUT_TOO_LARGE, 0U, 2U, library, facility)
NEXUS_ERROR_FACILITY_DEFINE(NexusSignatureError, NEXUS_ERROR_LIBRARY_IDENTIFIER, NEXUS_ERROR_SIGNATURE_FACILITY, NEXUS_SIGNATURE_ERROR_LIST)
```

### `NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE`, `NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE`, `NEXUS_SIGNATURE_ED25519_SIZE`

```c
#define NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE 32U /* RFC 8032 seed, not a 64-byte expanded key. */
#define NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE  32U
#define NEXUS_SIGNATURE_ED25519_SIZE             64U
```

### `nexus_memory_bytes_clear_secure`

```c
extern void nexus_memory_bytes_clear_secure(void *data, uint_large size);
```

securely erase caller-owned secret storage; not optimized away.

does not erase other copies, registers, swap or crash dumps.

**Errors:** NULL with nonzero size or a size not representable as size_t asserts.

### `nexus_signature_ed25519_keypair_generate`

```c
extern NEXUS_NODISCARD NexusError *nexus_signature_ed25519_keypair_generate(byte out_private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE],
                                                                            byte out_public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE]);
```

generate a fresh Ed25519 seed and its corresponding raw public key.

**Ownership:** caller owns both fixed-width, nonoverlapping output buffers.

**Errors:** NULL outputs assert; on error both outputs are unchanged.

**Thread-safety:** follows Nexus entropy/error-pool synchronization contracts.

### `nexus_signature_ed25519_public_key_get`

Summary: derive the raw public key from a 32-byte seed; output unchanged on error.

```c
extern NEXUS_NODISCARD NexusError *nexus_signature_ed25519_public_key_get(const byte private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE],
                                                                          byte       out_public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE]);
```

### `nexus_signature_ed25519_sign`

```c
extern NEXUS_NODISCARD NexusError *nexus_signature_ed25519_sign(const byte private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE], const void *data,
                                                                uint_large size, byte out_signature[NEXUS_SIGNATURE_ED25519_SIZE]);
```

sign a complete message using pure Ed25519 (not Ed25519ph).

**Params:**

data may be NULL only if size is zero; output is 64 writable bytes.

**Ownership:** inputs are borrowed; all input/output buffers must be disjoint.

**Errors:** invalid pointers assert; output unchanged on error.

### `nexus_signature_ed25519_verify`

```c
extern NEXUS_NODISCARD NexusError *nexus_signature_ed25519_verify(const byte public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE], const void *data,
                                                                  uint_large size, const byte signature[NEXUS_SIGNATURE_ED25519_SIZE],
                                                                  boolean *out_valid);
```

verify pure Ed25519; mismatch is not a backend error.

**Returns:**

success with \*out_valid TRUE only on successful verification.
\*out_valid is FALSE on mismatch or error. Never use a key as a trust anchor
merely because a signature under that key verifies.

**Params:**

data may be NULL only for zero bytes; key/signature are fixed-width.

**Errors:** invalid pointers assert; backend errors are returned.

"""Generate tests/int128_vectors.h, the reference vectors for nexus_int128_*.

Every expected value comes from Python's arbitrary-precision integers, never from the
C implementation, so the test checks the C code against an independent computation.

Run:  python3 -I libs/nexus/tests/int128_vectors.py > libs/nexus/tests/int128_vectors.h

The output is deterministic: it uses only random.Random.getrandbits with a fixed seed.
"""

import random

MINIMUM = -(1 << 127)
MAXIMUM = (1 << 127) - 1
WORD = (1 << 64) - 1
SEED = 0x4E3132385F54

OPERATIONS = [
    "ADD",
    "SUBTRACT",
    "MULTIPLY",
    "DIVIDE",
    "MODULO",
    "DIVIDE_MODULO",
    "NEGATE",
    "SHIFT_LEFT",
    "SHIFT_RIGHT",
    "AND",
    "OR",
    "XOR",
    "COMPARE",
    "TO_INT64",
    "TO_UINT64",
]

# Operand pairs for the binary operations; every pair is exercised.
BOUNDARIES = [0, 1, -1, 1 << 63, -(1 << 63), (1 << 64) - 1, 1 << 64, -(1 << 64), 10**30, MAXIMUM, MINIMUM]

# Single operands for the unary operations, the conversions and the text round trips.
EXTRA = BOUNDARIES + [10, (1 << 63) - 1]

SHIFTS = [0, 1, 63, 64, 65, 127, 128]

# Products that straddle 2^127 and 2^128: a carry out of bit 127 can wrap into a small-looking result, and a negative
# product may exceed 2^127 with a nonzero low word. Each pair is also multiplied with every sign combination.
EDGE_MULTIPLY_FACTORS = [
    (3 << 63, (1 << 64) - 1),
    ((1 << 64) + 1, 1 << 63),
    ((1 << 65) - 1, (1 << 64) - 1),
    ((1 << 64) + (1 << 62), (1 << 64) - 3),
    (1 << 64, (1 << 63) - 1),
    (1 << 64, 1 << 63),
    ((1 << 63) + 5, (1 << 64) + 7),
]
EDGE_MULTIPLY_PAIRS = [
    (sign_left * left, sign_right * right) for left, right in EDGE_MULTIPLY_FACTORS for sign_left in (1, -1) for sign_right in (1, -1)
]

rng = random.Random(SEED)


def words(value):
    return value & WORD, (value >> 64) & WORD


def in_range(value):
    return MINIMUM <= value <= MAXIMUM


def truncated_divide(left, right):
    quotient = abs(left) // abs(right)
    if (left < 0) != (right < 0):
        quotient = -quotient
    return quotient, left - quotient * right


def random_value():
    bits = rng.getrandbits(8) % 128
    magnitude = rng.getrandbits(bits) if bits > 0 else 0
    return -magnitude if rng.getrandbits(1) else magnitude


def dense_value(low_bits, high_bits):
    """A value whose magnitude has exactly low_bits to high_bits bits, so products and quotients straddle the word and range edges."""
    bits = low_bits + rng.getrandbits(8) % (high_bits - low_bits + 1)
    magnitude = (1 << (bits - 1)) | rng.getrandbits(bits - 1)
    return -magnitude if rng.getrandbits(1) else magnitude


def fixed(value):
    return value if in_range(value) else 0


vectors = []


def emit(operation, ok, left, right, shift, result, other):
    left_lo, left_hi = words(left)
    right_lo, right_hi = words(right)
    result_lo, result_hi = words(result)
    other_lo, other_hi = words(other)
    vectors.append(
        "  { INT128_OPERATION_%s, %du, %s, 0x%016xULL, 0x%016xULL, 0x%016xULL, 0x%016xULL, 0x%016xULL, 0x%016xULL, 0x%016xULL, 0x%016xULL },"
        % (operation, shift, "TRUE" if ok else "FALSE", left_lo, left_hi, right_lo, right_hi, result_lo, result_hi, other_lo, other_hi)
    )


def binary_pairs(random_count):
    pairs = [(left, right) for left in BOUNDARIES for right in BOUNDARIES]
    pairs += [(random_value(), random_value()) for _ in range(random_count)]
    return pairs


for left, right in binary_pairs(20):
    result = left + right
    emit("ADD", in_range(result), left, right, 0, fixed(result), 0)

for left, right in binary_pairs(20):
    result = left - right
    emit("SUBTRACT", in_range(result), left, right, 0, fixed(result), 0)

multiply_pairs = binary_pairs(20) + EDGE_MULTIPLY_PAIRS
multiply_pairs += [(dense_value(58, 70), dense_value(58, 70)) for _ in range(40)]
multiply_pairs += [(dense_value(63, 66), dense_value(63, 66)) for _ in range(40)]

for left, right in multiply_pairs:
    result = left * right
    emit("MULTIPLY", in_range(result), left, right, 0, fixed(result), 0)

# Pairs where the divisor needs more than 64 bits take the long-division path; the dividend is 100 to 127 bits.
dense_division_pairs = [(dense_value(100, 127), dense_value(60, 70)) for _ in range(40)]

for left, right in binary_pairs(20) + dense_division_pairs:
    if right == 0:
        emit("DIVIDE", False, left, right, 0, 0, 0)
    else:
        quotient, _ = truncated_divide(left, right)
        emit("DIVIDE", in_range(quotient), left, right, 0, fixed(quotient), 0)

for left, right in binary_pairs(20) + dense_division_pairs:
    if right == 0:
        emit("MODULO", False, left, right, 0, 0, 0)
    else:
        _, remainder = truncated_divide(left, right)
        emit("MODULO", True, left, right, 0, remainder, 0)

for left, right in binary_pairs(20) + dense_division_pairs:
    if right == 0:
        emit("DIVIDE_MODULO", False, left, right, 0, 0, 0)
    else:
        quotient, remainder = truncated_divide(left, right)
        emit("DIVIDE_MODULO", in_range(quotient), left, right, 0, fixed(quotient), remainder if in_range(quotient) else 0)

for value in EXTRA + [random_value() for _ in range(10)]:
    emit("NEGATE", in_range(-value), value, 0, 0, fixed(-value), 0)

for value in EXTRA + [random_value() for _ in range(5)]:
    for shift in SHIFTS:
        result = value << shift if shift < 128 else 0
        emit("SHIFT_LEFT", shift < 128 and in_range(result), value, 0, shift, fixed(result), 0)

for value in EXTRA + [random_value() for _ in range(5)]:
    for shift in SHIFTS:
        result = value >> shift if shift < 128 else 0
        emit("SHIFT_RIGHT", shift < 128, value, 0, shift, result, 0)

for operation, function in (("AND", lambda a, b: a & b), ("OR", lambda a, b: a | b), ("XOR", lambda a, b: a ^ b)):
    for left, right in [(random_value(), random_value()) for _ in range(20)] + [(a, b) for a in EXTRA[:6] for b in EXTRA[6:10]]:
        emit(operation, True, left, right, 0, function(left, right), 0)

for left, right in binary_pairs(10):
    ordering = (left > right) - (left < right)
    emit("COMPARE", True, left, right, 0, ordering + 1, 0)

for value in EXTRA + [random_value() for _ in range(10)] + [-(1 << 63) - 1]:
    fits = -(1 << 63) <= value < (1 << 63)
    emit("TO_INT64", fits, value, 0, 0, value & WORD if fits else 0, 0)
    fits = 0 <= value <= WORD
    emit("TO_UINT64", fits, value, 0, 0, value if fits else 0, 0)


def literal(text):
    out = []
    for byte in text.encode("utf-8"):
        if 32 <= byte < 127 and chr(byte) not in '"\\':
            out.append(chr(byte))
        else:
            out.append("\\%03o" % byte)
    return '"' + "".join(out) + '"'


def hexadecimal(value):
    return ("-" if value < 0 else "") + format(abs(value), "x")


parse_vectors = []


def parse_emit(text, base, value):
    low, high = words(value if value is not None else 0)
    parse_vectors.append(
        "  { %s, %du, %s, 0x%016xULL, 0x%016xULL }," % (literal(text), base, "TRUE" if value is not None else "FALSE", low, high)
    )


samples = EXTRA + [random_value() for _ in range(30)]
for value in samples:
    parse_emit(str(value), 10, value)
    parse_emit(hexadecimal(value), 16, value)
    parse_emit(hexadecimal(value).upper(), 16, value)
    if value >= 0:
        parse_emit("+" + str(value), 10, value)
        parse_emit("00000" + str(value), 10, value)
        parse_emit("+" + hexadecimal(value), 16, value)

parse_emit("-0", 10, 0)
parse_emit("0" * 300 + "1", 10, 1)
parse_emit("-0" + "0" * 300 + format(5, "x"), 16, -5)

for text in ["", "-", "+", "--1", "+-1", "1-", " 1", "1 ", "1_0", "0x10", "12a", "1.0", "1e3", "\u0663", "-\n1"]:
    parse_emit(text, 10, None)

for text in ["", "-", "+", "0x10", "g", "1g", "ff ", "f f", "-+f", "\u0663"]:
    parse_emit(text, 16, None)

parse_emit(str(MAXIMUM + 1), 10, None)
parse_emit(str(MINIMUM - 1), 10, None)
parse_emit(str(1 << 128), 10, None)
parse_emit("1" + "0" * 100, 10, None)
parse_emit("-" + "9" * 60, 10, None)
parse_emit(hexadecimal(MAXIMUM + 1), 16, None)
parse_emit(hexadecimal(MINIMUM - 1), 16, None)
parse_emit(hexadecimal((1 << 128) - 1), 16, None)
parse_emit(hexadecimal(1 << 128), 16, None)
parse_emit("1" + "0" * 40, 16, None)

write_vectors = []
for value in samples:
    low, high = words(value)
    write_vectors.append("  { 0x%016xULL, 0x%016xULL, %s, %s }," % (low, high, literal(str(value)), literal(hexadecimal(value))))

print("/* Generated by int128_vectors.py from Python integers; do not edit. */")
print("")
print("typedef struct Int128Vector {")
print("  uint32  operation;")
print("  uint32  shift;")
print("  boolean ok;")
print("  uint64  left_lo;")
print("  uint64  left_hi;")
print("  uint64  right_lo;")
print("  uint64  right_hi;")
print("  uint64  result_lo;")
print("  uint64  result_hi;")
print("  uint64  other_lo;")
print("  uint64  other_hi;")
print("} Int128Vector;")
print("")
for index, name in enumerate(OPERATIONS):
    print("#define INT128_OPERATION_%s %du" % (name, index))
print("")
print("/* COMPARE stores 0, 1 or 2 in result_lo for less, equal or greater. DIVIDE_MODULO stores the remainder in other. */")
print("static const Int128Vector int128_vectors[] = {")
print("\n".join(vectors))
print("};")
print("")
print("typedef struct Int128ParseVector {")
print("  const char *text;")
print("  uint32      base;")
print("  boolean     ok;")
print("  uint64      lo;")
print("  uint64      hi;")
print("} Int128ParseVector;")
print("")
print("static const Int128ParseVector int128_parse_vectors[] = {")
print("\n".join(parse_vectors))
print("};")
print("")
print("typedef struct Int128WriteVector {")
print("  uint64      lo;")
print("  uint64      hi;")
print("  const char *decimal;")
print("  const char *hexadecimal;")
print("} Int128WriteVector;")
print("")
print("static const Int128WriteVector int128_write_vectors[] = {")
print("\n".join(write_vectors))
print("};")

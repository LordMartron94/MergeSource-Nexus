#include "../nexus.h"

#define N_INT128_SIGN_BIT ((uint64)1U << 63U)

/* Negate a two's complement word pair in place; the minimum value maps to itself. */
static void n_int128_negate_words(uint64 *lo, uint64 *hi) {
  *lo = ~*lo + 1U;
  *hi = ~*hi + ((*lo == 0U) ? 1U : 0U);
}

/* ---------------------------------------------------------------------------- */
/* CONSTRUCTION AND CONVERSION                                                  */
/* ---------------------------------------------------------------------------- */

NexusInt128 nexus_int128_make(uint64 lo, uint64 hi) {
  NexusInt128 value;

  value.lo = lo;
  value.hi = hi;

  return value;
}

NexusInt128 nexus_int128_from_int64(int64 value) {
  NexusInt128 result;

  result.lo = (uint64)value;
  result.hi = (value < 0) ? UINT64_MAX_VAL : 0U;

  return result;
}

NexusInt128 nexus_int128_from_uint64(uint64 value) {
  NexusInt128 result;

  result.lo = value;
  result.hi = 0U;

  return result;
}

boolean nexus_int128_to_int64(NexusInt128 value, int64 *out_value) {
  NEXUS_PROGRAM_PRECONDITION(out_value != NULL, "int128: out_value must not be NULL");

  if (value.hi == 0U && value.lo < N_INT128_SIGN_BIT) {
    *out_value = (int64)value.lo;

    return TRUE;
  }

  if (value.hi == UINT64_MAX_VAL && value.lo >= N_INT128_SIGN_BIT) {
    /* ~lo is at most 2^63 - 1 here, so the negation below cannot overflow. */
    *out_value = -(int64)(~value.lo) - 1;

    return TRUE;
  }

  return FALSE;
}

boolean nexus_int128_to_uint64(NexusInt128 value, uint64 *out_value) {
  NEXUS_PROGRAM_PRECONDITION(out_value != NULL, "int128: out_value must not be NULL");

  if (value.hi != 0U) {
    return FALSE;
  }

  *out_value = value.lo;

  return TRUE;
}

/* ---------------------------------------------------------------------------- */
/* ARITHMETIC                                                                   */
/* ---------------------------------------------------------------------------- */

boolean nexus_int128_add(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result) {
  NexusInt128 result;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  result.lo = left.lo + right.lo;
  result.hi = left.hi + right.hi + ((result.lo < left.lo) ? 1U : 0U);

  /* Two operands of one sign producing the other sign is the only way to leave the range. */
  if (((left.hi ^ result.hi) & (right.hi ^ result.hi) & N_INT128_SIGN_BIT) != 0U) {
    return FALSE;
  }

  *out_result = result;

  return TRUE;
}

boolean nexus_int128_subtract(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result) {
  NexusInt128 result;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  result.lo = left.lo - right.lo;
  result.hi = left.hi - right.hi - ((left.lo < right.lo) ? 1U : 0U);

  /* Operands of opposite sign producing a result whose sign differs from the minuend. */
  if (((left.hi ^ right.hi) & (left.hi ^ result.hi) & N_INT128_SIGN_BIT) != 0U) {
    return FALSE;
  }

  *out_result = result;

  return TRUE;
}

boolean nexus_int128_negate(NexusInt128 value, NexusInt128 *out_result) {
  NexusInt128 result;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  if (value.hi == N_INT128_SIGN_BIT && value.lo == 0U) {
    return FALSE;
  }

  result = value;
  n_int128_negate_words(&result.lo, &result.hi);
  *out_result = result;

  return TRUE;
}

boolean nexus_int128_multiply(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result) {
  NexusInt128 result;
  uint64      left_lo;
  uint64      left_hi;
  uint64      right_lo;
  uint64      right_hi;
  uint64      product_high;
  uint64      cross_a_low;
  uint64      cross_a_high;
  uint64      cross_b_low;
  uint64      cross_b_high;
  boolean     negative;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  negative = ((left.hi ^ right.hi) & N_INT128_SIGN_BIT) != 0U;
  left_lo  = left.lo;
  left_hi  = left.hi;
  right_lo = right.lo;
  right_hi = right.hi;

  if ((left_hi & N_INT128_SIGN_BIT) != 0U) {
    n_int128_negate_words(&left_lo, &left_hi);
  }

  if ((right_hi & N_INT128_SIGN_BIT) != 0U) {
    n_int128_negate_words(&right_lo, &right_hi);
  }

  /* Two magnitudes of 2^64 or more multiply to 2^128 or more. */
  if (left_hi != 0U && right_hi != 0U) {
    return FALSE;
  }

  result.lo   = nexus_uint128_word_multiply(left_lo, right_lo, &product_high);
  cross_a_low = nexus_uint128_word_multiply(left_lo, right_hi, &cross_a_high);
  cross_b_low = nexus_uint128_word_multiply(left_hi, right_lo, &cross_b_high);

  /* A cross product lands 64 bits up, so any bit above its low word leaves 128 bits. At most one cross product is nonzero. */
  if ((cross_a_high | cross_b_high) != 0U) {
    return FALSE;
  }

  cross_a_low += cross_b_low;
  product_high += cross_a_low;

  if (product_high < cross_a_low) {
    return FALSE;
  }

  result.hi = product_high;

  /* The magnitude may reach 2^127 only for a negative result. */
  if (negative) {
    if (result.hi > N_INT128_SIGN_BIT || (result.hi == N_INT128_SIGN_BIT && result.lo != 0U)) {
      return FALSE;
    }

    n_int128_negate_words(&result.lo, &result.hi);
  } else if (result.hi >= N_INT128_SIGN_BIT) {
    return FALSE;
  }

  *out_result = result;

  return TRUE;
}

boolean nexus_int128_divide_modulo(NexusInt128 left, NexusInt128 right, NexusInt128 *out_quotient, NexusInt128 *out_remainder) {
  NexusInt128 quotient;
  NexusInt128 remainder;
  uint64      dividend_lo;
  uint64      dividend_hi;
  uint64      divisor_lo;
  uint64      divisor_hi;
  uint64      partial;
  uint32      bit;
  boolean     dividend_negative;
  boolean     quotient_negative;

  NEXUS_PROGRAM_PRECONDITION(out_quotient != NULL && out_remainder != NULL, "int128: the output parameters must not be NULL");

  dividend_negative = (left.hi & N_INT128_SIGN_BIT) != 0U;
  quotient_negative = dividend_negative != ((right.hi & N_INT128_SIGN_BIT) != 0U);
  dividend_lo       = left.lo;
  dividend_hi       = left.hi;
  divisor_lo        = right.lo;
  divisor_hi        = right.hi;

  if (dividend_negative) {
    n_int128_negate_words(&dividend_lo, &dividend_hi);
  }

  if ((divisor_hi & N_INT128_SIGN_BIT) != 0U) {
    n_int128_negate_words(&divisor_lo, &divisor_hi);
  }

  if (divisor_lo == 0U && divisor_hi == 0U) {
    return FALSE;
  }

  if (divisor_hi == 0U) {
    /* Divide the high word first; its remainder is below the divisor, which keeps the second quotient in one word. */
    quotient.hi  = dividend_hi / divisor_lo;
    partial      = dividend_hi % divisor_lo;
    quotient.lo  = nexus_uint128_word_divide(partial, dividend_lo, divisor_lo, &remainder.lo);
    remainder.hi = 0U;
  } else {
    /* The divisor needs more than 64 bits, so the quotient fits one word. The high dividend word is already below the divisor and is
       the first partial remainder; the low word's bits then enter one at a time. The partial remainder stays below the divisor,
       at most 2^127, so shifting it left never loses a bit. */
    quotient.hi  = 0U;
    quotient.lo  = 0U;
    remainder.lo = dividend_hi;
    remainder.hi = 0U;

    for (bit = 64U; bit > 0U; bit--) {
      remainder.hi = (remainder.hi << 1U) | (remainder.lo >> 63U);
      remainder.lo = (remainder.lo << 1U) | ((dividend_lo >> (bit - 1U)) & 1U);
      quotient.lo <<= 1U;

      if (remainder.hi > divisor_hi || (remainder.hi == divisor_hi && remainder.lo >= divisor_lo)) {
        remainder.hi = remainder.hi - divisor_hi - ((remainder.lo < divisor_lo) ? 1U : 0U);
        remainder.lo = remainder.lo - divisor_lo;
        quotient.lo |= 1U;
      }
    }
  }

  /* Only -2^127 / -1 reaches 2^127, which a positive quotient cannot hold. */
  if (!quotient_negative && (quotient.hi & N_INT128_SIGN_BIT) != 0U) {
    return FALSE;
  }

  if (quotient_negative) {
    n_int128_negate_words(&quotient.lo, &quotient.hi);
  }

  if (dividend_negative) {
    n_int128_negate_words(&remainder.lo, &remainder.hi);
  }

  *out_quotient  = quotient;
  *out_remainder = remainder;

  return TRUE;
}

boolean nexus_int128_divide(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result) {
  NexusInt128 remainder;

  return nexus_int128_divide_modulo(left, right, out_result, &remainder);
}

boolean nexus_int128_modulo(NexusInt128 left, NexusInt128 right, NexusInt128 *out_result) {
  NexusInt128 quotient;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  /* Any value modulo -1 is exactly zero, including -2^127 whose quotient would not fit. */
  if (right.lo == UINT64_MAX_VAL && right.hi == UINT64_MAX_VAL) {
    *out_result = nexus_int128_make(0U, 0U);

    return TRUE;
  }

  return nexus_int128_divide_modulo(left, right, &quotient, out_result);
}

/* ---------------------------------------------------------------------------- */
/* SHIFTS AND BITWISE OPERATIONS                                                */
/* ---------------------------------------------------------------------------- */

boolean nexus_int128_shift_right(NexusInt128 value, uint32 shift, NexusInt128 *out_result) {
  NexusInt128 result;
  uint64      sign_fill;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  if (shift >= 128U) {
    return FALSE;
  }

  /* The sign is shifted in by hand: right-shifting a negative signed integer is implementation-defined in C. */
  sign_fill = ((value.hi & N_INT128_SIGN_BIT) != 0U) ? UINT64_MAX_VAL : 0U;

  if (shift == 0U) {
    result = value;
  } else if (shift < 64U) {
    result.lo = (value.lo >> shift) | (value.hi << (64U - shift));
    result.hi = (value.hi >> shift) | (sign_fill << (64U - shift));
  } else if (shift == 64U) {
    result.lo = value.hi;
    result.hi = sign_fill;
  } else {
    result.lo = (value.hi >> (shift - 64U)) | (sign_fill << (128U - shift));
    result.hi = sign_fill;
  }

  *out_result = result;

  return TRUE;
}

boolean nexus_int128_shift_left(NexusInt128 value, uint32 shift, NexusInt128 *out_result) {
  NexusInt128 result;
  NexusInt128 restored;

  NEXUS_PROGRAM_PRECONDITION(out_result != NULL, "int128: out_result must not be NULL");

  if (shift >= 128U) {
    return FALSE;
  }

  if (shift == 0U) {
    result = value;
  } else if (shift < 64U) {
    result.hi = (value.hi << shift) | (value.lo >> (64U - shift));
    result.lo = value.lo << shift;
  } else if (shift == 64U) {
    result.hi = value.lo;
    result.lo = 0U;
  } else {
    result.hi = value.lo << (shift - 64U);
    result.lo = 0U;
  }

  /* The shifted value wrapped exactly when shifting it back does not recover the operand. */
  if (!nexus_int128_shift_right(result, shift, &restored) || restored.lo != value.lo || restored.hi != value.hi) {
    return FALSE;
  }

  *out_result = result;

  return TRUE;
}

NexusInt128 nexus_int128_and(NexusInt128 left, NexusInt128 right) {
  NexusInt128 result;

  result.lo = left.lo & right.lo;
  result.hi = left.hi & right.hi;

  return result;
}

NexusInt128 nexus_int128_or(NexusInt128 left, NexusInt128 right) {
  NexusInt128 result;

  result.lo = left.lo | right.lo;
  result.hi = left.hi | right.hi;

  return result;
}

NexusInt128 nexus_int128_xor(NexusInt128 left, NexusInt128 right) {
  NexusInt128 result;

  result.lo = left.lo ^ right.lo;
  result.hi = left.hi ^ right.hi;

  return result;
}

int32 nexus_int128_compare(NexusInt128 left, NexusInt128 right) {
  if (((left.hi ^ right.hi) & N_INT128_SIGN_BIT) != 0U) {
    return ((left.hi & N_INT128_SIGN_BIT) != 0U) ? -1 : 1;
  }

  /* With equal signs the unsigned order of the words is the signed order. */
  if (left.hi != right.hi) {
    return (left.hi < right.hi) ? -1 : 1;
  }

  if (left.lo != right.lo) {
    return (left.lo < right.lo) ? -1 : 1;
  }

  return 0;
}

/* ---------------------------------------------------------------------------- */
/* TEXT                                                                         */
/* ---------------------------------------------------------------------------- */

boolean nexus_int128_parse(const char *text, uint_large length, uint32 base, NexusInt128 *out_value) {
  NexusInt128 value;
  uint_large  index;
  uint64      digit;
  uint64      carry;
  uint64      overflow;
  boolean     negative;

  NEXUS_PROGRAM_PRECONDITION(text != NULL || length == 0U, "int128: text must not be NULL when length is nonzero");
  NEXUS_PROGRAM_PRECONDITION(out_value != NULL, "int128: out_value must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(base == 10U || base == 16U, "int128: base must be 10 or 16");

  index    = 0U;
  negative = FALSE;

  if (length > 0U && (text[0] == '-' || text[0] == '+')) {
    negative = (text[0] == '-');
    index    = 1U;
  }

  if (index == length) {
    return FALSE;
  }

  value.lo = 0U;
  value.hi = 0U;

  for (; index < length; index++) {
    if (text[index] >= '0' && text[index] <= '9') {
      digit = (uint64)(text[index] - '0');
    } else if (base == 16U && text[index] >= 'a' && text[index] <= 'f') {
      digit = (uint64)(text[index] - 'a') + 10U;
    } else if (base == 16U && text[index] >= 'A' && text[index] <= 'F') {
      digit = (uint64)(text[index] - 'A') + 10U;
    } else {
      return FALSE;
    }

    /* value = value * base + digit over 128 bits, failing on any carry out of the top. */
    value.lo = nexus_uint128_word_multiply(value.lo, base, &carry);
    value.hi = nexus_uint128_word_multiply(value.hi, base, &overflow);

    if (overflow != 0U) {
      return FALSE;
    }

    value.hi += carry;

    if (value.hi < carry) {
      return FALSE;
    }

    value.lo += digit;

    if (value.lo < digit) {
      value.hi += 1U;

      if (value.hi == 0U) {
        return FALSE;
      }
    }
  }

  if (negative) {
    if (value.hi > N_INT128_SIGN_BIT || (value.hi == N_INT128_SIGN_BIT && value.lo != 0U)) {
      return FALSE;
    }

    n_int128_negate_words(&value.lo, &value.hi);
  } else if (value.hi >= N_INT128_SIGN_BIT) {
    return FALSE;
  }

  *out_value = value;

  return TRUE;
}

boolean nexus_int128_write(NexusInt128 value, uint32 base, char *out_text, uint_large capacity, uint_large *out_length) {
  char       digits[NEXUS_INT128_TEXT_CAPACITY];
  uint_large position;
  uint_large length;
  uint_large index;
  uint64     magnitude_lo;
  uint64     magnitude_hi;
  uint64     partial;
  uint64     digit;
  boolean    negative;

  NEXUS_PROGRAM_PRECONDITION(out_text != NULL, "int128: out_text must not be NULL");
  NEXUS_PROGRAM_PRECONDITION(base == 10U || base == 16U, "int128: base must be 10 or 16");

  negative     = (value.hi & N_INT128_SIGN_BIT) != 0U;
  magnitude_lo = value.lo;
  magnitude_hi = value.hi;
  position     = NEXUS_INT128_TEXT_CAPACITY;

  if (negative) {
    n_int128_negate_words(&magnitude_lo, &magnitude_hi);
  }

  /* Digits come least significant first, so the text is built backwards; zero still emits one digit. */
  do {
    if (base == 10U) {
      partial      = magnitude_hi % 10U;
      magnitude_hi = magnitude_hi / 10U;
      magnitude_lo = nexus_uint128_word_divide(partial, magnitude_lo, 10U, &digit);
    } else {
      digit        = magnitude_lo & 15U;
      magnitude_lo = (magnitude_lo >> 4U) | (magnitude_hi << 60U);
      magnitude_hi = magnitude_hi >> 4U;
    }

    position--;
    digits[position] = "0123456789abcdef"[digit];
  } while (magnitude_lo != 0U || magnitude_hi != 0U);

  if (negative) {
    position--;
    digits[position] = '-';
  }

  length = NEXUS_INT128_TEXT_CAPACITY - position;

  if (capacity <= length) {
    return FALSE;
  }

  for (index = 0U; index < length; index++) {
    out_text[index] = digits[position + index];
  }

  out_text[length] = '\0';

  if (out_length != NULL) {
    *out_length = length;
  }

  return TRUE;
}

#include "../nexus.h"

#include <xxhash.h>

#define N_HASH_FNV1A32_OFFSET_BASIS 2166136261U
#define N_HASH_FNV1A32_PRIME        16777619U

#define N_HASH_FNV1A64_OFFSET_BASIS 14695981039346656037ULL
#define N_HASH_FNV1A64_PRIME        1099511628211ULL

static uint64 n_hash_rotate_left64(uint64 value, uint32 shift) {
  return (value << shift) | (value >> (64U - shift));
}

static uint64 n_hash_uint64_little_endian_read(const byte *bytes) {
  uint64 value;
  uint32 index;

  value = 0;
  for (index = 0; index < 8U; index++) {
    value |= (uint64)bytes[index] << (index * 8U);
  }
  return value;
}

uint32 nexus_hash_fnv1a32_begin(void) {
  return N_HASH_FNV1A32_OFFSET_BASIS;
}

uint32 nexus_hash_fnv1a32_update(uint32 hash, const void *data, uint_large byte_count) {
  const byte *bytes;
  uint_large  index;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_fnv1a32_update: data is NULL for nonzero byte_count");

  bytes = (const byte *)data;
  for (index = 0; index < byte_count; index++) {
    hash ^= (uint32)bytes[index];
    hash *= N_HASH_FNV1A32_PRIME;
  }
  return hash;
}

uint32 nexus_hash_fnv1a32(const void *data, uint_large byte_count) {
  return nexus_hash_fnv1a32_update(nexus_hash_fnv1a32_begin(), data, byte_count);
}

uint64 nexus_hash_fnv1a64_begin(void) {
  return N_HASH_FNV1A64_OFFSET_BASIS;
}

uint64 nexus_hash_fnv1a64_update(uint64 hash, const void *data, uint_large byte_count) {
  const byte *bytes;
  uint_large  index;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_fnv1a64_update: data is NULL for nonzero byte_count");

  bytes = (const byte *)data;
  for (index = 0; index < byte_count; index++) {
    hash ^= (uint64)bytes[index];
    hash *= N_HASH_FNV1A64_PRIME;
  }
  return hash;
}

uint64 nexus_hash_fnv1a64(const void *data, uint_large byte_count) {
  return nexus_hash_fnv1a64_update(nexus_hash_fnv1a64_begin(), data, byte_count);
}

uint128 nexus_hash_fnv1a128_begin(void) {
  return nexus_uint128_make(0x62b821756295c58dULL, 0x6c62272e07bb0142ULL);
}

uint128 nexus_hash_fnv1a128_update(uint128 hash, const void *data, uint_large byte_count) {
  const byte *bytes;
  uint128     prime;
  uint_large  index;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_fnv1a128_update: data is NULL for nonzero byte_count");

  bytes = (const byte *)data;
  prime = nexus_uint128_make(0x13bULL, 0x0000000001000000ULL);

  for (index = 0; index < byte_count; index++) {
    hash.lo ^= (uint64)bytes[index];
    hash = nexus_uint128_mul(hash, prime);
  }
  return hash;
}

uint128 nexus_hash_fnv1a128(const void *data, uint_large byte_count) {
  return nexus_hash_fnv1a128_update(nexus_hash_fnv1a128_begin(), data, byte_count);
}

#define N_HASH_SIP_ROUND()                                                                                                                           \
  do {                                                                                                                                               \
    v0 += v1;                                                                                                                                        \
    v1 = n_hash_rotate_left64(v1, 13U);                                                                                                              \
    v1 ^= v0;                                                                                                                                        \
    v0 = n_hash_rotate_left64(v0, 32U);                                                                                                              \
    v2 += v3;                                                                                                                                        \
    v3 = n_hash_rotate_left64(v3, 16U);                                                                                                              \
    v3 ^= v2;                                                                                                                                        \
    v0 += v3;                                                                                                                                        \
    v3 = n_hash_rotate_left64(v3, 21U);                                                                                                              \
    v3 ^= v0;                                                                                                                                        \
    v2 += v1;                                                                                                                                        \
    v1 = n_hash_rotate_left64(v1, 17U);                                                                                                              \
    v1 ^= v2;                                                                                                                                        \
    v2 = n_hash_rotate_left64(v2, 32U);                                                                                                              \
  } while (0)

uint64 nexus_hash_siphash24(const void *data, uint_large byte_count, uint128 key) {
  const byte *bytes;
  uint_large  offset;
  uint64      final_block;
  uint64      message;
  uint64      v0; /* NOLINT(readability-identifier-length) */
  uint64      v1; /* NOLINT(readability-identifier-length) */
  uint64      v2; /* NOLINT(readability-identifier-length) */
  uint64      v3; /* NOLINT(readability-identifier-length) */

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_siphash24: data is NULL for nonzero byte_count");

  bytes = (const byte *)data;
  v0    = 0x736f6d6570736575ULL ^ key.lo;
  v1    = 0x646f72616e646f6dULL ^ key.hi;
  v2    = 0x6c7967656e657261ULL ^ key.lo;
  v3    = 0x7465646279746573ULL ^ key.hi;

  offset = 0;
  while (byte_count - offset >= 8U) {
    message = n_hash_uint64_little_endian_read(bytes + offset);
    v3 ^= message;
    N_HASH_SIP_ROUND();
    N_HASH_SIP_ROUND();
    v0 ^= message;
    offset += 8U;
  }

  final_block = (uint64)byte_count << 56U;
  switch (byte_count - offset) {
  case 7:
    final_block |= (uint64)bytes[offset + 6U] << 48U;
  case 6: /* fall through */
    final_block |= (uint64)bytes[offset + 5U] << 40U;
  case 5: /* fall through */
    final_block |= (uint64)bytes[offset + 4U] << 32U;
  case 4: /* fall through */
    final_block |= (uint64)bytes[offset + 3U] << 24U;
  case 3: /* fall through */
    final_block |= (uint64)bytes[offset + 2U] << 16U;
  case 2: /* fall through */
    final_block |= (uint64)bytes[offset + 1U] << 8U;
  case 1: /* fall through */
    final_block |= (uint64)bytes[offset];
  default:
    break;
  }

  v3 ^= final_block;
  N_HASH_SIP_ROUND();
  N_HASH_SIP_ROUND();
  v0 ^= final_block;
  v2 ^= 0xffU;
  N_HASH_SIP_ROUND();
  N_HASH_SIP_ROUND();
  N_HASH_SIP_ROUND();
  N_HASH_SIP_ROUND();

  return v0 ^ v1 ^ v2 ^ v3;
}

#undef N_HASH_SIP_ROUND

uint64 nexus_hash_xxh3_64(const void *data, uint_large byte_count) {
  static const byte empty = 0;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_xxh3_64: data is NULL for nonzero byte_count");
  return (uint64)XXH3_64bits(data != NULL ? data : &empty, (size_t)byte_count);
}

uint64 nexus_hash_xxh3_64_seeded(const void *data, uint_large byte_count, uint64 seed) {
  static const byte empty = 0;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_xxh3_64_seeded: data is NULL for nonzero byte_count");
  return (uint64)XXH3_64bits_withSeed(data != NULL ? data : &empty, (size_t)byte_count, (XXH64_hash_t)seed);
}

uint128 nexus_hash_xxh3_128(const void *data, uint_large byte_count) {
  static const byte empty = 0;
  XXH128_hash_t     hash;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_xxh3_128: data is NULL for nonzero byte_count");

  hash = XXH3_128bits(data != NULL ? data : &empty, (size_t)byte_count);
  return nexus_uint128_make((uint64)hash.low64, (uint64)hash.high64);
}

uint128 nexus_hash_xxh3_128_seeded(const void *data, uint_large byte_count, uint64 seed) {
  static const byte empty = 0;
  XXH128_hash_t     hash;

  NEXUS_PROGRAM_PRECONDITION(data != NULL || byte_count == 0, "hash_xxh3_128_seeded: data is NULL for nonzero byte_count");

  hash = XXH3_128bits_withSeed(data != NULL ? data : &empty, (size_t)byte_count, (XXH64_hash_t)seed);
  return nexus_uint128_make((uint64)hash.low64, (uint64)hash.high64);
}

#include <openssl/crypto.h>
#include <openssl/evp.h>

#ifndef NEXUS_HASH_ENABLE_BLAKE3
#  define NEXUS_HASH_ENABLE_BLAKE3 1
#endif
#ifndef NEXUS_HASH_ENABLE_ARGON2ID
#  define NEXUS_HASH_ENABLE_ARGON2ID 1
#endif

#if NEXUS_HASH_ENABLE_BLAKE3
#  include <blake3.h>
#endif
#if NEXUS_HASH_ENABLE_ARGON2ID
#  include <argon2.h>
#endif

struct NexusHashContext {
  NexusHashAlgorithm algorithm;
  boolean            active;
  uint64             byte_count;
  EVP_MD_CTX        *evp;
#if NEXUS_HASH_ENABLE_BLAKE3
  blake3_hasher blake3;
#endif
};

static const byte n_hash_empty = 0;

static boolean n_hash_size_fits(uint_large size) {
  return (uint_large)(size_t)size == size;
}

static boolean n_hash_count_within(uint_large size, uint64 limit) {
  return (uint64)size <= limit;
}

static const EVP_MD *n_hash_evp_digest_get(NexusHashAlgorithm algorithm) {
  switch (algorithm) {
  case NHA_SHA256:
    return EVP_sha256();
  case NHA_SHA512:
    return EVP_sha512();
  case NHA_BLAKE2B512:
    return EVP_blake2b512();
  case NHA_BLAKE2S256:
    return EVP_blake2s256();
  default:
    return NULL;
  }
}

uint32 nexus_hash_digest_size_get(NexusHashAlgorithm algorithm) {
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(algorithm >= NHA_SHA256 && algorithm < NHA_COUNT, "Unknown hash algorithm");

  switch (algorithm) {
  case NHA_SHA256:
    return NEXUS_HASH_SHA256_SIZE;
  case NHA_SHA512:
    return NEXUS_HASH_SHA512_SIZE;
  case NHA_BLAKE2B512:
    return NEXUS_HASH_BLAKE2B512_SIZE;
  case NHA_BLAKE2S256:
    return NEXUS_HASH_BLAKE2S256_SIZE;
  case NHA_BLAKE3:
    return NEXUS_HASH_BLAKE3_SIZE;
  default:
    return 0;
  }
}

void nexus_hash_context_destroy(NexusHashContext *context) {
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(context != NULL, "NULL hash context");
  EVP_MD_CTX_free(context->evp);
  OPENSSL_cleanse(context, NEXUS_SIZEOF(*context));
  nexus_memory_deallocate(context);
}

NexusError *nexus_hash_context_create(NexusHashAlgorithm algorithm, NexusHashContext **out_context) {
  NexusHashContext *context;
  const EVP_MD     *digest;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_context != NULL, "NULL context output");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(algorithm >= NHA_SHA256 && algorithm < NHA_COUNT, "Unknown hash algorithm");
  *out_context = NULL;
#if !NEXUS_HASH_ENABLE_BLAKE3
  if (algorithm == NHA_BLAKE3)

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED, "BLAKE3 disabled at build time");
#endif
  context             = (NexusHashContext *)nexus_memory_allocate(NEXUS_SIZEOF(*context));
  context->evp        = NULL;
  context->byte_count = 0;
  context->algorithm  = algorithm;
#if NEXUS_HASH_ENABLE_BLAKE3
  if (algorithm == NHA_BLAKE3) {
    blake3_hasher_init(&context->blake3);
  } else
#endif
  {
    digest       = n_hash_evp_digest_get(algorithm);
    context->evp = EVP_MD_CTX_new();

    if (digest == NULL || context->evp == NULL || EVP_DigestInit_ex(context->evp, digest, NULL) != 1) {
      nexus_hash_context_destroy(context);

      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED, "Digest initialization failed (algorithm %d)", (int)algorithm);
    }
  }

  context->active = TRUE;
  *out_context    = context;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_hash_context_update(NexusHashContext *context, const void *data, uint_large byte_count) {
  uint64 limit;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(context != NULL && context->active, "Inactive or NULL hash context");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(data != NULL || byte_count == 0, "NULL nonempty hash input");
  /* SHA-256 encodes a 64-bit bit count. The other algorithms are capped by our
     uint64 byte counter, even when their standards permit larger messages. */
  limit = context->algorithm == NHA_SHA256 ? UINT64_MAX_VAL / 8U : UINT64_MAX_VAL;

  if (!n_hash_size_fits(byte_count) || (uint64)byte_count > limit - context->byte_count) {
    context->active = FALSE;

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE, "Hash input exceeds byte limit");
  }

  if (byte_count == 0)

    return NEXUS_PROGRAM_ERROR_SUCCESS();
#if NEXUS_HASH_ENABLE_BLAKE3
  if (context->algorithm == NHA_BLAKE3) {
    blake3_hasher_update(&context->blake3, data, (size_t)byte_count);
  } else
#endif
      if (EVP_DigestUpdate(context->evp, data, (size_t)byte_count) != 1) {
    context->active = FALSE;

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED, "Digest update failed");
  }

  context->byte_count += (uint64)byte_count;

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_hash_context_finalize(NexusHashContext *context, byte *out_digest, uint_large capacity) {
  byte         digest[NEXUS_HASH_DIGEST_SIZE_MAX];
  uint32       size;
  unsigned int written;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(context != NULL && context->active, "Inactive or NULL hash context");
  size = nexus_hash_digest_size_get(context->algorithm);
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_digest != NULL && capacity >= size, "Invalid digest output buffer");
  context->active = FALSE;

#if NEXUS_HASH_ENABLE_BLAKE3
  if (context->algorithm == NHA_BLAKE3) {
    blake3_hasher_finalize(&context->blake3, digest, size);
  } else
#endif
  {
    written = 0;

    if (EVP_DigestFinal_ex(context->evp, digest, &written) != 1 || written != size) {
      OPENSSL_cleanse(digest, NEXUS_SIZEOF(digest));

      return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED, "Digest finalization failed");
    }
  }

  nexus_memory_bytes_copy_untraced(digest, out_digest, size);
  OPENSSL_cleanse(digest, NEXUS_SIZEOF(digest));

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_hash_digest(NexusHashAlgorithm algorithm, const void *data, uint_large byte_count, byte *out_digest, uint_large capacity) {
  NexusHashContext *context;
  NexusError       *error;
  uint32            size;

  size = nexus_hash_digest_size_get(algorithm);
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(data != NULL || byte_count == 0, "NULL nonempty hash input");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_digest != NULL && capacity >= size, "Invalid digest output buffer");
  error = nexus_hash_context_create(algorithm, &context);

  if (error->code != NEXUS_PROGRAM_ERROR_SUCCESS()->code)

    return error;
  error = nexus_hash_context_update(context, data, byte_count);

  if (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code)
    error = nexus_hash_context_finalize(context, out_digest, capacity);
  nexus_hash_context_destroy(context);

  return error;
}

NexusError *nexus_hash_sha256(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_SHA256_SIZE]) {
  return nexus_hash_digest(NHA_SHA256, data, byte_count, out_digest, NEXUS_HASH_SHA256_SIZE);
}

NexusError *nexus_hash_sha512(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_SHA512_SIZE]) {
  return nexus_hash_digest(NHA_SHA512, data, byte_count, out_digest, NEXUS_HASH_SHA512_SIZE);
}

NexusError *nexus_hash_blake2b512(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_BLAKE2B512_SIZE]) {
  return nexus_hash_digest(NHA_BLAKE2B512, data, byte_count, out_digest, NEXUS_HASH_BLAKE2B512_SIZE);
}

NexusError *nexus_hash_blake2s256(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_BLAKE2S256_SIZE]) {
  return nexus_hash_digest(NHA_BLAKE2S256, data, byte_count, out_digest, NEXUS_HASH_BLAKE2S256_SIZE);
}

NexusError *nexus_hash_blake3(const void *data, uint_large byte_count, byte out_digest[NEXUS_HASH_BLAKE3_SIZE]) {
  return nexus_hash_digest(NHA_BLAKE3, data, byte_count, out_digest, NEXUS_HASH_BLAKE3_SIZE);
}

static NexusError *n_hash_hmac(const char *algorithm, uint32 size, const void *key, uint_large key_size, const void *data, uint_large byte_count,
                               byte *out_tag) {
  byte   tag[NEXUS_HASH_DIGEST_SIZE_MAX];
  size_t written;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(key != NULL || key_size == 0, "NULL nonempty HMAC key");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(data != NULL || byte_count == 0, "NULL nonempty HMAC input");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_tag != NULL, "NULL HMAC output");

  if (!n_hash_size_fits(key_size) || !n_hash_size_fits(byte_count) || !n_hash_count_within(key_size, UINT64_MAX_VAL / 8U) ||
      !n_hash_count_within(byte_count, (UINT64_MAX_VAL / 8U) - 128U))

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE, "HMAC input exceeds byte limit");
  written = 0;

  if (EVP_Q_mac(NULL, "HMAC", NULL, algorithm, NULL, key_size == 0 ? &n_hash_empty : key, (size_t)key_size,
                byte_count == 0 ? &n_hash_empty : (const byte *)data, (size_t)byte_count, tag, NEXUS_SIZEOF(tag), &written) == NULL ||
      written != size) {
    OPENSSL_cleanse(tag, NEXUS_SIZEOF(tag));

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED, "HMAC failed (%s)", algorithm);
  }

  nexus_memory_bytes_copy_untraced(tag, out_tag, size);
  OPENSSL_cleanse(tag, NEXUS_SIZEOF(tag));

  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_hash_hmac_sha256(const void *key, uint_large key_size, const void *data, uint_large byte_count,
                                   byte out_tag[NEXUS_HASH_SHA256_SIZE]) {
  return n_hash_hmac("SHA256", NEXUS_HASH_SHA256_SIZE, key, key_size, data, byte_count, out_tag);
}

NexusError *nexus_hash_hmac_sha512(const void *key, uint_large key_size, const void *data, uint_large byte_count,
                                   byte out_tag[NEXUS_HASH_SHA512_SIZE]) {
  return n_hash_hmac("SHA512", NEXUS_HASH_SHA512_SIZE, key, key_size, data, byte_count, out_tag);
}

boolean nexus_hash_equal_constant_time(const void *left, const void *right, uint_large byte_count) {
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(byte_count == 0 || (left != NULL && right != NULL), "NULL nonempty comparison input");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(n_hash_size_fits(byte_count), "Comparison size exceeds size_t");

  if (byte_count == 0)

    return TRUE;

  return CRYPTO_memcmp(left, right, (size_t)byte_count) == 0 ? TRUE : FALSE;
}

NexusHashArgon2idConfiguration nexus_hash_argon2id_configuration_default(void) {
  NexusHashArgon2idConfiguration configuration;

  configuration.memory_kib  = 65536U;
  configuration.iterations  = 3U;
  configuration.parallelism = 4U;

  return configuration;
}

NexusError *nexus_hash_argon2id(const void *password, uint_large password_size, const byte salt[NEXUS_HASH_ARGON2ID_SALT_SIZE],
                                const NexusHashArgon2idConfiguration *configuration, byte out_digest[NEXUS_HASH_ARGON2ID_SIZE]) {
#if NEXUS_HASH_ENABLE_ARGON2ID
  byte   digest[NEXUS_HASH_ARGON2ID_SIZE];
  int    result;
  uint64 maximum_memory_kib;
#endif
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(configuration != NULL && salt != NULL && out_digest != NULL, "NULL Argon2id argument");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(password != NULL || password_size == 0, "NULL nonempty password");

  if (!n_hash_size_fits(password_size) || !n_hash_count_within(password_size, UINT32_MAX_VAL))

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_INPUT_TOO_LARGE, "Argon2id password exceeds byte limit");

  if (configuration->iterations == 0 || configuration->parallelism == 0 || configuration->parallelism > 0xFFFFFFU ||
      (uint64)configuration->memory_kib < (uint64)configuration->parallelism * 8U)

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID, "Invalid Argon2id costs");
#if NEXUS_HASH_ENABLE_ARGON2ID
  maximum_memory_kib = (uint64)ARGON2_MAX_MEMORY;

  if ((uint64)configuration->memory_kib > maximum_memory_kib)

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_PARAMETERS_INVALID, "Argon2id memory exceeds backend limit");

  /* Explicit version, independent of the library's future default. */
  result = argon2_hash(configuration->iterations, configuration->memory_kib, configuration->parallelism,
                       password_size == 0 ? &n_hash_empty : password, (size_t)password_size, salt, NEXUS_HASH_ARGON2ID_SALT_SIZE, digest,
                       NEXUS_SIZEOF(digest), NULL, 0, Argon2_id, NEXUS_HASH_ARGON2ID_VERSION);

  if (result != ARGON2_OK) {
    OPENSSL_cleanse(digest, NEXUS_SIZEOF(digest));

    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_BACKEND_FAILED, "Argon2id failed (backend status %d)", result);
  }

  nexus_memory_bytes_copy_untraced(digest, out_digest, NEXUS_SIZEOF(digest));
  OPENSSL_cleanse(digest, NEXUS_SIZEOF(digest));

  return NEXUS_PROGRAM_ERROR_SUCCESS();
#else
  return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_HASH_ERROR_UNSUPPORTED, "Argon2id disabled at build time");
#endif
}

NexusError *nexus_hash_argon2id_verify(const void *password, uint_large password_size, const byte salt[NEXUS_HASH_ARGON2ID_SALT_SIZE],
                                       const NexusHashArgon2idConfiguration *configuration, const byte expected_digest[NEXUS_HASH_ARGON2ID_SIZE],
                                       boolean *out_matches) {
  byte        digest[NEXUS_HASH_ARGON2ID_SIZE];
  NexusError *error;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(expected_digest != NULL && out_matches != NULL, "NULL Argon2id verification argument");
  *out_matches = FALSE;
  error        = nexus_hash_argon2id(password, password_size, salt, configuration, digest);

  if (error->code == NEXUS_PROGRAM_ERROR_SUCCESS()->code)
    *out_matches = nexus_hash_equal_constant_time(digest, expected_digest, NEXUS_SIZEOF(digest));
  OPENSSL_cleanse(digest, NEXUS_SIZEOF(digest));

  return error;
}

void nexus_hash_digest_format(const void *digest, uint_large digest_size, char *out_string, uint_large out_capacity) {
  static const char digits[] = "0123456789abcdef";

  const byte *bytes;
  uint_large  i;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(digest != NULL || digest_size == 0, "Invalid digest.");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_string != NULL, "out_string must not be NULL");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_capacity > 0, "out_capacity must not be zero");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(digest_size <= (out_capacity - 1U) / 2U, "Insufficient digest string capacity.");

  bytes = (const byte *)digest;

  for (i = 0; i < digest_size; i++) {
    out_string[i * 2U]        = digits[bytes[i] >> 4U];
    out_string[(i * 2U) + 1U] = digits[bytes[i] & 0x0FU];
  }

  out_string[digest_size * 2U] = '\0';
}

boolean nexus_hash_digest_parse(const char *string, void *out_digest, uint_large digest_size) {
  byte      *bytes;
  uint_large i;
  uint_large string_length;
  byte       nibble;
  char       character;

  NEXUS_PROGRAM_PRECONDITION_ALWAYS(string != NULL, "string must not be NULL");
  NEXUS_PROGRAM_PRECONDITION_ALWAYS(out_digest != NULL || digest_size == 0, "Invalid destination buffer.");

  if (digest_size > UINT_LARGE_MAX_VAL / 2U) {
    return FALSE;
  }

  bytes         = (byte *)out_digest;
  string_length = digest_size * 2U;

  for (i = 0; i < string_length; i++) {
    character = string[i];

    if (character >= '0' && character <= '9') {
      nibble = (byte)(character - '0');
    } else if (character >= 'a' && character <= 'f') {
      nibble = (byte)(character - 'a' + 10);
    } else if (character >= 'A' && character <= 'F') {
      nibble = (byte)(character - 'A' + 10);
    } else {
      return FALSE;
    }

    if ((i & 1U) == 0) {
      bytes[i / 2U] = (byte)(nibble << 4U);
    } else {
      bytes[i / 2U] |= nibble;
    }
  }

  return string[string_length] == '\0';
}
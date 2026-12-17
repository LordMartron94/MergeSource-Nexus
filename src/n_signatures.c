#include <openssl/crypto.h>
#include <openssl/evp.h>

#include <nexus.h>

void nexus_memory_bytes_clear_secure(void *data, uint_large size) {
  NEXUS_PROGRAM_PRECONDITION(data != NULL || size == 0, "Invalid secure clear buffer.");
  NEXUS_PROGRAM_PRECONDITION((uint_large)(size_t)size == size, "Secure clear size is not representable.");

  if (size != 0) {
    OPENSSL_cleanse(data, (size_t)size);
  }
}

NexusError *nexus_signature_ed25519_public_key_get(const byte private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE],
                                                   byte       out_public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE]) {
  EVP_PKEY *key;
  byte      public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE];
  size_t    size = NEXUS_SIZEOF(public_key);
  int       result;

  NEXUS_PROGRAM_PRECONDITION(private_key != NULL && out_public_key != NULL, "Invalid Ed25519 key buffer.");
  NEXUS_PROGRAM_PRECONDITION(
      !nexus_memory_ranges_overlap(private_key, NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE, out_public_key, NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE),
      "Overlapping Ed25519 key buffers.");

  key = EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, NULL, private_key, NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE);
  if (key == NULL) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 private key import failed.");
  }

  result = EVP_PKEY_get_raw_public_key(key, public_key, &size);
  EVP_PKEY_free(key);
  if (result != 1 || size != NEXUS_SIZEOF(public_key)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 public key derivation failed.");
  }

  nexus_memory_bytes_copy_untraced(public_key, out_public_key, NEXUS_SIZEOF(public_key));
  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_signature_ed25519_keypair_generate(byte out_private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE],
                                                     byte out_public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE]) {
  NexusError *error;
  byte        private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE];
  byte        public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE];

  NEXUS_PROGRAM_PRECONDITION(out_private_key != NULL && out_public_key != NULL, "Invalid Ed25519 key buffer.");
  NEXUS_PROGRAM_PRECONDITION(!nexus_memory_ranges_overlap(out_private_key, NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE, out_public_key,
                                                          NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE),
                             "Overlapping Ed25519 key buffers.");

  error = nexus_entropy_system_fill(private_key, NEXUS_SIZEOF(private_key));
  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    error = nexus_signature_ed25519_public_key_get(private_key, public_key);
  }
  if (error->code == GLOBAL_NEXUS_ERROR_SUCCESS) {
    nexus_memory_bytes_copy_untraced(private_key, out_private_key, NEXUS_SIZEOF(private_key));
    nexus_memory_bytes_copy_untraced(public_key, out_public_key, NEXUS_SIZEOF(public_key));
  }
  nexus_memory_bytes_clear_secure(private_key, NEXUS_SIZEOF(private_key));

  if (error->code != GLOBAL_NEXUS_ERROR_SUCCESS) {
    return NEXUS_PROGRAM_ERRORS_FORWARD(error);
  }
  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_signature_ed25519_sign(const byte private_key[NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE], const void *data, uint_large size,
                                         byte out_signature[NEXUS_SIGNATURE_ED25519_SIZE]) {
  static const byte empty = 0;
  EVP_PKEY         *key;
  EVP_MD_CTX       *context;
  byte              signature[NEXUS_SIGNATURE_ED25519_SIZE];
  size_t            signature_size = NEXUS_SIZEOF(signature);
  int               result         = 0;

  NEXUS_PROGRAM_PRECONDITION(private_key != NULL && out_signature != NULL, "Invalid Ed25519 signing buffer.");
  NEXUS_PROGRAM_PRECONDITION(data != NULL || size == 0, "Invalid Ed25519 message.");
  if ((uint_large)(size_t)size != size) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_INPUT_TOO_LARGE, "Ed25519 message exceeds size_t.");
  }
  NEXUS_PROGRAM_PRECONDITION(
      !nexus_memory_ranges_overlap(private_key, NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE, out_signature, NEXUS_SIGNATURE_ED25519_SIZE) &&
          !nexus_memory_ranges_overlap(data, (size_t)size, out_signature, NEXUS_SIGNATURE_ED25519_SIZE),
      "Overlapping Ed25519 signing buffers.");

  key = EVP_PKEY_new_raw_private_key(EVP_PKEY_ED25519, NULL, private_key, NEXUS_SIGNATURE_ED25519_PRIVATE_KEY_SIZE);
  if (key == NULL) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 private key import failed.");
  }
  context = EVP_MD_CTX_new();
  if (context != NULL && EVP_DigestSignInit(context, NULL, NULL, NULL, key) == 1) {
    result = EVP_DigestSign(context, signature, &signature_size, data != NULL ? (const byte *)data : &empty, (size_t)size);
  }
  EVP_MD_CTX_free(context);
  EVP_PKEY_free(key);
  if (result != 1 || signature_size != NEXUS_SIZEOF(signature)) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 signing failed.");
  }
  nexus_memory_bytes_copy_untraced(signature, out_signature, NEXUS_SIZEOF(signature));
  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

NexusError *nexus_signature_ed25519_verify(const byte public_key[NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE], const void *data, uint_large size,
                                           const byte signature[NEXUS_SIGNATURE_ED25519_SIZE], boolean *out_valid) {
  static const byte empty = 0;
  EVP_PKEY         *key;
  EVP_MD_CTX       *context;
  int               result;

  NEXUS_PROGRAM_PRECONDITION(public_key != NULL && signature != NULL && out_valid != NULL, "Invalid Ed25519 verification buffer.");
  NEXUS_PROGRAM_PRECONDITION(data != NULL || size == 0, "Invalid Ed25519 message.");
  *out_valid = FALSE;
  if ((uint_large)(size_t)size != size) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_INPUT_TOO_LARGE, "Ed25519 message exceeds size_t.");
  }

  key = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, NULL, public_key, NEXUS_SIGNATURE_ED25519_PUBLIC_KEY_SIZE);
  if (key == NULL) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 public key import failed.");
  }
  context = EVP_MD_CTX_new();
  if (context == NULL || EVP_DigestVerifyInit(context, NULL, NULL, NULL, key) != 1) {
    EVP_MD_CTX_free(context);
    EVP_PKEY_free(key);
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 verification initialization failed.");
  }
  result = EVP_DigestVerify(context, signature, NEXUS_SIGNATURE_ED25519_SIZE, data != NULL ? (const byte *)data : &empty, (size_t)size);
  EVP_MD_CTX_free(context);
  EVP_PKEY_free(key);
  if (result != 0 && result != 1) {
    return NEXUS_PROGRAM_ERROR_FAILURE(GLOBAL_NEXUS_SIGNATURE_ERROR_BACKEND_FAILED, "Ed25519 verification failed in backend.");
  }
  *out_valid = (result == 1);
  return NEXUS_PROGRAM_ERROR_SUCCESS();
}

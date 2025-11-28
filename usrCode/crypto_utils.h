#ifndef CRYPTO_UTILS_H
#define CRYPTO_UTILS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHA256_DIGEST_LENGTH 32

void sha256_hex(const char *input, char *output);
void hmac_sha256(const char *key, int key_len,
                 const char *input, int input_len,
                 unsigned char *output, unsigned int *output_len);

#ifdef __cplusplus
}
#endif

#endif /* CRYPTO_UTILS_H */


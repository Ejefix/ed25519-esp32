#include <stddef.h>

#include "esp_random.h"

/*
 * randombytes for TweetNaCl.
 *
 * Only crypto_sign (signing) needs it, and we do not use that, but the symbol
 * must exist or tweetnacl.c will not link.
 */
void randombytes(unsigned char *buf, unsigned long long len)
{
    esp_fill_random(buf, (size_t)len);
}

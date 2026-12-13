#include <stddef.h>

#include "esp_random.h"

/*
 * randombytes для TweetNaCl.
 *
 * Нужен только crypto_sign (подпись), которую мы не используем, но символ
 * должен существовать, иначе не соберётся tweetnacl.c.
 */
void randombytes(unsigned char *buf, unsigned long long len)
{
    esp_fill_random(buf, (size_t)len);
}

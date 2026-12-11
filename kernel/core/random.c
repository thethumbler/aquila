/** \file
 * The kernel's random numbers: `random_get()`, and `random_add()` for what
 * is unpredictable. `/dev/random` and `/dev/urandom` (dev/mem/random.c)
 * are the same generator.
 *
 * The generator is ChaCha20. Its key is made from a pool that the cycle
 * counter is stirred into on every timer tick, and at each request. After
 * each request, the key is replaced with keystream that nobody saw, so
 * that what was given can't be found again. There is no hardware source:
 * the randomness comes from the timing of interrupts and requests. That
 * is unpredictable enough for hash seeds and `arc4random()`, but it isn't
 * a strong key generator.
 */

#include <core/system.h>
#include <core/string.h>
#include <core/arch.h>
#include <core/random.h>

#define ROTL(a, b) (((a) << (b)) | ((a) >> (32 - (b))))
#define QR(a, b, c, d) (                         \
    a += b, d ^= a, d = ROTL(d, 16),             \
    c += d, b ^= c, b = ROTL(b, 12),             \
    a += b, d ^= a, d = ROTL(d, 8),              \
    c += d, b ^= c, b = ROTL(b, 7))

/** Computes one ChaCha20 block (20 rounds) of the state `in`, into `out`. */
static void chacha20_block(const uint32_t in[16], uint32_t out[16])
{
    uint32_t x[16];

    for (int i = 0; i < 16; ++i)
        x[i] = in[i];

    for (int i = 0; i < 10; ++i) {
        QR(x[0], x[4], x[ 8], x[12]);
        QR(x[1], x[5], x[ 9], x[13]);
        QR(x[2], x[6], x[10], x[14]);
        QR(x[3], x[7], x[11], x[15]);
        QR(x[0], x[5], x[10], x[15]);
        QR(x[1], x[6], x[11], x[12]);
        QR(x[2], x[7], x[ 8], x[13]);
        QR(x[3], x[4], x[ 9], x[14]);
    }

    for (int i = 0; i < 16; ++i)
        out[i] = x[i] + in[i];
}

/* ChaCha20's state: the constant "expand 32-byte k", the key (words 4 to
 * 11), a counter (12, 13) and a nonce (14, 15) */
static uint32_t state[16] = {
    0x61707865, 0x3320646e, 0x79622d32, 0x6b206574,
};

static uint32_t pool[8];
static unsigned pool_i;

/**
 * Stirs a value into the pool, which goes into the next key. The timer
 * tick adds the cycle counter on each tick.
 *
 * @param value  the value, which should be hard to predict
 */
void random_add(uint32_t value)
{
    pool[pool_i++ % 8] ^= value;
}

/** Mixes the pool, and the time, into the key, and empties the pool. */
static void random_stir(void)
{
    random_add((uint32_t) arch_cycles());
    random_add((uint32_t) arch_rtime_ns());

    for (int i = 0; i < 8; ++i) {
        state[4 + i] ^= pool[i];
        pool[i] = 0;
    }

    state[14] ^= (uint32_t) (arch_cycles() >> 8);
}

/**
 * Fills a buffer with random bytes.
 *
 * @param _buf  the buffer
 * @param len   its size, in bytes
 */
void random_get(void *_buf, size_t len)
{
    uint8_t *buf = _buf;
    uint32_t block[16];

    random_stir();

    while (len) {
        chacha20_block(state, block);

        if (!++state[12])
            ++state[13];

        size_t n = MIN(len, sizeof(block));
        memcpy(buf, block, n);
        buf += n;
        len -= n;
    }

    /* a new key, so that what was given can't be found again from the
     * state */
    chacha20_block(state, block);

    if (!++state[12])
        ++state[13];

    for (int i = 0; i < 8; ++i)
        state[4 + i] = block[i];

    memset(block, 0, sizeof(block));
}

#include <stdlib.h>

#include "utils.h"

char* itoa(int value, char* result, int base) {
  // check that the base if valid
  if (base < 2 || base > 36) {
    *result = '\0';
    return result;
  }

  char *ptr = result, *ptr1 = result, tmp_char;
  int tmp_value;

  do {
    tmp_value = value;
    value /= base;
    *ptr++ =
        "zyxwvutsrqponmlkjihgfedcba9876543210123456789abcdefghijklmnopqrstuvwxy"
        "z"[35 + (tmp_value - value * base)];
  } while (value);

  // Apply negative sign
  if (tmp_value < 0) *ptr++ = '-';
  *ptr-- = '\0';
  while (ptr1 < ptr) {
    tmp_char = *ptr;
    *ptr-- = *ptr1;
    *ptr1++ = tmp_char;
  }
  return result;
}

static uint64_t splitmix64(uint64_t* state) {
  uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}

static inline uint64_t rotl(uint64_t x, int k) {
  return (x << k) | (x >> (64 - k));
}

static void rng_seed(rng_t* r, uint64_t seed) {
  for (int i = 0; i < 4; i++) r->s[i] = splitmix64(&seed);
}

static uint64_t rng_next(rng_t* r) {  // xoshiro256**
  uint64_t* s = r->s;
  uint64_t result = rotl(s[1] * 5, 7) * 9;
  uint64_t t = s[1] << 17;
  s[2] ^= s[0];
  s[3] ^= s[1];
  s[1] ^= s[2];
  s[0] ^= s[3];
  s[2] ^= t;
  s[3] = rotl(s[3], 45);
  return result;
}

static uint64_t rng_below(rng_t* r, uint64_t n) {
  uint64_t threshold = (0 - n) % n;  // 2^64 mod n
  for (;;) {
    uint64_t v = rng_next(r);
    if (v >= threshold) return v % n;
  }
}

uint32_t* make_pixel_order(uint32_t n, uint64_t seed) {  // Fisher-Yates shuffle
  uint32_t* order = malloc(sizeof(uint32_t) * (size_t)n);
  if (!order) return NULL;

  for (uint32_t i = 0; i < n; i++) order[i] = i;

  rng_t rng;
  rng_seed(&rng, seed);

  for (uint32_t i = n - 1; i > 0; i--) {
    uint32_t j = (uint32_t)rng_below(&rng, (uint64_t)i + 1);  // 0..i
    uint32_t tmp = order[i];
    order[i] = order[j];
    order[j] = tmp;
  }
  return order;
}

uint64_t seed_from_password(const char* pw) {
  uint64_t h = 0xcbf29ce484222325ULL;  // FNV-1a
  for (; *pw; pw++) {
    h ^= (uint8_t)*pw;
    h *= 0x100000001b3ULL;
  }
  return h;
}
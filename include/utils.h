#ifndef UTILS_H
#define UTILS_H
#include <stdint.h>

typedef struct {
  uint64_t s[4];
} rng_t;

char* itoa(int value, char* result, int base);
static uint64_t splitmix64(uint64_t* state);
static inline uint64_t rotl(uint64_t x, int k);
static void rng_seed(rng_t* r, uint64_t seed);
static uint64_t rng_next(rng_t* r);
static uint64_t rng_below(rng_t* r, uint64_t n);
uint32_t* make_pixel_order(uint32_t n, uint64_t seed);
uint64_t seed_from_password(const char* pw);

#endif  // UTILS_H

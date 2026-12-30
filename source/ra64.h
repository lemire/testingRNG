/* SPDX-License-Identifier: Apache-2.0
 *
 * RA64 (v1.0.0) — Register-Resident 64-bit 2D Addressable PRNG
 * Source: https://github.com/hamzy-hams/ra_prng (family/ra64/ra64.h)
 * Paper:  H. A. Rahman, "RA: Random-Access Pseudorandom Number Generators"
 *         (2026), https://doi.org/10.5281/zenodo.25732780
 *
 * 256-bit state in four 64-bit words (w, a, b, c) with a 0-MUL closed-loop
 * ARX state transition, an off-path 0-MUL ARX output mixer, exact O(1) Weyl
 * counter seeking (provable period >= 2^64), and a bijective 2D (key, addr)
 * initializer.
 */
#ifndef RA64_H
#define RA64_H

#include <stdint.h>

#define RA64_WEYL_STEP UINT64_C(0x9E3779B97F4A7C15)

typedef struct {
  uint64_t w;
  uint64_t a;
  uint64_t b;
  uint64_t c;
} ra64_state_t;

static inline uint64_t ra64_rotl64(uint64_t x, int r) {
  return (x << r) | (x >> (64 - r));
}

static inline void ra64_inject_2d_uv(uint64_t key, uint64_t addr,
                                     uint64_t *u_out, uint64_t *v_out) {
  uint64_t u = key + UINT64_C(0x9E3779B97F4A7C15);
  uint64_t v = addr + UINT64_C(0xBF58476D1CE4E5B9);
  u = (u ^ (u >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
  v = v + ra64_rotl64(u, 27);
  v = (v ^ (v >> 27)) * UINT64_C(0x94D049BB133111EB);
  u = u ^ ra64_rotl64(v, 31);
  u = (u ^ (u >> 30)) * UINT64_C(0xD6E8FEB86659FD93);
  u ^= (u >> 31);
  v ^= (v >> 31);
  v = v + ra64_rotl64(u, 23);
  *u_out = u;
  *v_out = v;
}

static inline void ra64_init_2d(ra64_state_t *st, uint64_t key, uint64_t addr) {
  uint64_t u, v;
  ra64_inject_2d_uv(key, addr, &u, &v);
  st->w = u;
  st->a = v;
  st->b = u ^ (ra64_rotl64(v, 21) + UINT64_C(0x6A09E667F3BCC909));
  st->c = ra64_rotl64(u, 37) ^ (v + UINT64_C(0xBB67AE8584CAA73B));
}

static inline void ra64_init_seed64(ra64_state_t *st, uint64_t seed) {
  ra64_init_2d(st, seed, RA64_WEYL_STEP);
}

static inline uint64_t ra64_next_r(ra64_state_t *st) {
  uint64_t w = st->w;
  uint64_t a = st->a;
  uint64_t b = st->b;
  uint64_t c = st->c;
  uint64_t out = ra64_rotl64(a ^ c, 29) + b;
  st->w = w + RA64_WEYL_STEP;
  st->a = b + w;
  st->b = c + b;
  st->c = c + ra64_rotl64(a, 17);
  return out;
}

/* Pre-seeded to ra64_init_seed64(&st, 0) so unseeded speed loops start on a
 * canonical trajectory instead of all-zero state. 32-byte alignment guarantees
 * the 32-byte state never splits across two 64-byte cache lines. */
#if defined(__GNUC__) || defined(__clang__)
static __attribute__((aligned(32))) ra64_state_t g_ra64_state = {
#else
static ra64_state_t g_ra64_state = {
#endif
    UINT64_C(0xfddd628f67312d0f),
    UINT64_C(0x8b0ba2a0ade30f1b),
    UINT64_C(0x43c2c046b01f0772),
    UINT64_C(0xa056f0d98901e7ba),
};

static inline void ra64_seed(uint64_t seed) {
  ra64_init_seed64(&g_ra64_state, seed);
}

static inline uint64_t ra64(void) { return ra64_next_r(&g_ra64_state); }

static inline int ra64_self_test(void) {
  static const uint64_t expected[8] = {
      UINT64_C(0x685f1d5ad58ab1c1), UINT64_C(0x1a26ca4a4da7fcf5),
      UINT64_C(0xeba6e0e815c74bc2), UINT64_C(0x55d60b6af9528b45),
      UINT64_C(0x912b043ff58e113c), UINT64_C(0x8ae25f42d095cac3),
      UINT64_C(0x84af9eee236a0163), UINT64_C(0x18a5e0166da8fca1),
  };
  ra64_state_t st;
  ra64_init_seed64(&st, UINT64_C(0));
  for (int i = 0; i < 8; ++i) {
    if (ra64_next_r(&st) != expected[i]) {
      return -(i + 1);
    }
  }
  return 0;
}

#endif // RA64_H

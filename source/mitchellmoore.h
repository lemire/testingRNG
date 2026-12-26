#ifndef MITCHELLMOORE_H
#define MITCHELLMOORE_H

// adapted from code by Piotr Stefaniak

#include <stdint.h>

/* Mitchell-Moore algorithm from
 * "The Art of Computer Programming, Volume II"
 * by Donald E. Knuth
 *
 * Improvements based on
 * "Uniform Random Number Generators for Vector and Parallel Computers"
 * by Richard P. Brent */

#define R 250U
#define S 200U
#define T 103U
#define U 50U

static uint32_t mitchellmoore_sequence[R];
static unsigned int mitchellmoore_a = 0;

static inline void mitchellmoore_seed(uint64_t seed) {
  unsigned int i;

  for (i = 0; i < R * 2; i++)
    mitchellmoore_sequence[i % R] = seed = (1664525 * seed + 1013904223);

  mitchellmoore_sequence[0] <<= 1;
  mitchellmoore_sequence[1] |= 1;

  return;
}

static inline uint32_t mitchellmoore(void) {
  unsigned int a = mitchellmoore_a + 1U;
  if (a >= R)
    a = 0;
  mitchellmoore_a = a;
  const unsigned int b = (a < R - S) ? (a + S) : (a - (R - S));
  const unsigned int c = (a < R - T) ? (a + T) : (a - (R - T));
  const unsigned int d = (a < R - U) ? (a + U) : (a - (R - U));
  return mitchellmoore_sequence[a] +=
         mitchellmoore_sequence[b] +=
         mitchellmoore_sequence[c] +=
         mitchellmoore_sequence[d];
}

#undef R
#undef S
#undef T
#undef U
#endif

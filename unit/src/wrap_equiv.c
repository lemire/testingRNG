#include "mitchellmoore.h"
#include "xorshift1024star.h"

#include <limits.h>
#include <stdint.h>
#include <stdio.h>

static uint64_t ref_xs_s[16];
static int ref_xs_p;

static void ref_xorshift1024star_seed(uint64_t seed) {
  ref_xs_p = 0;
  for (int k = 0; k < 16; k++)
    ref_xs_s[k] = splitmix64_r(&seed);
}

static uint64_t ref_xorshift1024star(void) {
  const uint64_t s0 = ref_xs_s[ref_xs_p];
  ref_xs_p = (ref_xs_p + 1) % 16;
  uint64_t s1 = ref_xs_s[ref_xs_p];
  s1 ^= s1 << 31;
  ref_xs_s[ref_xs_p] = s1 ^ s0 ^ (s1 >> 11) ^ (s0 >> 30);
  return ref_xs_s[ref_xs_p] * UINT64_C(1181783497276652981);
}

static uint32_t ref_mm_seq[250];
static unsigned int ref_mm_a = 250U, ref_mm_b = 200U, ref_mm_c = 103U,
                    ref_mm_d = 50U;

static void ref_mitchellmoore_seed(uint64_t seed) {
  for (unsigned int i = 0; i < 500U; i++)
    ref_mm_seq[i % 250U] = seed = (1664525 * seed + 1013904223);
  ref_mm_seq[0] <<= 1;
  ref_mm_seq[1] |= 1;
}

static uint32_t ref_mitchellmoore(void) {
  return ref_mm_seq[++ref_mm_a % 250U] +=
         ref_mm_seq[++ref_mm_b % 250U] +=
         ref_mm_seq[++ref_mm_c % 250U] +=
         ref_mm_seq[++ref_mm_d % 250U];
}

int main(void) {
  const uint64_t seeds[] = {0ULL, 1ULL, 42ULL, 123456789ULL,
                            0xdeadbeefcafebabeULL};
  const size_t nseeds = sizeof(seeds) / sizeof(seeds[0]);

  for (size_t si = 0; si < nseeds; si++) {
    xorshift1024star_seed(seeds[si]);
    ref_xorshift1024star_seed(seeds[si]);
    for (size_t i = 0; i < 100000; i++) {
      uint64_t got = xorshift1024star();
      uint64_t want = ref_xorshift1024star();
      if (got != want) {
        printf("xorshift1024star mismatch at seed=%llu step=%zu\n",
               (unsigned long long)seeds[si], i);
        return 1;
      }
    }
  }

  for (size_t si = 0; si < nseeds; si++) {
    mitchellmoore_seed(seeds[si]);
    ref_mitchellmoore_seed(seeds[si]);
    for (size_t i = 0; i < 100000; i++) {
      uint32_t got = mitchellmoore();
      uint32_t want = ref_mitchellmoore();
      if (got != want) {
        printf("mitchellmoore mismatch at seed=%llu step=%zu\n",
               (unsigned long long)seeds[si], i);
        return 1;
      }
    }
  }

  /* Verify exact parity across unsigned int wraparound of all four counters
   * (a wraps at UINT_MAX->0, followed by b, c, d, and re-entry into fast path
   * after raw_a > 250). */
  for (size_t si = 0; si < nseeds; si++) {
    const unsigned int k = UINT_MAX - 500U;
    mitchellmoore_seed(seeds[si]);
    ref_mitchellmoore_seed(seeds[si]);
    ref_mm_a = 250U + k;
    ref_mm_b = 200U + k;
    ref_mm_c = 103U + k;
    ref_mm_d = 50U + k;
    mitchellmoore_a = ref_mm_a;
    mitchellmoore_idx = ref_mm_a % 250U;
    for (size_t i = 0; i < 2000; i++) {
      uint32_t got = mitchellmoore();
      uint32_t want = ref_mitchellmoore();
      if (got != want) {
        printf("mitchellmoore wrap mismatch at seed=%llu offset=%zu "
               "(ref_a=%u ref_b=%u ref_c=%u ref_d=%u): got=%u want=%u\n",
               (unsigned long long)seeds[si], i, ref_mm_a, ref_mm_b, ref_mm_c,
               ref_mm_d, got, want);
        return 1;
      }
    }
  }

  printf("All xorshift1024star and mitchellmoore parity checks passed.\n");
  return 0;
}

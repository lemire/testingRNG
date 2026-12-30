#include <stdio.h>
#include "ra64.h"

int main(void) {
  static const uint64_t expected[8] = {
      UINT64_C(0x685f1d5ad58ab1c1), UINT64_C(0x1a26ca4a4da7fcf5),
      UINT64_C(0xeba6e0e815c74bc2), UINT64_C(0x55d60b6af9528b45),
      UINT64_C(0x912b043ff58e113c), UINT64_C(0x8ae25f42d095cac3),
      UINT64_C(0x84af9eee236a0163), UINT64_C(0x18a5e0166da8fca1),
  };
  /* Verify default static state matches ra64_init_seed64(0) */
  for (int i = 0; i < 8; ++i) {
    uint64_t got = ra64();
    if (got != expected[i]) {
      fprintf(stderr, "default state mismatch at %d: got 0x%016llx expected 0x%016llx\n",
              i, (unsigned long long)got, (unsigned long long)expected[i]);
      return 1;
    }
  }
  if (ra64_self_test() != 0) {
    fprintf(stderr, "ra64_self_test failed\n");
    return 2;
  }
  /* Verify ra64_seed(0) reproduces the same 8 words */
  ra64_seed(0);
  for (int i = 0; i < 8; ++i) {
    if (ra64() != expected[i]) {
      fprintf(stderr, "ra64_seed(0) mismatch at %d\n", i);
      return 3;
    }
  }
  printf("ra64 KAT passed.\n");
  return 0;
}

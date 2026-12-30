#include "ra64.h"

static inline void thisrng_seed(uint64_t seed) { ra64_seed(seed); }

static inline uint64_t thisrng() { return ra64(); }

const char *name = "ra64";

#include "main.h"


/* Attempt at wyhash - size is a power of 2 here*/
#include <stddef.h>
#include <string.h>
#include <stdint.h>
uint32_t hash_fn(const void *data, size_t len){
    uint64_t seed = 0xa0761d6478bd642fULL;
    __uint128_t r;
	size_t i = len;
	const uint8_t *p = data;
    for(; i >= 8; i-=8, p += 8){
        uint64_t v;
        memcpy(&v, p, 8);
        r = (__uint128_t)(v ^ 0xe7037ed1a0b428dbULL) * seed;
        seed = (uint64_t)(r ^ (r >> 64));
    }
    uint64_t tail = 0;
    for(size_t j = 0; j < i; j++){
        tail = (tail << 8) | p[j];
    }
    r = (__uint128_t)(tail ^ 0x8ebc6af09c88c6e3ULL) * (seed ^ i);
    return (uint32_t)(r ^ (r >> 64));
}

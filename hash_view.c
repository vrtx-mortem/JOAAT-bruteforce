#include <stdint.h>
#include <stdio.h>
#include <string.h>

static inline uint32_t joaat(const char *str, uint32_t len) {
  uint32_t hash = 0;
  for (uint32_t i = 0; i < len; i++) {
    hash += (uint8_t)str[i];
    hash += (hash << 10);
    hash ^= (hash >> 6);
  }
  hash += (hash << 3);
  hash ^= (hash >> 11);
  hash += (hash << 15);
  return hash;
}

int main(int argc, char **argv) {
  if (argc < 2)
    return 1;
  const char *str = argv[1];
  printf("Hash: 0x%08X\n", joaat(str, strlen(str)));
  printf("Len : %lu\n", strlen(str));
  return 0;
}

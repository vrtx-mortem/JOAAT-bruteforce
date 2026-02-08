#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <pthread.h>
#include <stdatomic.h>

typedef void (*gen_callback_t)(const char *str, const void *user);
typedef struct {
  uint64_t start;
  uint64_t end;
  const char *prefix;
  const char *alphabet;
  uint32_t suffix_len;
  const uint32_t *target_hash;
} task_t;

// static atomic_int found = 0;

void generate_combinations(const char *prefix, const char *alphabet,
                           uint32_t suffix_len, gen_callback_t cb,
                           const void *user) {
  uint32_t prefix_len = (uint32_t)strlen(prefix);
  uint32_t base = (uint32_t)strlen(alphabet);

  if (!cb || base == 0)
    return;

  uint64_t total = 1;
  for (uint32_t i = 0; i < suffix_len; i++)
    total *= base;

  char *buf = malloc(prefix_len + suffix_len + 1);
  if (!buf)
    return;

  /* copy prefix once */
  memcpy(buf, prefix, prefix_len);
  buf[prefix_len + suffix_len] = '\0';

  for (uint64_t idx = 0; idx < total; idx++) {
    uint64_t x = idx;

    for (uint32_t i = 0; i < suffix_len; i++) {
      buf[prefix_len + suffix_len - 1 - i] = alphabet[x % base];
      x /= base;
    }

    cb(buf, user);
  }

  free(buf);
}

static __inline__ uint32_t joaat(const char *str, uint32_t len) {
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

void *worker(void *arg) {
  task_t *t = arg;

  uint32_t prefix_len = strlen(t->prefix);
  uint32_t base = strlen(t->alphabet);

  char buf[64];
  memcpy(buf, t->prefix, prefix_len);
  buf[prefix_len + t->suffix_len] = '\0';

  for (uint64_t idx = t->start; idx < t->end; // && !atomic_load(&found);
       idx++) {
    uint64_t x = idx;

    for (uint32_t i = 0; i < t->suffix_len; i++) {
      buf[prefix_len + t->suffix_len - 1 - i] = t->alphabet[x % base];
      x /= base;
    }

    if (joaat(buf, prefix_len + t->suffix_len) == *t->target_hash) {
      puts(buf);
      // if (!atomic_exchange(&found, 1)) {
      //     puts(buf);
      // }
      // break;
    }
  }

  return NULL;
}

int main(int argc, char **argv) {
  const char *alphabet = "abcdefghijklmnopqrstuvwxyz0123456789_";
  // const char *alphabet =
  // "_ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

  if (argc < 3) {
    fprintf(stderr, "Usage: %s hash [prefix] length\n", argv[0]);
    return 1;
  }

  const uint32_t target_hash = (uint32_t)strtoul(argv[1], NULL, 0);
  static uint32_t suffix_len = 0;
  static char *prefix;
  static uint8_t prefix_length;

  if (argc == 4) {
    prefix = argv[2];
    prefix_length = strlen(prefix);
    suffix_len = atoi(argv[3]);
    if (suffix_len <= prefix_length) {
      return 1;
    }
    suffix_len -= prefix_length;
  } else {
    suffix_len = atoi(argv[2]);
    prefix = "";
    prefix_length = 0;
  }

  uint32_t base = strlen(alphabet);
  uint64_t total = 1;
  for (uint32_t i = 0; i < suffix_len; i++)
    total *= base;

  long cpu_count = sysconf(_SC_NPROCESSORS_ONLN);
  if (cpu_count < 1)
    cpu_count = 1;

  pthread_t threads[cpu_count];
  task_t tasks[cpu_count];

  uint64_t chunk = total / cpu_count;

  for (long i = 0; i < cpu_count; i++) {
    tasks[i] = (task_t){.start = i * chunk,
                        .end = (i == cpu_count - 1) ? total : (i + 1) * chunk,
                        .prefix = prefix,
                        .alphabet = alphabet,
                        .suffix_len = suffix_len,
                        .target_hash = &target_hash};
    pthread_create(&threads[i], NULL, worker, &tasks[i]);
  }

  for (long i = 0; i < cpu_count; i++)
    pthread_join(threads[i], NULL);

  return 0;
}

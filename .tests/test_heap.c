// .tests/test_heap.c

// Heap: every block aligned, freed neighbours merge back into one, a full heap empties whole,
// a resized block keeps its content,
// a clear gives back all that its own thread took with `heap_new` and nothing else.
// An allocation the heap cannot serve panics, which ends the program under its case.

#include "test.h"
#include "vrts.h"

static uint8_t running; // thread that calls the heap
#define vrts_active_thread() running

#include "heap.c"

// Content of a block, every byte different, so one lost or moved shows
static const uint8_t pattern[64] =
  "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz!";

// Largest block the heap has room for next to one with `pattern`
#define REST (HEAP_SIZE - sizeof(pattern) - 2 * sizeof(heap_block_t))

static void blocks_stay_aligned(void)
{
  static const size_t sizes[] = { 1, 3, 7, 9, 13, 17, 5, 31, 2, 11, 23, 4, 19, 6, 29, 8 };
  void *blocks[array_len(sizes)];
  heap_init();
  for(uint16_t i = 0; i < array_len(sizes); i++) {
    blocks[i] = heap_alloc(sizes[i]);
    TEST_Check((uintptr_t)blocks[i] % HEAP_ALIGN == 0);
  }
  for(uint16_t i = 0; i < array_len(sizes); i += 2) heap_free(blocks[i]);
  for(uint16_t i = 0; i < array_len(sizes); i += 2) {
    blocks[i] = heap_alloc(sizes[i] + 3);
    TEST_Check((uintptr_t)blocks[i] % HEAP_ALIGN == 0);
  }
}

static void freed_neighbours_merge(void)
{
  heap_init();
  void *first = heap_alloc(64);
  void *second = heap_alloc(64);
  void *third = heap_alloc(64);
  heap_free(first);
  heap_free(second);
  heap_free(third);
  TEST_Check(heap_alloc(180) == first, "three freed blocks merge into one of 180");
}

static void full_heap_empties_whole(void)
{
  heap_init();
  void *large[15];
  for(uint16_t i = 0; i < array_len(large); i++) large[i] = heap_alloc(512);
  for(uint16_t i = 0; i < array_len(large); i++) heap_free(large[i]);
  TEST_Check(heap_alloc(2048) == large[0], "emptied heap holds one block of 2048");
}

static void resize_keeps_content(void)
{
  heap_init();
  uint8_t *block = memcpy(heap_reloc(NULL, sizeof(pattern)), pattern, sizeof(pattern));
  uint8_t *larger = heap_reloc(block, 4 * sizeof(pattern));
  TEST_Bytes(larger, pattern, sizeof(pattern), "content moves to a larger block");
  TEST_Check(heap_alloc(sizeof(pattern)) == block, "old block is free");
  uint8_t *smaller = heap_reloc(larger, sizeof(pattern) / 2);
  TEST_Check(smaller == larger, "smaller block stays in place");
  TEST_Bytes(smaller, pattern, sizeof(pattern) / 2, "with its content");
  TEST_Check(!heap_reloc(smaller, 0), "size of 0 gives no block");
  TEST_Check(heap_alloc(4 * sizeof(pattern)) == larger, "and frees the one it had");
}

static void clear_takes_new_blocks_alone(void)
{
  heap_init();
  uint8_t *kept = memcpy(heap_alloc(sizeof(pattern)), pattern, sizeof(pattern));
  for(uint8_t i = 1; i <= 50; i++) memset(heap_new(i), i, i);
  heap_clear();
  memset(heap_alloc(REST), 0, REST);
  TEST_Bytes(kept, pattern, sizeof(pattern), "block of `heap_alloc` stays");
}

static void clear_leaves_other_threads(void)
{
  heap_init();
  uint8_t *kept = memcpy(heap_new(sizeof(pattern)), pattern, sizeof(pattern));
  running = 1;
  for(uint8_t i = 1; i <= 50; i++) memset(heap_new(i), i, i);
  heap_clear();
  memset(heap_alloc(REST), 0, REST);
  TEST_Bytes(kept, pattern, sizeof(pattern), "block of another thread stays");
  running = 0;
  heap_clear();
}

void TEST_Cases(void)
{
  TEST(blocks_stay_aligned);
  TEST(freed_neighbours_merge);
  TEST(full_heap_empties_whole);
  TEST(resize_keeps_content);
  TEST(clear_takes_new_blocks_alone);
  TEST(clear_leaves_other_threads);
}

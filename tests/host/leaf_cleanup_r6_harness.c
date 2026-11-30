/* Source-derived contracts for thin cleanup and allocation wrappers.
 * The original units run; their callees only record the handoff. The real
 * allocator, caller-level teardown order, and hardware effects are out of scope.
 */
#include "leaf_kit.h"

struct SpawnRegistry {
    s32 count;
    void *entries[0x80];
};

static struct {
    u8 before[4];
    struct SpawnRegistry table;
    u8 after[4];
} registry_block;

void *node_pool __asm__("D_8009F79C");
struct SpawnRegistry *registry __asm__("D_8009F800");
void **descriptor_table __asm__("D_8009F7D8");
s32 descriptor_count __asm__("D_8009F7DC");
s32 pad_vblank_flag __asm__("D_8009C790");

extern void *allocate_cd_buffer(s32 size) __asm__("func_8001CDD0");
extern void free_fragment_pool(void) __asm__("func_8004ABBC");
extern void clear_descriptors(void) __asm__("func_8005A290");
extern void alloc_registry(void) __asm__("func_80060E28");
extern void free_registry(void) __asm__("func_80060E50");
extern void reset_fixed_pools(void) __asm__("func_80077050");
extern void free_blit_pools(void) __asm__("func_80077088");
extern void take_pad_flag(void) __asm__("func_80089DE0");

static const char alloc_event[] = "gAllocMemory";
static const char free_event[] = "gFreeBlock";
static const char descriptors_event[] = "gFreeTextureDescriptors";
static const char init_pools_event[] = "func_80017C68 arguments 1-3";
static const char init_pools_tail_event[] = "func_80017C68 arguments 4-6";
static const char free_pools_event[] = "func_80017D20";
static const char take_flag_event[] = "gTakePadVblankIrq";

static void *alloc_result;

void *record_alloc(s32 size, s32 tag) __asm__("func_80017EBC");
void *record_alloc(s32 size, s32 tag)
{
    fck_record(alloc_event, size, tag, 0);
    return alloc_result;
}

void record_free(void *block) __asm__("func_800181D4");
void record_free(void *block)
{
    fck_record(free_event, (s32)block, (s32)node_pool, 0);
}

void record_free_descriptors(void) __asm__("func_8005A220");
void record_free_descriptors(void)
{
    fck_record(descriptors_event, 0, 0, 0);
}

void func_80017C68(int a0, int a1, int a2, int a3, int a4, int a5)
{
    /* The shared recorder holds three words per entry. */
    fck_record(init_pools_event, a0, a1, a2);
    fck_record(init_pools_tail_event, a3, a4, a5);
}

void func_80017D20(void)
{
    fck_record(free_pools_event, 0, 0, 0);
}

s32 record_take_flag(void) __asm__("func_8008A5A8");
s32 record_take_flag(void)
{
    fck_record(take_flag_event, 0, 0, 0);
    return 0x1234;
}

static void check_one_call(const char *event)
{
    fck_expect_order(&event, 1, event);
}

static void test_allocate_cd_buffer(void)
{
    u8 buffer[16];
    struct FckCall call;

    /* @leaf 8001CDD0 source forwards the requested byte count and tag 2 and preserves both non-null and null allocator results */
    LK_FUNC("func_8001CDD0");
    lk_fill(buffer, 0xA5, sizeof buffer);
    alloc_result = buffer;
    fck_log_reset();
    FCK_EQ(allocate_cd_buffer(0x2345), buffer, "returns the allocator's pointer");
    check_one_call(alloc_event);
    call = fck_call_n(alloc_event, 0);
    FCK_EQ(call.a0, 0x2345, "forwards requested byte count");
    FCK_EQ(call.a1, 2, "passes pool tag 2");
    FCK_CHECK(lk_all(buffer, 0, sizeof buffer, 0xA5), "does not initialize returned storage");

    alloc_result = 0;
    fck_log_reset();
    FCK_EQ(allocate_cd_buffer(0), 0, "returns the allocator's null result");
    check_one_call(alloc_event);
    call = fck_call_n(alloc_event, 0);
    FCK_EQ(call.a0, 0, "forwards a zero byte count");
    FCK_EQ(call.a1, 2, "still uses pool tag 2");
}

static void test_free_fragment_pool(void)
{
    s32 pool;
    struct FckCall call;

    /* @leaf 8004ABBC source frees the current pointer before clearing it, then forwards null on a second call */
    LK_FUNC("func_8004ABBC");
    pool = 0x1234;
    node_pool = &pool;
    fck_log_reset();
    free_fragment_pool();
    check_one_call(free_event);
    call = fck_call_n(free_event, 0);
    FCK_EQ(call.a0, &pool, "frees the original pool pointer");
    FCK_EQ(call.a1, &pool, "pool pointer has not been cleared at handoff");
    FCK_EQ(node_pool, 0, "clears the pointer after freeing");

    fck_log_reset();
    free_fragment_pool();
    check_one_call(free_event);
    FCK_EQ(fck_call_n(free_event, 0).a0, 0, "second invocation forwards null");
    FCK_EQ(node_pool, 0, "pointer is still null after the second invocation");
    FCK_EQ(pool, 0x1234, "wrapper does not write through the pointer");
}

static void test_clear_descriptors(void)
{
    s32 entry;
    void *entries[1];

    /* @leaf 8005A290 source calls the descriptor teardown without arguments and does not itself touch descriptor state */
    LK_FUNC("func_8005A290");
    entry = 0x2345;
    entries[0] = &entry;
    descriptor_table = entries;
    descriptor_count = 1;
    fck_log_reset();
    clear_descriptors();
    check_one_call(descriptors_event);
    FCK_EQ(descriptor_table, entries, "wrapper does not write the descriptor table pointer");
    FCK_EQ(descriptor_count, 1, "wrapper does not write the descriptor count");
    FCK_EQ(entries[0], &entry, "wrapper does not overwrite a descriptor pointer");
    FCK_EQ(entry, 0x2345, "wrapper does not overwrite a descriptor");
}

static void test_alloc_registry(void)
{
    struct SpawnRegistry old_table;
    struct FckCall call;

    /* @leaf 80060E28 source allocates exactly 0x204 bytes with tag 2, installs the new pointer, and zeros only the count word */
    LK_FUNC("func_80060E28");
    lk_fill(&registry_block, 0xA5, sizeof registry_block);
    lk_fill(&old_table, 0x6B, sizeof old_table);
    registry = &old_table;
    alloc_result = &registry_block.table;
    fck_log_reset();
    alloc_registry();
    check_one_call(alloc_event);
    call = fck_call_n(alloc_event, 0);
    FCK_EQ(call.a0, 0x204, "requests exactly 0x204 bytes");
    FCK_EQ(call.a1, 2, "passes pool tag 2");
    FCK_EQ(registry, &registry_block.table, "installs the new table pointer");
    FCK_EQ(registry_block.table.count, 0, "zeros the full count word");
    FCK_CHECK(lk_all(registry_block.table.entries, 0, 0x200, 0xA5), "leaves all entry bytes intact");
    FCK_CHECK(lk_all(registry_block.before, 0, sizeof registry_block.before, 0xA5), "preserves leading canary");
    FCK_CHECK(lk_all(registry_block.after, 0, sizeof registry_block.after, 0xA5), "preserves trailing canary");
    FCK_CHECK(lk_all(&old_table, 0, sizeof old_table, 0x6B), "does not overwrite the previous table");
}

static void test_free_registry(void)
{
    struct SpawnRegistry table;

    /* @leaf 80060E50 source forwards the saved pointer once without clearing it or writing to the table */
    LK_FUNC("func_80060E50");
    lk_fill(&table, 0x6B, sizeof table);
    registry = &table;
    node_pool = 0;
    fck_log_reset();
    free_registry();
    check_one_call(free_event);
    FCK_EQ(fck_call_n(free_event, 0).a0, &table, "forwards the registry pointer");
    FCK_EQ(registry, &table, "does not clear the registry pointer");
    FCK_CHECK(lk_all(&table, 0, sizeof table, 0x6B), "does not overwrite the registry table");
}

static void test_reset_fixed_pools(void)
{
    const char *events[2];
    struct FckCall head, tail;

    /* @leaf 80077050 source calls the pool initializer once with all six values, including both stack arguments */
    LK_FUNC("func_80077050");
    events[0] = init_pools_event;
    events[1] = init_pools_tail_event;
    fck_log_reset();
    reset_fixed_pools();
    fck_expect_order(events, 2, "fixed pool initializer (two records per call)");
    head = fck_call_n(init_pools_event, 0);
    tail = fck_call_n(init_pools_tail_event, 0);
    FCK_EQ(head.a0, 8, "first pool slot size");
    FCK_EQ(head.a1, 0, "first pool slot count");
    FCK_EQ(head.a2, 8, "second pool slot size");
    FCK_EQ(tail.a0, 0, "second pool slot count");
    FCK_EQ(tail.a1, 8, "third pool slot size");
    FCK_EQ(tail.a2, 0, "third pool slot count");
}

static void test_free_blit_pools(void)
{
    /* @leaf 80077088 source calls the fixed-pool deallocator once with no arguments */
    LK_FUNC("func_80077088");
    fck_log_reset();
    free_blit_pools();
    check_one_call(free_pools_event);
}

static void test_take_pad_flag(void)
{
    /* @leaf 80089DE0 source calls the flag taker once without arguments or a direct flag write */
    LK_FUNC("func_80089DE0");
    pad_vblank_flag = 0x3456;
    fck_log_reset();
    take_pad_flag();
    check_one_call(take_flag_event);
    FCK_EQ(pad_vblank_flag, 0x3456, "flag clearing belongs to the callee");
}

int main(void)
{
    test_allocate_cd_buffer();
    test_free_fragment_pool();
    test_clear_descriptors();
    test_alloc_registry();
    test_free_registry();
    test_reset_fixed_pools();
    test_free_blit_pools();
    test_take_pad_flag();
    return lk_done("leaf_cleanup_r6");
}

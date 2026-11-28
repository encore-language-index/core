// Included by runtime.c after the portable core definitions.
extern unsigned char __heap_base;

__attribute__((import_module("encore_web"), import_name("log")))
extern void encore_browser_log(int32_t channel, const char *text, size_t length);

typedef union BrowserBlock BrowserBlock;
union BrowserBlock {
    struct {
        size_t capacity;
        BrowserBlock *next;
    } free;
    max_align_t alignment;
};

static BrowserBlock *browser_free_blocks;
static uintptr_t browser_heap_end;

static bool browser_align(size_t size, size_t *result) {
    size_t mask = _Alignof(BrowserBlock) - 1;
    if (size > SIZE_MAX - mask) return false;
    *result = (size + mask) & ~mask;
    return true;
}

void *malloc(size_t size) {
    size_t capacity;
    if (!browser_align(size ? size : 1, &capacity)) return NULL;
    BrowserBlock **available = &browser_free_blocks;
    while (*available && (*available)->free.capacity < capacity) {
        available = &(*available)->free.next;
    }
    BrowserBlock *block = *available;
    if (block) {
        size_t tail = block->free.capacity - capacity;
        if (tail > sizeof(BrowserBlock)) {
            BrowserBlock *remainder = (BrowserBlock *)((unsigned char *)(block + 1) + capacity);
            remainder->free.capacity = tail - sizeof(BrowserBlock);
            remainder->free.next = block->free.next;
            *available = remainder;
            block->free.capacity = capacity;
        } else {
            *available = block->free.next;
        }
        return block + 1;
    }

    uintptr_t address = browser_heap_end;
    if (!address && !browser_align((uintptr_t)&__heap_base, &address)) return NULL;
    if (address > UINTPTR_MAX - sizeof(BrowserBlock) ||
        capacity > UINTPTR_MAX - address - sizeof(BrowserBlock)) return NULL;
    uintptr_t end = address + sizeof(BrowserBlock) + capacity;
    const size_t page_size = 65536;
    size_t needed = end / page_size + (end % page_size != 0);
    size_t pages = __builtin_wasm_memory_size(0);
    if (needed > pages && __builtin_wasm_memory_grow(0, needed - pages) == (size_t)-1)
        return NULL;
    browser_heap_end = end;
    block = (BrowserBlock *)address;
    block->free.capacity = capacity;
    return block + 1;
}

static bool browser_blocks_touch(BrowserBlock *left, BrowserBlock *right) {
    return right && (uintptr_t)(left + 1) + left->free.capacity == (uintptr_t)right;
}

static void browser_merge_next(BrowserBlock *block) {
    BrowserBlock *next = block->free.next;
    block->free.capacity += sizeof(BrowserBlock) + next->free.capacity;
    block->free.next = next->free.next;
}

void free(void *pointer) {
    if (!pointer) return;
    BrowserBlock *block = (BrowserBlock *)pointer - 1;
    BrowserBlock *previous = NULL;
    BrowserBlock **available = &browser_free_blocks;
    while (*available && (uintptr_t)*available < (uintptr_t)block) {
        previous = *available;
        available = &previous->free.next;
    }
    block->free.next = *available;
    *available = block;
    if (browser_blocks_touch(block, block->free.next)) browser_merge_next(block);
    if (previous && browser_blocks_touch(previous, block)) browser_merge_next(previous);
}

void *calloc(size_t count, size_t size) {
    if (size && count > SIZE_MAX / size) return NULL;
    void *pointer = malloc(count * size);
    if (pointer) memset(pointer, 0, count * size);
    return pointer;
}

void *realloc(void *pointer, size_t size) {
    if (!pointer) return malloc(size);
    BrowserBlock *block = (BrowserBlock *)pointer - 1;
    if (size <= block->free.capacity) return pointer;
    void *replacement = malloc(size);
    if (!replacement) return NULL;
    memcpy(replacement, pointer, block->free.capacity);
    free(pointer);
    return replacement;
}

void *memcpy(void *destination, const void *source, size_t length) {
    unsigned char *out = destination;
    const unsigned char *in = source;
    for (size_t index = 0; index < length; index++) out[index] = in[index];
    return destination;
}

void *memmove(void *destination, const void *source, size_t length) {
    if ((uintptr_t)destination <= (uintptr_t)source)
        return memcpy(destination, source, length);
    unsigned char *out = destination;
    const unsigned char *in = source;
    while (length != 0) {
        length--;
        out[length] = in[length];
    }
    return destination;
}

void *memset(void *destination, int value, size_t length) {
    unsigned char *out = destination;
    for (size_t index = 0; index < length; index++) out[index] = (unsigned char)value;
    return destination;
}

void *memchr(const void *source, int value, size_t length) {
    const unsigned char *bytes = source;
    for (size_t index = 0; index < length; index++)
        if (bytes[index] == (unsigned char)value) return (void *)(bytes + index);
    return NULL;
}

int memcmp(const void *left, const void *right, size_t length) {
    const unsigned char *a = left;
    const unsigned char *b = right;
    for (size_t index = 0; index < length; index++)
        if (a[index] != b[index]) return (int)a[index] - (int)b[index];
    return 0;
}

size_t strlen(const char *text) {
    size_t length = 0;
    while (text[length]) length++;
    return length;
}

static size_t encore_browser_digits(char *digits, uint64_t value) {
    char reversed[20];
    size_t length = 0;
    do {
        reversed[length++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);
    for (size_t index = 0; index < length; index++) digits[index] = reversed[length - index - 1];
    return length;
}

static _Noreturn void encore_browser_panic(const char *message) {
    encore_browser_log(2, message, strlen(message));
    __builtin_trap();
}

_Noreturn void abort(void) {
    encore_browser_panic("panic: Encore runtime aborted");
}

int32_t encore_io_write(int32_t channel, encore_str value) {
    encore_browser_log(channel, encore_str_data(value), encore_str_size(value));
    return 0;
}

int32_t encore_proc_exit(int32_t code) {
    (void)code;
    __builtin_trap();
}

#ifndef ENCORE_RUNTIME_BROWSER_H
#define ENCORE_RUNTIME_BROWSER_H

#include <stddef.h>

// Freestanding libc subset for the shared core runtime.
void *malloc(size_t size);
void *calloc(size_t count, size_t size);
void *realloc(void *pointer, size_t size);
void free(void *pointer);
void *memcpy(void *destination, const void *source, size_t length);
void *memmove(void *destination, const void *source, size_t length);
void *memset(void *destination, int value, size_t length);
void *memchr(const void *source, int value, size_t length);
int memcmp(const void *left, const void *right, size_t length);
size_t strlen(const char *text);
_Noreturn void abort(void);

#endif

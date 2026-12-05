#ifndef __MEM_H_
#define __MEM_H_


#include "stdint.h"
void free(void *ptr);
void *malloc(size_t size);
void *realloc(void *ptr, size_t newsize);
void *calloc(size_t num, size_t size);

void *memset(void *s, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);
int memcmp(const void *s1, const void *s2, size_t n);
void * memmove ( void * destination, const void * source, size_t num );
void * memchr ( const void * ptr, int value, size_t num);

#define RtlZeroMemory(s, n) memset(s, 0, n)

#endif
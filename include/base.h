// base.h -- what every file needs first

#ifndef BASE_H
#define BASE_H

typedef unsigned int size_t;

#define NULL 0

// assert() with the original's line, which is a number in the code: ASSERT(120, item != NULL) stood on line 120
#define ASSERT(line, expression) ((expression) ? (void) 0 : __assert(__FILE__, line, #expression))

#ifdef __cplusplus
extern "C"
#endif
void __assert(const char *file, int line, const char *expression);

// arguments of functions with ... : what the compiler's own stdarg.h has
typedef __builtin_va_list va_list;

#define va_start(list, last) __builtin_stdarg_start((list), last)
#define va_arg(list, type) __builtin_va_arg(list, type)
#define va_end(list) __builtin_va_end(list)

typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
typedef int sceVu0IVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FMATRIX[4][4] __attribute__((aligned(16)));

#ifdef __cplusplus
void *operator new(size_t size, void *place) throw();
#endif

#endif

#ifndef EE_STDARG_H
#define EE_STDARG_H
/* EE GCC variable argument ABI. Integer arguments occupy eight-byte slots. */
typedef char *va_list;
#define va_start(ap, last) ((ap) = (char *)__builtin_next_arg(last) - (8 - __builtin_args_info(1)) * 8)
#define va_arg(ap, type) (*(type *)(((ap) += 8) - 8))
#define va_end(ap) ((void)0)
#endif

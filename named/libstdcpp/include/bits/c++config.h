// Written for this project in place of the file that libstdc++'s configure makes: what the EE's C library has.
#ifndef _CPP_CPPCONFIG
#define _CPP_CPPCONFIG 1
#define __GLIBCPP__ 20020814
#define _GLIBCPP_NO_TEMPLATE_EXPORT 1
#define _GLIBCPP_HAVE_MBSTATE_T 1
#ifdef __cplusplus
typedef struct { int __count; union { unsigned int __wch; char __wchb[4]; } __value; } mbstate_t;
#endif
#define _GLIBCPP_HAVE_STRTOF 1
#define _GLIBCPP_HAVE_MODF 1
#define _GLIBCPP_HAVE_SQRTF 1
#define _GLIBCPP_HAVE_SIN 1
#define _GLIBCPP_HAVE_COS 1
#define _GLIBCPP_HAVE_TAN 1
#define _GLIBCPP_HAVE_LDEXP 1
#define _GLIBCPP_HAVE_FREXP 1
#define _GLIBCPP_HAVE_FABSF 1
#define _GLIBCPP_HAVE_FLOOR 1
#define _GLIBCPP_HAVE_CEIL 1
#define _GLIBCPP_HAVE_POW 1
#define _GLIBCPP_HAVE_LOG 1
#define _GLIBCPP_HAVE_LOG10 1
#define _GLIBCPP_HAVE_EXP 1
#define _GLIBCPP_HAVE_ATAN2 1
#define _GLIBCPP_HAVE_ATAN 1
#define _GLIBCPP_HAVE_ASIN 1
#define _GLIBCPP_HAVE_ACOS 1
#define _GLIBCPP_HAVE_SINH 1
#define _GLIBCPP_HAVE_COSH 1
#define _GLIBCPP_HAVE_TANH 1
#define _GLIBCPP_HAVE_FMOD 1
#define _GLIBCPP_VERSION "3.2"
#include <bits/os_defines.h>
#endif

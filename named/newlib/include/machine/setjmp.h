/* Written for this project: the published newlib has no buffer for the EE. Its size and alignment
   are worked out from Lua's luaD_rawrunprotected in the executable. */
#define _JBLEN 52
#define _JBTYPE unsigned int
typedef _JBTYPE jmp_buf[_JBLEN] __attribute__((aligned(16)));

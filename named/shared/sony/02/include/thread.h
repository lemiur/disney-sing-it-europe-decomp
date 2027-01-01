#ifndef THREAD_H
#define THREAD_H
#include "kernel.h"

/* Two-byte requests in the priority-zero thread's ring. */
enum { TOP_WAKE, TOP_ROTATE, TOP_SUSPEND };
enum { TOP_CAPACITY = 512, TOP_STACK_SIZE = 1024 };
enum { THREAD_LIMIT = 256, PRIORITY_LIMIT = 128 };

/* Layout recorded in thread.c. */
struct rqueue {
    int top, btm;
    struct {
        u_char type;
        u_char id;
    } que[TOP_CAPACITY];
};

int _iWakeupThread(int id);
int _iSuspendThread(int id);
u_long TimerUSec2BusClock(u_int seconds, u_int usec);
int SetTimerAlarm(u_long ticks,
                  u_long (*callback)(int, u_long, u_long, void *, void *),
                  void *argument);
#define DELAY_NO_INTERRUPTS 0x80008008
#define DELAY_NO_SEMAPHORE  0x80008003

/* Interrupt-context GetThreadId syscall, returning the ID in v0. */
#define CURRENT_ID(id) \
    __asm__("li $3, -47\n\tsyscall\n\tmove %0, $2" : "=r"(id) : : "$2", "$3", "memory")

#endif

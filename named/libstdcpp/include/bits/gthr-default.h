// Written for this project in place of GCC's gthr-single.h: a lock turns interrupts off and back on, as the executable's
// __gthread_mutex_lock and __gthread_mutex_unlock do; the variable's name is the executable's (2027-01-01).
#ifndef __gthr_single_h
#define __gthr_single_h
typedef int __gthread_mutex_t; typedef int __gthread_once_t; typedef int __gthread_key_t;
#define __GTHREAD_MUTEX_INIT 0
#define __GTHREAD_ONCE_INIT 0
static inline int __gthread_active_p(void) { return 0; }
extern "C" int DIntr(void);
extern "C" int EIntr(void);
static int interupt_was_enabled;
static inline int __gthread_mutex_lock(__gthread_mutex_t *m)
{
    (void)m;
    interupt_was_enabled = DIntr();
    return 0;
}
static inline int __gthread_mutex_unlock(__gthread_mutex_t *m)
{
    (void)m;
    if (interupt_was_enabled)
    {
        EIntr();
    }
    return 0;
}
static inline int __gthread_once(__gthread_once_t *o, void (*f)(void)) { (void)o; (void)f; return 0; }
#endif

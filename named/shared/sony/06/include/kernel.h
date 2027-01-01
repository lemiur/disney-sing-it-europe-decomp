#ifndef KERNEL_H
#define KERNEL_H

int AddDmacHandler2(int channel, int (*handler)(), int next, void *arg);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
int DIntr(void);
int EIntr(void);
void FlushCache(int operation);
int kprintf(const char *format, ...);

/* EE assembly at interrupt exit. Complete pending stores before EI. */
#define ExitHandler() __asm__("sync\n\tei" : : : "memory")

/* eekernel.h inline access to the EE global pointer (names ours). */
static inline void *get_gp(void)
{
    void *gp;
    __asm__("move %0,$gp" : "=r" (gp) : : "memory");
    return gp;
}

/* Switch to a callback's small-data area. */
static inline void set_gp(void *newgp)
{
    __asm__("move $gp,%0" : : "r" (newgp) : "memory");
}

/* Save the previous small-data base when entering a foreign callback. */
static inline void *swap_gp(void *newgp)
{
    void *oldgp;
    __asm__("move %0,$gp\n\tmove $gp,%1"
            : "=&r" (oldgp) : "r" (newgp) : "memory");
    return oldgp;
}

#endif

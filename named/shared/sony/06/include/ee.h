#ifndef EE_H
#define EE_H
typedef unsigned int u_long128 __attribute__((mode(TI)));
/* Interrupt handlers can change shared state between reads. This compiler
 * barrier emits no instructions and does not flush the EE data cache. */

#endif

/* Register names here are ours. Reads can have side effects and hardware
 * can change the value independently between two consecutive accesses. */
#ifndef EE_REGS_H
#define EE_REGS_H
#include "ee_types.h"
#define EE_REG(type, address) (*(type *)(address))
#define EE_IO(type, address) (*(type volatile *)(address))
#define D_CTRL EE_IO(u_int, 0x1000e000)
/* Write one to acknowledge a pending interrupt or toggle its mask.
 * The read between the two writes samples the controller's current mask. */
#define D_STAT_ADDR 0x1000e010
#define D_STAT EE_IO(u_int, D_STAT_ADDR)
#define D_STAT_ACK EE_REG(u_int, D_STAT_ADDR)
#define D_PCR EE_IO(u_int, 0x1000e020)
#define D_SQWC EE_IO(u_int, 0x1000e030)
#define D_RBSR EE_IO(u_int, 0x1000e040)
#define D_RBOR EE_IO(void *, 0x1000e050)
#define D_STADR EE_REG(void *, 0x1000e060)
#define D_ENABLER EE_IO(u_int, 0x1000f520)
#define D_ENABLEW EE_IO(u_int, 0x1000f590)
#define D_SUSPEND 0x10000
#define D_ENABLE 1
#define D_RESET_FLAGS 0xff1f
#define D_RESET_MASK 0xff1f0000
#define D_STS 0x30
#define D_STD 0xc0
#define D_MFD 0x0c
#define D_RELE 2
#define D_RCYC 0x300
#define D_MAX_RCYCLE 6
#define D_CHCR(chan) EE_IO(u_int, &(chan)->chcr)
#define SIO_ISR EE_IO(u_int, 0x1000f130)
#define SIO_TXFIFO EE_IO(u_char, 0x1000f180)
#define SIO_TX_FULL 0x8000
#endif

/* klib.s (.mdebug 105). EE kernel assembly entry points.
 * The kernel takes the call number in v1. A negative number selects
 * the interrupt-context entry. The assembler fills the jr delay slot. */
#define KERNEL_CALL(name, number)               \
    __asm__(".text\n\t.align 4\n\t"            \
            ".globl " #name "\n\t"             \
            ".ent " #name "\n" #name ":\n\t"   \
            "addiu $3, $0, " #number "\n\t"    \
            "syscall\n\tjr $31\n\t"            \
            ".end " #name "\n")

/* Assembly. Start the SIF DMA chain. */
KERNEL_CALL(sceSifSetDChain, 120);

/* Assembly. Start the SIF DMA chain in interrupt context. */
KERNEL_CALL(isceSifSetDChain, -120);

/* Assembly. Set a SIF register. */
KERNEL_CALL(sceSifSetReg, 121);

/* Assembly. Read a SIF register. */
KERNEL_CALL(sceSifGetReg, 122);

/* Assembly. Transfer control to the on-screen display. */
KERNEL_CALL(_ExecOSD, 123);

/* Assembly. Dispatch a DECI2 request. */
KERNEL_CALL(Deci2Call, 124);

/* Assembly. Request PlayStation mode. */
KERNEL_CALL(PSMode, 125);

/* Assembly. Query the machine type. */
KERNEL_CALL(MachineType, 126);

/* Assembly. Get the installed memory size. */
KERNEL_CALL(GetMemorySize, 127);

/* Assembly. Initialize the TLB. */
KERNEL_CALL(_InitTLB, 130);

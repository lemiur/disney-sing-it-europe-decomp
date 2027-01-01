/* diei.c. EIE is bit 16 of the COP0 Status register. */
__asm__(".text\n.set noreorder\n.equ EIE_HI,1\n");

/* EE privileged assembly. Save the old EIE bit, then issue DI and
 * synchronize until a fresh Status read confirms interrupts are off. */
__asm__(
    ".p2align 3\n.globl DIntr\n.ent DIntr\nDIntr:\n"
    "    mfc0  $3,$12\n"
    "    lui   $2,EIE_HI\n"
    "    and   $3,$3,$2\n"
    "    beqz  $3,.Ldisabled\n"
    "    sltu  $4,$0,$3\n"
    "    nop\n"
    ".Ldisable:\n"
    "    di\n"
    "    sync.p\n"
    "    mfc0  $2,$12\n"
    "    lui   $3,EIE_HI\n"
    "    and   $2,$2,$3\n"
    "    nop\n"
    "    nop\n"
    "    bnez  $2,.Ldisable\n"
    "    nop\n"
    "    jr    $31\n"
    "    move  $2,$4\n"
    ".Ldisabled:\n"
    "    move  $4,$0\n"
    "    move  $2,$4\n"
    "    jr    $31\n"
    "    nop\n"
    ".end DIntr\n"
);

/* EE privileged assembly. Return the previous EIE state and execute EI. */
__asm__(
    ".p2align 3\n.globl EIntr\n.ent EIntr\nEIntr:\n"
    "    mfc0  $2,$12\n"
    "    lui   $3,EIE_HI\n"
    "    and   $2,$2,$3\n"
    "    ei\n"
    "    jr    $31\n"
    "    sltu  $2,$0,$2\n"
    ".end EIntr\n.set reorder\n"
);

/* libvu0.c (.mdebug 116). VU0 macro mode routines.
 * The assembly loops consume their pointer and count arguments. The EE
 * wrappers do not use those arguments again after the loop. */
#include "kernel.h"
#include "vu0.h"

static char __ps2_libinfo__[16] = "PsIIlibvu0  2800";

/* VU0 assembly. Form the weighted sum of four matrix columns. */
void sceVu0ApplyMatrix(sceVu0FVECTOR out, sceVu0FMATRIX m, sceVu0FVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 16(%1)\n\t"
        "lqc2 $vf6, 32(%1)\n\t"
        "lqc2 $vf7, 48(%1)\n\t"
        "lqc2 $vf8, 0(%2)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "sqc2 $vf9, 0(%0)"
        : : "r"(out), "r"(m), "r"(v) : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Transform each column of the right matrix. */
void sceVu0MulMatrix(sceVu0FMATRIX out, sceVu0FMATRIX left, sceVu0FMATRIX right)
{
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 16(%1)\n\t"
        "lqc2 $vf6, 32(%1)\n\t"
        "lqc2 $vf7, 48(%1)\n\t"
        "li $7, 4\n\t"
        "_loopMulMatrix:\n\t"
        "lqc2 $vf8, 0(%2)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "sqc2 $vf9, 0(%0)\n\t"
        "addi $7, $7, -1\n\t"
        "addi %2, %2, 16\n\t"
        "bne $0, $7, _loopMulMatrix\n\t"
        "addi %0, %0, 16\n\t"
        ".set reorder"
        :
        : "r"(out), "r"(left), "r"(right)
        : "$7", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Cross two directions and clear W. */
void sceVu0OuterProduct(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "vopmula.xyz ACC, $vf4, $vf5\n\t"
        "vopmsub.xyz $vf6, $vf5, $vf4\n\t"
        "vsub.w $vf6, $vf6, $vf6\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(a), "r"(b)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Sum the three spatial products. */
float sceVu0InnerProduct(sceVu0FVECTOR a, sceVu0FVECTOR b)
{
    float result;
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "vmul.xyz $vf5, $vf4, $vf5\n\t"
        "vaddy.x $vf5, $vf5, $vf5y\n\t"
        "vaddz.x $vf5, $vf5, $vf5z\n\t"
        "qmfc2 $2, $vf5\n\t"
        "mtc1 $2, %0"
        : "=f"(result)
        : "r"(a), "r"(b)
        : "$2", "memory");
    if (enabled) {
        EIntr();
    }
    return result;
}

/* VU0 assembly. Divide XYZ by the length and clear W. */
void sceVu0Normalize(sceVu0FVECTOR out, sceVu0FVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "vmul.xyz $vf5, $vf4, $vf4\n\t"
        "vaddy.x $vf5, $vf5, $vf5y\n\t"
        "vaddz.x $vf5, $vf5, $vf5z\n\t"
        "vsqrt Q, $vf5x\n\t"
        "vwaitq\n\t"
        "vaddq.x $vf5, $vf0, Q\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vdiv Q, $vf0w, $vf5x\n\t"
        "vsub.xyzw $vf6, $vf0, $vf0\n\t"
        "vwaitq\n\t"
        "vmulq.xyz $vf6, $vf4, Q\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(v)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* EE multimedia assembly. Interleave words and doublewords for the transpose. */
void sceVu0TransposeMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m)
{
    int enabled = DIntr();
    __asm__(
        "lq $8, 0(%1)\n\t"
        "lq $9, 16(%1)\n\t"
        "lq $10, 32(%1)\n\t"
        "lq $11, 48(%1)\n\t"
        "pextlw $12, $9, $8\n\t"
        "pextuw $13, $9, $8\n\t"
        "pextlw $14, $11, $10\n\t"
        "pextuw $15, $11, $10\n\t"
        "pcpyld $8, $14, $12\n\t"
        "pcpyud $9, $12, $14\n\t"
        "pcpyld $10, $15, $13\n\t"
        "pcpyud $11, $13, $15\n\t"
        "sq $8, 0(%0)\n\t"
        "sq $9, 16(%0)\n\t"
        "sq $10, 32(%0)\n\t"
        "sq $11, 48(%0)"
        :
        : "r"(out), "r"(m)
        : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Transpose the rotation and negate the rotated translation. */
void sceVu0InversMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m)
{
    int enabled = DIntr();
    __asm__(
        "lq $8, 0(%1)\n\t"
        "lq $9, 16(%1)\n\t"
        "lq $10, 32(%1)\n\t"
        "lqc2 $vf4, 48(%1)\n\t"
        "vmove.xyzw $vf5, $vf4\n\t"
        "vsub.xyz $vf4, $vf4, $vf4\n\t"
        "vmove.xyzw $vf9, $vf4\n\t"
        "qmfc2 $11, $vf4\n\t"
        "pextlw $12, $9, $8\n\t"
        "pextuw $13, $9, $8\n\t"
        "pextlw $14, $11, $10\n\t"
        "pextuw $15, $11, $10\n\t"
        "pcpyld $8, $14, $12\n\t"
        "pcpyud $9, $12, $14\n\t"
        "pcpyld $10, $15, $13\n\t"
        "qmtc2 $8, $vf6\n\t"
        "qmtc2 $9, $vf7\n\t"
        "qmtc2 $10, $vf8\n\t"
        "vmulax.xyz ACC, $vf6, $vf5x\n\t"
        "vmadday.xyz ACC, $vf7, $vf5y\n\t"
        "vmaddz.xyz $vf4, $vf8, $vf5z\n\t"
        "vsub.xyz $vf4, $vf9, $vf4\n\t"
        "sq $8, 0(%0)\n\t"
        "sq $9, 16(%0)\n\t"
        "sq $10, 32(%0)\n\t"
        "sqc2 $vf4, 48(%0)"
        :
        : "r"(out), "r"(m)
        : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Divide all components by a scalar. */
void sceVu0DivVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float divisor)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf5\n\t"
        "vdiv Q, $vf0w, $vf5x\n\t"
        "vwaitq\n\t"
        "vmulq.xyzw $vf4, $vf4, Q\n\t"
        "sqc2 $vf4, 0(%0)"
        :
        : "r"(out), "r"(v), "f"(divisor)
        : "$8", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Divide XYZ by a scalar. */
void sceVu0DivVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR v, float divisor)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf5\n\t"
        "vdiv Q, $vf0w, $vf5x\n\t"
        "vwaitq\n\t"
        "vmulq.xyz $vf4, $vf4, Q\n\t"
        "sqc2 $vf4, 0(%0)"
        :
        : "r"(out), "r"(v), "f"(divisor)
        : "$8", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Blend a and b with weights t and 1-t. */
void sceVu0InterVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b, float t)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "mfc1 $8, %3\n\t"
        "qmtc2 $8, $vf6\n\t"
        "vaddw.x $vf7, $vf0, $vf0w\n\t"
        "vsub.x $vf8, $vf7, $vf6\n\t"
        "vmulax.xyzw ACC, $vf4, $vf6x\n\t"
        "vmaddx.xyzw $vf9, $vf5, $vf8x\n\t"
        "sqc2 $vf9, 0(%0)"
        :
        : "r"(out), "r"(a), "r"(b), "f"(t)
        : "$8", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Add two vectors component by component. */
void sceVu0AddVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "vadd.xyzw $vf6, $vf4, $vf5\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(a), "r"(b)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Subtract two vectors component by component. */
void sceVu0SubVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "vsub.xyzw $vf6, $vf4, $vf5\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(a), "r"(b)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Multiply two vectors component by component. */
void sceVu0MulVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "vmul.xyzw $vf6, $vf4, $vf5\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(a), "r"(b)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Scale all four components. */
void sceVu0ScaleVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float scale)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf5\n\t"
        "vmulx.xyzw $vf6, $vf4, $vf5x\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(v), "f"(scale)
        : "$8", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Add an XYZ translation to the fourth column. */
void sceVu0TransMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m, sceVu0FVECTOR offset)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%2)\n\t"
        "lqc2 $vf5, 48(%1)\n\t"
        "lq $7, 0(%1)\n\t"
        "lq $8, 16(%1)\n\t"
        "lq $9, 32(%1)\n\t"
        "vadd.xyz $vf5, $vf5, $vf4\n\t"
        "sq $7, 0(%0)\n\t"
        "sq $8, 16(%0)\n\t"
        "sq $9, 32(%0)\n\t"
        "sqc2 $vf5, 48(%0)"
        :
        : "r"(out), "r"(m), "r"(offset)
        : "$7", "$8", "$9", "memory");
    if (enabled) {
        EIntr();
    }
}

/* EE assembly. Copy one aligned quadword with LQ and SQ. */
void sceVu0CopyVector(sceVu0FVECTOR out, sceVu0FVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lq $6, 0(%1)\n\t"
        "sq $6, 0(%0)"
        :
        : "r"(out), "r"(v)
        : "$6", "memory");
    if (enabled) {
        EIntr();
    }
}

/* EE assembly. Load all four quadwords before writing the matrix. */
void sceVu0CopyMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m)
{
    int enabled = DIntr();
    __asm__(
        "lq $6, 0(%1)\n\t"
        "lq $7, 16(%1)\n\t"
        "lq $8, 32(%1)\n\t"
        "lq $9, 48(%1)\n\t"
        "sq $6, 0(%0)\n\t"
        "sq $7, 16(%0)\n\t"
        "sq $8, 32(%0)\n\t"
        "sq $9, 48(%0)"
        :
        : "r"(out), "r"(m)
        : "$6", "$7", "$8", "$9", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Convert to integers with 4 fractional bits. */
void sceVu0FTOI4Vector(sceVu0IVECTOR out, sceVu0FVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "vftoi4.xyzw $vf5, $vf4\n\t"
        "sqc2 $vf5, 0(%0)"
        :
        : "r"(out), "r"(v)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Convert to integers with 0 fractional bits. */
void sceVu0FTOI0Vector(sceVu0IVECTOR out, sceVu0FVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "vftoi0.xyzw $vf5, $vf4\n\t"
        "sqc2 $vf5, 0(%0)"
        :
        : "r"(out), "r"(v)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Convert from integers with 4 fractional bits. */
void sceVu0ITOF4Vector(sceVu0FVECTOR out, sceVu0IVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "vitof4.xyzw $vf5, $vf4\n\t"
        "sqc2 $vf5, 0(%0)"
        :
        : "r"(out), "r"(v)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Convert from integers with 0 fractional bits. */
void sceVu0ITOF0Vector(sceVu0FVECTOR out, sceVu0IVECTOR v)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "vitof0.xyzw $vf5, $vf4\n\t"
        "sqc2 $vf5, 0(%0)"
        :
        : "r"(out), "r"(v)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Rotate a single one into each diagonal position. */
void sceVu0UnitMatrix(sceVu0FMATRIX out)
{
    int enabled = DIntr();
    __asm__(
        "vsub.xyzw $vf4, $vf0, $vf0\n\t"
        "vadd.w $vf4, $vf4, $vf0\n\t"
        "vmr32.xyzw $vf5, $vf4\n\t"
        "vmr32.xyzw $vf6, $vf5\n\t"
        "vmr32.xyzw $vf7, $vf6\n\t"
        "sqc2 $vf4, 48(%0)\n\t"
        "sqc2 $vf5, 32(%0)\n\t"
        "sqc2 $vf6, 16(%0)\n\t"
        "sqc2 $vf7, 0(%0)"
        :
        : "r"(out)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* Odd powers in the sine approximation, highest first. */
static sceVu0FVECTOR S5432 = {
    2.60188699e-6f, -1.98074136e-4f, 8.3330255e-3f, -1.66666567e-1f
};

/* VU0 assembly subroutine. vf6.x holds the reduced angle, a3 the sign.
 * Evaluate the sine polynomial, then recover the other component by sqrt.
 * Return the signed pair in vf4.xy and a zero vector in vf5. */
__asm__(
    ".text\n\t"
    ".align 3\n\t"
    ".ent _sceVu0ecossin\n\t"
    "_sceVu0ecossin:\n\t"
    ".set noreorder\n\t"
    "la $8, S5432\n\t"
    "lqc2 $vf5, 0($8)\n\t"
    "vmr32.w $vf6, $vf6\n\t"
    "vaddx.x $vf4, $vf0, $vf6x\n\t"
    "vmul.x $vf6, $vf6, $vf6\n\t"
    "vmulx.yzw $vf4, $vf4, $vf0x\n\t"
    "vmulw.xyzw $vf8, $vf5, $vf6w\n\t"
    "vsub.xyzw $vf5, $vf0, $vf0\n\t"
    "vmulx.xyzw $vf8, $vf8, $vf6x\n\t"
    "vmulx.xyz $vf8, $vf8, $vf6x\n\t"
    "vaddw.x $vf4, $vf4, $vf8w\n\t"
    "vmulx.xy $vf8, $vf8, $vf6x\n\t"
    "vaddz.x $vf4, $vf4, $vf8z\n\t"
    "vmulx.x $vf8, $vf8, $vf6x\n\t"
    "vaddy.x $vf4, $vf4, $vf8y\n\t"
    "vaddx.x $vf4, $vf4, $vf8x\n\t"
    "vaddx.xy $vf4, $vf5, $vf4x\n\t"
    "vmul.x $vf7, $vf4, $vf4\n\t"
    "vsubx.w $vf7, $vf0, $vf7x\n\t"
    "vsqrt Q, $vf7w\n\t"
    "vwaitq\n\t"
    "bnez $7, _ecossin_01\n\t"
    "vaddq.x $vf7, $vf0, Q\n\t"
    "b _ecossin_02\n\t"
    "vaddx.x $vf4, $vf5, $vf7x\n\t"
    "_ecossin_01:\n\t"
    "vsubx.x $vf4, $vf5, $vf7x\n\t"
    "_ecossin_02:\n\t"
    "jr $31\n\t"
    "nop\n\t"
    ".set reorder\n\t"
    ".end _sceVu0ecossin\n");

/* The axis routines use pi/2 - |angle| to get cosine from the sine
 * polynomial. Save the link in a2 while calling the VU helper. */

/* VU0 assembly. Rotate all four columns about Z. */
void sceVu0RotMatrixZ(sceVu0FMATRIX out, sceVu0FMATRIX m, float angle)
{
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "mtc1 $0, $f0\n\t"
        "c.lt.s %2, $f0\n\t"
        "li.s $f0, 1.57079632679\n\t"
        "bc1f _RotMatrixZ_01\n\t"
        "nop\n\t"
        "add.s %2, $f0, %2\n\t"
        "j _RotMatrixZ_02\n\t"
        "li $7, 1\n\t"
        "_RotMatrixZ_01:\n\t"
        "sub.s %2, $f0, %2\n\t"
        "move $7, $0\n\t"
        "_RotMatrixZ_02:\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf6\n\t"
        "move $6, $31\n\t"
        "jal _sceVu0ecossin\n\t"
        "nop\n\t"
        "move $31, $6\n\t"
        "vmove.xyzw $vf6, $vf5\n\t"
        "vmove.xyzw $vf7, $vf5\n\t"
        "vmove.xyzw $vf9, $vf0\n\t"
        "vsub.xyz $vf9, $vf9, $vf9\n\t"
        "vmr32.xyzw $vf8, $vf9\n\t"
        "vsub.zw $vf4, $vf4, $vf4\n\t"
        "vaddx.y $vf6, $vf5, $vf4x\n\t"
        "vaddy.x $vf6, $vf5, $vf4y\n\t"
        "vsubx.x $vf7, $vf5, $vf4x\n\t"
        "vaddy.y $vf7, $vf5, $vf4y\n\t"
        "li $7, 4\n\t"
        "_loopRotMatrixZ:\n\t"
        "lqc2 $vf4, 0(%1)\n\t"
        "vmulax.xyzw ACC, $vf6, $vf4x\n\t"
        "vmadday.xyzw ACC, $vf7, $vf4y\n\t"
        "vmaddaz.xyzw ACC, $vf8, $vf4z\n\t"
        "vmaddw.xyzw $vf5, $vf9, $vf4w\n\t"
        "sqc2 $vf5, 0(%0)\n\t"
        "addi $7, $7, -1\n\t"
        "addi %1, %1, 16\n\t"
        "bne $0, $7, _loopRotMatrixZ\n\t"
        "addi %0, %0, 16\n\t"
        ".set reorder"
        : "+r"(out), "+r"(m), "+f"(angle), "=m"(*out)
        :
        : "$6", "$7", "$8", "$f0", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Rotate all four columns about X. */
void sceVu0RotMatrixX(sceVu0FMATRIX out, sceVu0FMATRIX m, float angle)
{
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "mtc1 $0, $f0\n\t"
        "c.lt.s %2, $f0\n\t"
        "li.s $f0, 1.57079632679\n\t"
        "bc1f _RotMatrixX_01\n\t"
        "nop\n\t"
        "add.s %2, $f0, %2\n\t"
        "j _RotMatrixX_02\n\t"
        "li $7, 1\n\t"
        "_RotMatrixX_01:\n\t"
        "sub.s %2, $f0, %2\n\t"
        "move $7, $0\n\t"
        "_RotMatrixX_02:\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf6\n\t"
        "move $6, $31\n\t"
        "jal _sceVu0ecossin\n\t"
        "nop\n\t"
        "move $31, $6\n\t"
        "vmove.xyzw $vf6, $vf5\n\t"
        "vmove.xyzw $vf7, $vf5\n\t"
        "vmove.xyzw $vf8, $vf5\n\t"
        "vmove.xyzw $vf9, $vf5\n\t"
        "vaddw.x $vf6, $vf5, $vf0w\n\t"
        "vaddw.w $vf9, $vf5, $vf0w\n\t"
        "vsub.zw $vf4, $vf4, $vf4\n\t"
        "vaddx.z $vf7, $vf5, $vf4x\n\t"
        "vaddy.y $vf7, $vf5, $vf4y\n\t"
        "vsubx.y $vf8, $vf5, $vf4x\n\t"
        "vaddy.z $vf8, $vf5, $vf4y\n\t"
        "li $7, 4\n\t"
        "_loopRotMatrixX:\n\t"
        "lqc2 $vf4, 0(%1)\n\t"
        "vmulax.xyzw ACC, $vf6, $vf4x\n\t"
        "vmadday.xyzw ACC, $vf7, $vf4y\n\t"
        "vmaddaz.xyzw ACC, $vf8, $vf4z\n\t"
        "vmaddw.xyzw $vf5, $vf9, $vf4w\n\t"
        "sqc2 $vf5, 0(%0)\n\t"
        "addi $7, $7, -1\n\t"
        "addi %1, %1, 16\n\t"
        "bne $0, $7, _loopRotMatrixX\n\t"
        "addi %0, %0, 16\n\t"
        ".set reorder"
        : "+r"(out), "+r"(m), "+f"(angle), "=m"(*out)
        :
        : "$6", "$7", "$8", "$f0", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Rotate all four columns about Y. */
void sceVu0RotMatrixY(sceVu0FMATRIX out, sceVu0FMATRIX m, float angle)
{
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "mtc1 $0, $f0\n\t"
        "c.lt.s %2, $f0\n\t"
        "li.s $f0, 1.57079632679\n\t"
        "bc1f _RotMatrixY_01\n\t"
        "nop\n\t"
        "add.s %2, $f0, %2\n\t"
        "j _RotMatrixY_02\n\t"
        "li $7, 1\n\t"
        "_RotMatrixY_01:\n\t"
        "sub.s %2, $f0, %2\n\t"
        "move $7, $0\n\t"
        "_RotMatrixY_02:\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf6\n\t"
        "move $6, $31\n\t"
        "jal _sceVu0ecossin\n\t"
        "nop\n\t"
        "move $31, $6\n\t"
        "vmove.xyzw $vf6, $vf5\n\t"
        "vmove.xyzw $vf7, $vf5\n\t"
        "vmove.xyzw $vf8, $vf5\n\t"
        "vmove.xyzw $vf9, $vf5\n\t"
        "vaddw.y $vf7, $vf5, $vf0w\n\t"
        "vaddw.w $vf9, $vf5, $vf0w\n\t"
        "vsub.zw $vf4, $vf4, $vf4\n\t"
        "vsubx.z $vf6, $vf5, $vf4x\n\t"
        "vaddy.x $vf6, $vf5, $vf4y\n\t"
        "vaddx.x $vf8, $vf5, $vf4x\n\t"
        "vaddy.z $vf8, $vf5, $vf4y\n\t"
        "li $7, 4\n\t"
        "_loopRotMatrixY:\n\t"
        "lqc2 $vf4, 0(%1)\n\t"
        "vmulax.xyzw ACC, $vf6, $vf4x\n\t"
        "vmadday.xyzw ACC, $vf7, $vf4y\n\t"
        "vmaddaz.xyzw ACC, $vf8, $vf4z\n\t"
        "vmaddw.xyzw $vf5, $vf9, $vf4w\n\t"
        "sqc2 $vf5, 0(%0)\n\t"
        "addi $7, $7, -1\n\t"
        "addi %1, %1, 16\n\t"
        "bne $0, $7, _loopRotMatrixY\n\t"
        "addi %0, %0, 16\n\t"
        ".set reorder"
        : "+r"(out), "+r"(m), "+f"(angle), "=m"(*out)
        :
        : "$6", "$7", "$8", "$f0", "memory");
    if (enabled) {
        EIntr();
    }
}

/* Apply the Euler rotations in Z, Y, X order. */
void sceVu0RotMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m, sceVu0FVECTOR rot)
{
    sceVu0RotMatrixZ(out, m, rot[2]);
    sceVu0RotMatrixY(out, out, rot[1]);
    sceVu0RotMatrixX(out, out, rot[0]);
}

/* VU0 assembly. Limit each component to the given interval. */
void sceVu0ClampVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float low, float high)
{
    int enabled = DIntr();
    __asm__(
        "mfc1 $8, %2\n\t"
        "mfc1 $9, %3\n\t"
        "lqc2 $vf6, 0(%1)\n\t"
        "qmtc2 $8, $vf4\n\t"
        "qmtc2 $9, $vf5\n\t"
        "vmaxx.xyzw $vf6, $vf6, $vf4x\n\t"
        "vminix.xyzw $vf6, $vf6, $vf5x\n\t"
        "sqc2 $vf6, 0(%0)"
        :
        : "r"(out), "r"(v), "f"(low), "f"(high)
        : "$8", "$9", "memory");
    if (enabled) {
        EIntr();
    }
}

/* Build an orthonormal camera frame and invert it for world-to-view use. */
void sceVu0CameraMatrix(sceVu0FMATRIX out, sceVu0FVECTOR position,
                        sceVu0FVECTOR forward, sceVu0FVECTOR up)
{
    sceVu0FMATRIX frame;
    sceVu0FVECTOR right;

    sceVu0UnitMatrix(frame);
    sceVu0OuterProduct(right, up, forward);
    sceVu0Normalize(frame[0], right);
    sceVu0Normalize(frame[2], forward);
    sceVu0OuterProduct(frame[1], frame[2], frame[0]);
    sceVu0TransMatrix(frame, frame, position);
    sceVu0InversMatrix(out, frame);
}

/* Arrange three normalized directions pointing back toward the lights. */
void sceVu0NormalLightMatrix(sceVu0FMATRIX m, sceVu0FVECTOR l0,
                             sceVu0FVECTOR l1, sceVu0FVECTOR l2)
{
    sceVu0FVECTOR direction;

    sceVu0ScaleVector(direction, l0, -1.0f);
    sceVu0Normalize(m[0], direction);
    sceVu0ScaleVector(direction, l1, -1.0f);
    sceVu0Normalize(m[1], direction);
    sceVu0ScaleVector(direction, l2, -1.0f);
    sceVu0Normalize(m[2], direction);
    m[3][0] = m[3][1] = m[3][2] = 0.0f;
    m[3][3] = 1.0f;
    sceVu0TransposeMatrix(m, m);
}

/* Pack three light colors and the ambient term as columns. */
void sceVu0LightColorMatrix(sceVu0FMATRIX m, sceVu0FVECTOR color0,
                            sceVu0FVECTOR color1, sceVu0FVECTOR color2,
                            sceVu0FVECTOR ambient)
{
    sceVu0CopyVector(m[0], color0);
    sceVu0CopyVector(m[1], color1);
    sceVu0CopyVector(m[2], color2);
    sceVu0CopyVector(m[3], ambient);
}

/* Compose perspective projection with viewport and depth scaling. */
void sceVu0ViewScreenMatrix(sceVu0FMATRIX m, float scrz, float ax, float ay,
                            float cx, float cy, float zmin, float zmax,
                            float nearz, float farz)
{
    sceVu0FMATRIX screen;
    float cz = (-zmax * nearz + zmin * farz) / (-nearz + farz);
    float az = farz * nearz * (-zmin + zmax) / (-nearz + farz);

    sceVu0UnitMatrix(m);
    m[0][0] = scrz;
    m[1][1] = scrz;
    m[2][2] = 0.0f;
    m[3][3] = 0.0f;
    m[2][3] = m[3][2] = 1.0f;
    sceVu0UnitMatrix(screen);
    screen[0][0] = ax;
    screen[1][1] = ay;
    screen[2][2] = az;
    screen[3][0] = cx;
    screen[3][1] = cy;
    screen[3][2] = cz;
    sceVu0MulMatrix(m, screen, m);
}

/* Project onto ax + by + cz = 1 from a point or along a direction. */
void sceVu0DropShadowMatrix(sceVu0FMATRIX m, sceVu0FVECTOR light,
                            float a, float b, float c, int point)
{
    if (point) {
        float x = light[0], y = light[1], z = light[2];
        float dot = a * x + b * y + c * z;
        float d = 1.0f - dot;
        m[0][0] = a * x + d;
        m[1][0] = b * x;
        m[2][0] = c * x;
        m[3][0] = -x;
        m[0][1] = a * y;
        m[1][1] = b * y + d;
        m[2][1] = c * y;
        m[3][1] = -y;
        m[0][2] = a * z;
        m[1][2] = b * z;
        m[2][2] = c * z + d;
        m[3][2] = -z;
        m[0][3] = a;
        m[1][3] = b;
        m[2][3] = c;
        m[3][3] = d - 1.0f;
    } else {
        float x = light[0], y = light[1], z = light[2];
        float dot = a * x + b * y + c * z;
        float scale = -1.0f / dot;
        m[0][0] = scale * (a * x - dot);
        m[1][0] = scale * (b * x);
        m[2][0] = scale * (c * x);
        m[3][0] = scale * -x;
        m[0][1] = scale * (a * y);
        m[1][1] = scale * (b * y - dot);
        m[2][1] = scale * (c * y);
        m[3][1] = scale * -y;
        m[0][2] = scale * (a * z);
        m[1][2] = scale * (b * z);
        m[2][2] = scale * (c * z - dot);
        m[3][2] = scale * -z;
        m[0][3] = 0.0f;
        m[1][3] = 0.0f;
        m[2][3] = 0.0f;
        m[3][3] = scale * -dot;
    }
}

/* VU0 assembly. Transform vertices, divide by W and convert to screen units. */
void sceVu0RotTransPersN(sceVu0IVECTOR *out, sceVu0FMATRIX m, sceVu0FVECTOR *vertices, int count, int mode)
{
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 16(%1)\n\t"
        "lqc2 $vf6, 32(%1)\n\t"
        "lqc2 $vf7, 48(%1)\n\t"
        "_rotTPN_loop:\n\t"
        "lqc2 $vf8, 0(%2)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "vdiv Q, $vf0w, $vf9w\n\t"
        "vwaitq\n\t"
        "vmulq.xyz $vf9, $vf9, Q\n\t"
        "beqz %4, _rotTPN\n\t"
        "vftoi4.xyzw $vf10, $vf9\n\t"
        "vftoi0.zw $vf10, $vf9\n\t"
        "_rotTPN:\n\t"
        "sqc2 $vf10, 0(%0)\n\t"
        "addi %3, %3, -1\n\t"
        "addi %2, %2, 16\n\t"
        "bne $0, %3, _rotTPN_loop\n\t"
        "addi %0, %0, 16\n\t"
        ".set reorder"
        :
        : "r"(out), "r"(m), "r"(vertices), "r"(count), "r"(mode)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Transform a vertex, divide by W and convert to screen units. */
void sceVu0RotTransPers(sceVu0IVECTOR out, sceVu0FMATRIX m, sceVu0FVECTOR vertex, int mode)
{
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 16(%1)\n\t"
        "lqc2 $vf6, 32(%1)\n\t"
        "lqc2 $vf7, 48(%1)\n\t"
        "lqc2 $vf8, 0(%2)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "vdiv Q, $vf0w, $vf9w\n\t"
        "vwaitq\n\t"
        "vmulq.xyz $vf9, $vf9, Q\n\t"
        "beqz %3, _rotTP\n\t"
        "vftoi4.xyzw $vf10, $vf9\n\t"
        "vftoi0.zw $vf10, $vf9\n\t"
        "_rotTP:\n\t"
        "sqc2 $vf10, 0(%0)\n\t"
        ".set reorder"
        :
        : "r"(out), "r"(m), "r"(vertex), "r"(mode)
        : "memory");
    if (enabled) {
        EIntr();
    }
}

/* Copy the spatial components, leaving the destination W alone. */
void sceVu0CopyVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR v)
{
    out[0] = v[0];
    out[1] = v[1];
    out[2] = v[2];
}

/* VU0 assembly. Blend XYZ and preserve the first vector W. */
void sceVu0InterVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b, float t)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "lqc2 $vf5, 0(%2)\n\t"
        "mfc1 $8, %3\n\t"
        "qmtc2 $8, $vf6\n\t"
        "vmove.w $vf9, $vf4\n\t"
        "vaddw.x $vf7, $vf0, $vf0w\n\t"
        "vsub.x $vf8, $vf7, $vf6\n\t"
        "vmulax.xyz ACC, $vf4, $vf6x\n\t"
        "vmaddx.xyz $vf9, $vf5, $vf8x\n\t"
        "sqc2 $vf9, 0(%0)"
        :
        : "r"(out), "r"(a), "r"(b), "f"(t)
        : "$8", "memory");
    if (enabled) {
        EIntr();
    }
}

/* VU0 assembly. Scale XYZ while preserving W. */
void sceVu0ScaleVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR v, float scale)
{
    int enabled = DIntr();
    __asm__(
        "lqc2 $vf4, 0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf5\n\t"
        "vmulx.xyz $vf4, $vf4, $vf5x\n\t"
        "sqc2 $vf4, 0(%0)"
        :
        : "r"(out), "r"(v), "f"(scale)
        : "$8", "memory");
    if (enabled) {
        EIntr();
    }
}

/* The packed screen limit holds two copies of 4096.0f. Bits 6 and 7
 * of the VU status register accumulate zero and sign across the tests. */

/* VU0 assembly. Check one vertex against the screen bounds. */
int sceVu0ClipScreen(sceVu0FVECTOR v)
{
    unsigned int result;
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "vsub.xyzw $vf4, $vf0, $vf0\n\t"
        "lui %0, 0x4580\n\t"
        "dsll %0, %0, 16\n\t"
        "ori %0, %0, 0x4580\n\t"
        "dsll %0, %0, 16\n\t"
        "lqc2 $vf7, 0(%1)\n\t"
        "qmtc2 %0, $vf6\n\t"
        "ctc2 $0, $vi16\n\t"
        "vsub.xyw $vf5, $vf7, $vf4\n\t"
        "vsub.xy $vf5, $vf6, $vf7\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "cfc2 %0, $vi16\n\t"
        "andi %0, %0, 0xc0\n\t"
        ".set reorder"
        : "=&r"(result)
        : "r"(v)
        : "memory");
    if (enabled) {
        EIntr();
    }
    return result;
}

/* VU0 assembly. Check three vertices against the screen bounds. */
int sceVu0ClipScreen3(sceVu0FVECTOR a, sceVu0FVECTOR b, sceVu0FVECTOR c)
{
    unsigned int result;
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "vsub.xyzw $vf4, $vf0, $vf0\n\t"
        "lui %0, 0x4580\n\t"
        "dsll %0, %0, 16\n\t"
        "ori %0, %0, 0x4580\n\t"
        "dsll %0, %0, 16\n\t"
        "lqc2 $vf6, 0(%1)\n\t"
        "lqc2 $vf8, 0(%2)\n\t"
        "lqc2 $vf9, 0(%3)\n\t"
        "qmtc2 %0, $vf7\n\t"
        "ctc2 $0, $vi16\n\t"
        "vsub.xyw $vf5, $vf6, $vf4\n\t"
        "vsub.xy $vf5, $vf7, $vf6\n\t"
        "vsub.xyw $vf5, $vf8, $vf4\n\t"
        "vsub.xy $vf5, $vf7, $vf8\n\t"
        "vsub.xyw $vf5, $vf9, $vf4\n\t"
        "vsub.xy $vf5, $vf7, $vf9\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "cfc2 %0, $vi16\n\t"
        "andi %0, %0, 0xc0\n\t"
        ".set reorder"
        : "=&r"(result)
        : "r"(a), "r"(b), "r"(c)
        : "memory");
    if (enabled) {
        EIntr();
    }
    return result;
}

/* VU0 assembly. Return one if every projected vertex is clipped.
 * The loop prefetches the next vertex before testing for completion. */
int sceVu0ClipAll(sceVu0FVECTOR lower, sceVu0FVECTOR upper, sceVu0FMATRIX m, sceVu0FVECTOR *vertices, int count)
{
    unsigned int result;
    int enabled = DIntr();
    __asm__(
        ".set noreorder\n\t"
        "lqc2 $vf8, 0(%4)\n\t"
        "lqc2 $vf4, 0(%3)\n\t"
        "lqc2 $vf5, 16(%3)\n\t"
        "lqc2 $vf6, 32(%3)\n\t"
        "lqc2 $vf7, 48(%3)\n\t"
        "lqc2 $vf9, 0(%1)\n\t"
        "lqc2 $vf10, 0(%2)\n\t"
        "lqc2 $vf11, 0(%1)\n\t"
        "lqc2 $vf12, 0(%2)\n\t"
        "loop_clip_all:\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf8, $vf7, $vf8w\n\t"
        "vmulw.xyz $vf11, $vf9, $vf8w\n\t"
        "vmulw.xyz $vf12, $vf10, $vf8w\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "ctc2 $0, $vi16\n\t"
        "vsub.xyw $vf11, $vf8, $vf11\n\t"
        "vsub.xyw $vf12, $vf12, $vf8\n\t"
        "vmove.w $vf11, $vf9\n\t"
        "vmove.w $vf12, $vf10\n\t"
        "vnop\n\t"
        "addi %4, %4, 16\n\t"
        "lqc2 $vf8, 0(%4)\n\t"
        "addi %5, %5, -1\n\t"
        "cfc2 %0, $vi16\n\t"
        "andi %0, %0, 0xc0\n\t"
        "beqz %0, end_clip_all\n\t"
        "nop\n\t"
        "bne $0, %5, loop_clip_all\n\t"
        "nop\n\t"
        "addi %0, $0, 1\n\t"
        "end_clip_all:\n\t"
        ".set reorder"
        : "=&r"(result)
        : "r"(lower), "r"(upper), "r"(m), "r"(vertices), "r"(count)
        : "memory");
    if (enabled) {
        EIntr();
    }
    return result;
}

/* Reset VIF0 and VU0, then feed the initial VIF commands to the FIFO.
 * Assembly accesses FBRST and the memory-mapped device registers. */
void sceVpu0Reset(void)
{
    /* STCYCL, STMASK with its mask word, STMOD, ITOP, then NOPs. */
    static u_int init_vif_regs[8] __attribute__((aligned(16))) = {
        0x01000404, 0x20000000, 0, 0x05000000, 0x04000000, 0, 0, 0
    };
    int enabled = DIntr();

    /* Clear VIF error and mark, reset VIF, then reset the vector unit. */
    __asm__(
        "lui $3, 0x1000\n\t"
        "lui $4, 0x1000\n\t"
        "ori $3, $3, 0x3830\n\t"
        "ori $4, $4, 0x3820\n\t"
        "sw $0, 0($3)\n\t"
        "lui $5, 0x1000\n\t"
        "sw $0, 0($4)\n\t"
        "ori $5, $5, 0x3810\n\t"
        "li $3, 1\n\t"
        "sw $3, 0($5)\n\t"
        ".set noreorder\n\t"
        "cfc2 $8, $vi28\n\t"
        "ori $8, $8, 2\n\t"
        "ctc2 $8, $vi28\n\t"
        "sync.p\n\t"
        ".set reorder"
        : : : "$3", "$4", "$5", "$8", "memory");
    /* Send the two command quadwords to the same VIF0 FIFO port. */
    __asm__(
        "lui $5, %%hi(%0)\n\t"
        "lui $6, 0x1000\n\t"
        "addiu $5, $5, %%lo(%0)\n\t"
        "ori $6, $6, 0x4000\n\t"
        "lq $3, 0($5)\n\t"
        "sq $3, 0($6)\n\t"
        "lq $4, 16($5)\n\t"
        "sq $4, 0($6)"
        : : "i"(init_vif_regs) : "$3", "$4", "$5", "$6", "memory");
    if (enabled) {
        EIntr();
    }
}

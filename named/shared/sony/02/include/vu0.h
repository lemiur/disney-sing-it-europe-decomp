#ifndef VU0_H
#define VU0_H

/* Aligned EE vector types from types.h. */
typedef int sceVu0IVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FMATRIX[4][4] __attribute__((aligned(16)));

/* Signatures from library.h where available. Additional names and
 * argument types are inferred from the EE register convention. */
void sceVu0ApplyMatrix(sceVu0FVECTOR out, sceVu0FMATRIX m, sceVu0FVECTOR v);
void sceVu0MulMatrix(sceVu0FMATRIX out, sceVu0FMATRIX left, sceVu0FMATRIX right);
void sceVu0OuterProduct(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b);
float sceVu0InnerProduct(sceVu0FVECTOR a, sceVu0FVECTOR b);
void sceVu0Normalize(sceVu0FVECTOR out, sceVu0FVECTOR v);
void sceVu0TransposeMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m);
void sceVu0InversMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m);
void sceVu0DivVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float divisor);
void sceVu0DivVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR v, float divisor);
void sceVu0InterVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b, float t);
void sceVu0AddVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b);
void sceVu0SubVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b);
void sceVu0MulVector(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b);
void sceVu0ScaleVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float scale);
void sceVu0TransMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m, sceVu0FVECTOR offset);
void sceVu0CopyVector(sceVu0FVECTOR out, sceVu0FVECTOR v);
void sceVu0CopyMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m);
void sceVu0FTOI4Vector(sceVu0IVECTOR out, sceVu0FVECTOR v);
void sceVu0FTOI0Vector(sceVu0IVECTOR out, sceVu0FVECTOR v);
void sceVu0ITOF4Vector(sceVu0FVECTOR out, sceVu0IVECTOR v);
void sceVu0ITOF0Vector(sceVu0FVECTOR out, sceVu0IVECTOR v);
void sceVu0UnitMatrix(sceVu0FMATRIX out);
void sceVu0RotMatrixZ(sceVu0FMATRIX out, sceVu0FMATRIX m, float angle);
void sceVu0RotMatrixX(sceVu0FMATRIX out, sceVu0FMATRIX m, float angle);
void sceVu0RotMatrixY(sceVu0FMATRIX out, sceVu0FMATRIX m, float angle);
void sceVu0RotMatrix(sceVu0FMATRIX out, sceVu0FMATRIX m, sceVu0FVECTOR rot);
void sceVu0ClampVector(sceVu0FVECTOR out, sceVu0FVECTOR v, float low, float high);
void sceVu0CameraMatrix(sceVu0FMATRIX out, sceVu0FVECTOR position,
                        sceVu0FVECTOR forward, sceVu0FVECTOR up);
void sceVu0NormalLightMatrix(sceVu0FMATRIX m, sceVu0FVECTOR l0,
                             sceVu0FVECTOR l1, sceVu0FVECTOR l2);
void sceVu0LightColorMatrix(sceVu0FMATRIX m, sceVu0FVECTOR color0,
                            sceVu0FVECTOR color1, sceVu0FVECTOR color2,
                            sceVu0FVECTOR ambient);
void sceVu0ViewScreenMatrix(sceVu0FMATRIX m, float scrz, float ax, float ay,
                            float cx, float cy, float zmin, float zmax,
                            float nearz, float farz);
void sceVu0DropShadowMatrix(sceVu0FMATRIX m, sceVu0FVECTOR light,
                            float a, float b, float c, int point);
void sceVu0RotTransPersN(sceVu0IVECTOR *out, sceVu0FMATRIX m, sceVu0FVECTOR *vertices, int count, int mode);
void sceVu0RotTransPers(sceVu0IVECTOR out, sceVu0FMATRIX m, sceVu0FVECTOR vertex, int mode);
void sceVu0CopyVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR v);
void sceVu0InterVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR a, sceVu0FVECTOR b, float t);
void sceVu0ScaleVectorXYZ(sceVu0FVECTOR out, sceVu0FVECTOR v, float scale);
int sceVu0ClipScreen(sceVu0FVECTOR v);
int sceVu0ClipScreen3(sceVu0FVECTOR a, sceVu0FVECTOR b, sceVu0FVECTOR c);
int sceVu0ClipAll(sceVu0FVECTOR lower, sceVu0FVECTOR upper, sceVu0FMATRIX m, sceVu0FVECTOR *vertices, int count);
void sceVpu0Reset(void);

#endif

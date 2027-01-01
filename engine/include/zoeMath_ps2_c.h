// zoeMath_ps2_c.h -- the PS2 forms of the vector and matrix inline functions

#ifndef ENGINE_ZOEMATH_PS2_C_H
#define ENGINE_ZOEMATH_PS2_C_H

#include "game.h"

namespace zoeMath
{

/*
================
vector3::vector3

Sets all four parts to zero
================
*/
inline vector3::vector3()
{
    for (int i = 0; i < 4; i++)
    {
        mImpl[i] = 0.0f;
    }
}

/*
================
vector3::vector3
================
*/
inline vector3::vector3(const vector3 &v)
{
    *this = v;
}

/*
================
vector3::operator=

Copies all four parts
================
*/
inline vector3 &vector3::operator=(const vector3 &rhs)
{
    for (int i = 0; i < 4; i++)
    {
        mImpl[i] = rhs.mImpl[i];
    }

    return *this;
}

/*
================
vector3::GetX
================
*/
inline float vector3::GetX() const
{
    return mImpl[0];
}

/*
================
vector3::GetY
================
*/
inline float vector3::GetY() const
{
    return mImpl[1];
}

/*
================
vector3::GetZ
================
*/
inline float vector3::GetZ() const
{
    return mImpl[2];
}

/*
================
vector3::SetX
================
*/
inline void vector3::SetX(float val)
{
    mImpl[0] = val;
}

/*
================
vector3::SetY
================
*/
inline void vector3::SetY(float val)
{
    mImpl[1] = val;
}

/*
================
vector3::SetZ
================
*/
inline void vector3::SetZ(float val)
{
    mImpl[2] = val;
}

/*
================
vector3::SetXYZ

Sets x, y and z and leaves the fourth part as it is
================
*/
inline void vector3::SetXYZ(float x, float y, float z)
{
    mImpl[0] = x;
    mImpl[1] = y;
    mImpl[2] = z;
}

/*
================
Add

Adds the two vectors with the vector unit
================
*/
inline void Add(vector3 &out, const vector3 &_v1, const vector3 &_v2)
{
    vector3 &v1 = const_cast<vector3 &>(_v1);
    vector3 &v2 = const_cast<vector3 &>(_v2);
    sceVu0AddVector(out.mImpl, v1.mImpl, v2.mImpl);
}

/*
================
Scale
================
*/
inline void Scale(vector3 &out, vector3 &in, float val)
{
    sceVu0ScaleVector(out.mImpl, in.mImpl, val);
}

/*
================
Matrix44::Matrix44
================
*/
inline Matrix44::Matrix44()
{
}

/*
================
Matrix44::Identity
================
*/
inline void Matrix44::Identity()
{
    sceVu0UnitMatrix(mImpl);
}

/*
================
Matrix44::Translate

Multiplies the matrix by a translation by this vector
================
*/
inline void Matrix44::Translate(const vector3 &zoeVec)
{
    sceVu0FVECTOR v;
    memcpy(v, &zoeVec, sizeof(v));

    sceVu0FMATRIX translation;
    sceVu0UnitMatrix(translation);
    sceVu0TransMatrix(translation, translation, v);

    sceVu0MulMatrix(mImpl, mImpl, translation);
}

/*
================
Matrix44::Translate

Multiplies the matrix by a translation by x, y and z
================
*/
inline void Matrix44::Translate(float x, float y, float z)
{
    vector3 v(x, y, z);
    Translate(v);
}

/*
================
Matrix44::RotateZ

Brings the angle down to pi at most and multiplies the matrix by a rotation about z
================
*/
inline void Matrix44::RotateZ(float rad)
{
    while (rad > 3.141592653589793)
    {
        rad -= 6.283185307179586;
    }

    sceVu0FMATRIX m;
    sceVu0UnitMatrix(m);
    sceVu0RotMatrixZ(m, m, rad);
    sceVu0MulMatrix(mImpl, mImpl, m);
}

/*
================
Matrix44::GetTranslation

Returns the x, y and z of the last row
================
*/
inline vector3 Matrix44::GetTranslation() const
{
    const float *f = mImpl[3];
    vector3 zoeVec;
    zoeVec.SetXYZ(f[0], f[1], f[2]);

    return zoeVec;
}

/*
================
operator*

Transforms the vector by the matrix. It overwrites the vector that it is given
================
*/
static vector3 operator*(const Matrix44 &m, const vector3 &v)
{
    sceVu0FVECTOR *vector = (sceVu0FVECTOR *)&v;
    sceVu0FMATRIX *mat = (sceVu0FMATRIX *)&m;

    sceVu0ApplyMatrix(*vector, *mat, *vector);

    vector3 vec;
    // BUG: takes the x of three vectors in a row, not x, y and z of the result
    vec = vector3(vector[0][0], vector[1][0], vector[2][0]);

    return vec;
}

}

#endif

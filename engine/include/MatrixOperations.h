// MatrixOperations.h -- push and pop of the projection matrix

#ifndef ENGINE_MATRIXOPERATIONS_H
#define ENGINE_MATRIXOPERATIONS_H

#include "game.h"

/*
================
PushPerspectiveMatrix

Puts a perspective projection on the stack of projection matrices and leaves the matrix mode as it was
================
*/
static void PushPerspectiveMatrix(float fovy, float aspect, float zNear, float zFar)
{
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlPerspective(fovy, aspect, zNear, zFar);
    zoeGlMatrixMode(prev);
    zoeGlUpdateMatrix();
}

/*
================
PushOrthographicMatrix

Puts an orthographic projection on the stack of projection matrices and leaves the matrix mode as it was
================
*/
static void PushOrthographicMatrix(float left, float right, float bottom, float top, float zNear, float zFar)
{
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlOrtho(left, right, bottom, top, zNear, zFar);
    zoeGlMatrixMode(prev);
    zoeGlUpdateMatrix();
}

/*
================
PopProjectionMatrix

Takes the top projection matrix off the stack and leaves the matrix mode as it was
================
*/
static void PopProjectionMatrix()
{
    int prev = zoeGlGetMatrixMode();
    zoeGlMatrixMode(1);
    zoeGlPopMatrix();
    zoeGlMatrixMode(prev);
    zoeGlUpdateMatrix();
}

#endif

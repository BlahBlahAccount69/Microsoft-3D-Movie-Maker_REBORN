/* Copyright (c) Microsoft Corporation.
   Licensed under the MIT License. */

/*
 * OpenGL interpolation helpers.
 *
 * This module is deliberately independent of BRender types. It provides
 * the CPU-side equivalent of MOVIE3D.VERT's previous/current vertex blend,
 * for renderer integration, bounds work and deterministic testing.
 */

#ifndef OPENGLMATH_H
#define OPENGLMATH_H

struct OPENGLVECTOR3
{
    float x;
    float y;
    float z;
};

struct OPENGLVERTEX
{
    OPENGLVECTOR3 position;
    OPENGLVECTOR3 normal;
};

/* Alpha is clamped to [0, 1]. The output may alias either input. */
void OpenGLInterpolateVector3(
    const OPENGLVECTOR3 *previous,
    const OPENGLVECTOR3 *current,
    float alpha,
    OPENGLVECTOR3 *result);

/* Interpolates position and smoothly blends then normalises the normal. */
void OpenGLInterpolateVertex(
    const OPENGLVERTEX *previous,
    const OPENGLVERTEX *current,
    float alpha,
    OPENGLVERTEX *result);

#endif /* OPENGLMATH_H */

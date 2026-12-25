/* Copyright (c) Microsoft Corporation.
   Licensed under the MIT License. */

#include "OPENGLMATH.H"
#include <math.h>

static float _ClampInterpolation(float alpha)
{
    if (alpha < 0.0f)
        return 0.0f;
    if (alpha > 1.0f)
        return 1.0f;
    return alpha;
}

void OpenGLInterpolateVector3(
    const OPENGLVECTOR3 *previous,
    const OPENGLVECTOR3 *current,
    float alpha,
    OPENGLVECTOR3 *result)
{
    float t;

    if (previous == 0 || current == 0 || result == 0)
        return;

    t = _ClampInterpolation(alpha);
    result->x = previous->x + (current->x - previous->x) * t;
    result->y = previous->y + (current->y - previous->y) * t;
    result->z = previous->z + (current->z - previous->z) * t;
}

void OpenGLInterpolateVertex(
    const OPENGLVERTEX *previous,
    const OPENGLVERTEX *current,
    float alpha,
    OPENGLVERTEX *result)
{
    float lengthSquared;
    float inverseLength;

    if (previous == 0 || current == 0 || result == 0)
        return;

    OpenGLInterpolateVector3(
        &previous->position, &current->position, alpha, &result->position);
    OpenGLInterpolateVector3(
        &previous->normal, &current->normal, alpha, &result->normal);

    lengthSquared =
        result->normal.x * result->normal.x +
        result->normal.y * result->normal.y +
        result->normal.z * result->normal.z;

    /* Keep a zero normal zero; otherwise normalise for lighting. */
    if (lengthSquared > 0.00000001f)
    {
        inverseLength = 1.0f / (float)sqrt((double)lengthSquared);
        result->normal.x *= inverseLength;
        result->normal.y *= inverseLength;
        result->normal.z *= inverseLength;
    }
}

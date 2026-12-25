#version 330 core

// OpenGL 3.3 vertex shader for the 3D Movie Maker renderer.
// The CPU supplies positions/normals for the previous and current
// animation samples. uInterpolation blends between those samples.
layout(location = 0) in vec3 aPreviousPosition;
layout(location = 1) in vec3 aCurrentPosition;
layout(location = 2) in vec3 aPreviousNormal;
layout(location = 3) in vec3 aCurrentNormal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform float uInterpolation;

out vec3 vWorldPosition;
out vec3 vWorldNormal;

void main()
{
    float alpha = clamp(uInterpolation, 0.0, 1.0);
    vec3 position = mix(aPreviousPosition, aCurrentPosition, alpha);
    vec3 normal = normalize(mix(aPreviousNormal, aCurrentNormal, alpha));

    vec4 worldPosition = uModel * vec4(position, 1.0);
    vWorldPosition = worldPosition.xyz;
    vWorldNormal = normalize(transpose(inverse(mat3(uModel))) * normal);

    gl_Position = uProjection * uView * worldPosition;
}

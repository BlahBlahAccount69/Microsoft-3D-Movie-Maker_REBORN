#version 330 core

// Smooth per-fragment lighting for OpenGL 3.3.
// Material values are supplied from the legacy MTRL data.
in vec3 vWorldPosition;
in vec3 vWorldNormal;

uniform vec3 uCameraPosition;
uniform vec3 uLightDirection;
uniform vec3 uLightColour;
uniform vec3 uMaterialColour;
uniform float uAmbient;
uniform float uDiffuse;
uniform float uSpecular;
uniform float uShininess;

out vec4 fragmentColour;

void main()
{
    vec3 normal = normalize(vWorldNormal);
    vec3 lightDirection = normalize(-uLightDirection);
    vec3 viewDirection = normalize(uCameraPosition - vWorldPosition);
    vec3 halfwayDirection = normalize(lightDirection + viewDirection);

    float diffuseTerm = max(dot(normal, lightDirection), 0.0);
    float specularTerm = diffuseTerm > 0.0
        ? pow(max(dot(normal, halfwayDirection), 0.0), max(uShininess, 1.0))
        : 0.0;

    vec3 ambient = uAmbient * uMaterialColour;
    vec3 diffuse = uDiffuse * diffuseTerm * uMaterialColour * uLightColour;
    vec3 specular = uSpecular * specularTerm * uLightColour;

    fragmentColour = vec4(ambient + diffuse + specular, 1.0);
}

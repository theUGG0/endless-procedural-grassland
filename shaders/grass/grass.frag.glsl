#version 410 core

// This is the output variable of the fragment shader
// We configure this to be "output 0" for our fragment shader
// in the main program using glBindFragDataLocation

uniform mat4 viewMatrix;

out vec4 fragColor;
in vec3 interpolatedColor;
in vec3 bladeNormal;
in vec3 bladeViewPos;

// TODO: HARDCODED DIRECTIONAL LIGHT
const vec3 dirLightPosition = normalize(vec3(0.4, -0.6, 0.3));    

void main(void) {
    vec3 n = normalize(bladeNormal);
    vec3 l = normalize(-(mat3(viewMatrix) * dirLightPosition));

    vec3 ambient = 0.1f * interpolatedColor;
    vec3 diffuse = max(0.0, dot(n, l)) * interpolatedColor; 

    fragColor = vec4(vec3(ambient + diffuse), 1.0);
}

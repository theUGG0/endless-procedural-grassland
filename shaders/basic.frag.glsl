#version 410 core

#include "noise.glsl"

// This is the output variable of the fragment shader
// We configure this to be "output 0" for our fragment shader
// in the main program using glBindFragDataLocation

out vec4 FragColor;
in vec2 uv;

void main(void) {
    float noise = fBm_noise(gl_FragCoord.xy / 64.0, 7, 2.5);
    FragColor = vec4(vec3(noise), 1.0);
}

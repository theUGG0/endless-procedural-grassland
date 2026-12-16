#version 410 core

#include "noise.glsl"


uniform vec3 lineColor;
uniform mat4 viewMatrix;
// uniform vec3 lightPosition;


out vec4 FragColor;
in vec2 noiseCoord;

// In view-space
in vec3 terrainNormal;
in vec3 terrainPos;

void main(void) {

    // NOTE: these only need to be here if we want to show noise as a texture
    // If we do, then these should probably be uniform or passed by the previous shader
    // as they need to be the same across shaders
    // float scale = 30.0f;
    // int octaves = 15;
    // float amplitude = 2.0;
    // float noise = fBm_noise(noiseCoord / scale, octaves, amplitude);

    // TODO: HARDCODED DIRECTIONAL LIGHT
    vec3 dirLightPosition = normalize(vec3(0.4, -0.6, 0.3));

    float dist = length(terrainPos);
    // band limited
    vec3 terrainColor = field_color(noiseCoord * 4.0 / max(1.0, dist / 60.0));
    float grain = value_noise(noiseCoord * 4.0);
    float fade = smoothstep(30.0, 60.0, dist);
    // add grain far away to simulate grass blades
    terrainColor *= mix(1.0, mix(0.75, 1.2, grain), fade);
    // magic value to darken the terrain to match grass being on it
    terrainColor *= 0.81;
    // lightning model
    vec3 n = normalize(terrainNormal);
    vec3 v = normalize(-terrainPos);
    vec3 l = normalize(-(mat3(viewMatrix) * dirLightPosition));
    vec3 h = normalize(l+v);
    float s = 400.0;

    vec3 ambient = 0.2f * terrainColor;
    vec3 diffuse = max(0.0, dot(n, l)) * terrainColor; 
    // vec3 specular = vec3(pow(max(0.0, dot(n, h)), s));

    FragColor = vec4(vec3(ambient + diffuse), 1.0);

    if (lineColor != vec3(0.0)) {
        FragColor = vec4(vec3(lineColor), 1.0);
    }
}

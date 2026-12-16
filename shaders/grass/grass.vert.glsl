#version 410 core

#include "noise.glsl"
#include "terrain.glsl"

uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;

uniform vec3 cameraPos;
uniform float bladeMaxDist;

uniform float baseHeight;
uniform float baseWidth;
uniform float baseTilt;
uniform float baseBend;
// Here we could give a name to attribute 0
// from our vertex attribute array.
// layout(location = 0) in vec3 position;
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 instanceOffset;

const float BLADE_HEIGHT = 0.017984; // The models height
const float BLADE_HALF_WIDTH = 0.001603; // The models width
const float THICKNESS_SCALE = 2.0;

// defined in noise.glsl atm, should fix maybe
// const vec3 BASE_COLOR = vec3(0.05, 0.22, 0.03); // Dark Green
// const vec3 TIP_COLOR = vec3(0.50, 0.85, 0.25); // Light green

// in vec3 position;
out vec3 interpolatedColor;
out vec3 bladeNormal;
out vec3 bladeViewPos;

void main(void) {

    float dist = distance(instanceOffset.xz, cameraPos.xz);
    if (dist > bladeMaxDist){
        // bogus value to not draw
        gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
        return;
    }
    // some inspo from here https://gpuopen.com/learn/mesh_shaders/mesh_shaders-procedural_grass_rendering/
    // the base values should have randomness applied to them based on the coordinate hash and their Voronoi clump parameters 
    vec3 P0 = vec3(0.0);
    vec3 P3 = vec3(0.0, baseHeight * cos(baseTilt), baseHeight * sin(baseTilt));
    vec3 normal = normalize(vec3(0.0, P3.z, -P3.y));
    vec3 P1 = mix(P0, P3, 1.0/3.0) + normal * baseBend * baseHeight / 2.0;
    vec3 P2 = mix(P0, P3, 2.0/3.0) + normal * baseBend * baseHeight;
    
    // Normalize
    float t = clamp(position.y / BLADE_HEIGHT, 0.0, 1.0); // Normalize Y
    float u = 1.0 - t;

    interpolatedColor = field_color(instanceOffset.xz) * mix(0.5, 1.0, t);
    vec3 calculatedPos = (u*u*u*P0+
                          3*u*u*t*P1+
                          3*u*t*t*P2+
                          t*t*t*P3);

    // Normalize
    float w = position.z / BLADE_HALF_WIDTH; // Normalize Z
    calculatedPos.x += w * baseWidth;
    
    // Width of the grass blade
    calculatedPos += normal * position.x * (baseWidth / BLADE_HALF_WIDTH) * THICKNESS_SCALE;
    vec3 worldPosition = calculatedPos + instanceOffset;
    gl_Position = projectionMatrix * viewMatrix * modelMatrix * vec4(worldPosition, 1.0);

    bladeNormal = mat3(viewMatrix * modelMatrix) * calcNormal(instanceOffset.xz);
    bladeViewPos = (viewMatrix * modelMatrix * vec4(worldPosition, 1.0)).xyz;
}

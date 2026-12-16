#version 410 core

#include "noise.glsl"
#include "terrain.glsl"

// Based on this video
// https://www.youtube.com/watch?v=21gfE-zUym8&t

layout (quads, fractional_odd_spacing, ccw) in;

uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;

out vec2 noiseCoord;
out vec3 terrainPos;
out vec3 terrainNormal;

void main() {    
    mat4 modelView = viewMatrix * modelMatrix;  
    
    // Get this vertices position in the control patch
    float u = gl_TessCoord.x;
    float v = gl_TessCoord.y;

    // Get the position of the vertices in the control patch passed from control shader
    vec4 bl_pos = gl_in[0].gl_Position; // model coords of the bottom left corner
    vec4 br_pos = gl_in[1].gl_Position; // model coords of the bottom right corner
    vec4 tr_pos = gl_in[2].gl_Position; // model coords of the top right corner
    vec4 tl_pos = gl_in[3].gl_Position; // model coords of the top left corner

    // Calculate new position and world coords (which will be used to sample noise)
    // via bilinear interpolation inside the bounds of the control patch
    vec4 pos   = mix(mix(bl_pos, tl_pos, v), mix(br_pos, tr_pos, v), u);
    noiseCoord = (modelMatrix * pos).xz;

    // TODO: Could generate the noise once on the CPU and then sample it here so it's cheaper
    // This would probably really help when calculating normals, as those need 4 samples, so doing all that math is probably way slower
    float h = sampleNoise(noiseCoord);
    pos.y += h * vertexHeightAmplitude;

    // Calculate new normals and pos in view-space. This way i dont have to pass in cameraPos
    // as cameraPos is already encoded in the viewMatrix
    terrainNormal = mat3(modelView) * calcNormal(noiseCoord); 
    terrainPos = vec3(modelView * pos).xyz; 

    // Calculate actual position in screen-space
    gl_Position = projectionMatrix * modelView * pos;
}

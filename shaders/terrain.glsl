uniform float scale;
uniform float amplitude;
uniform int octaves;
uniform float exponentation;
uniform float vertexHeightAmplitude;

float sampleNoise(vec2 uv) {
    return pow(fBm_noise(uv / scale, octaves, amplitude), exponentation);
}


vec3 calcNormal(vec2 origin_coord) {
    // Based on this video https://youtu.be/GgW3MVOP8_A?si=Qz2E4Jkb48Zm74_F&t=555
    // If we were sampling a texture, we would want 1 pixel, but since we arent, it's just a small UV
    float eps = 0.75;
    float left = sampleNoise(origin_coord + vec2(-eps, 0.0));
    float right = sampleNoise(origin_coord + vec2(eps, 0.0));
    float up = sampleNoise(origin_coord + vec2(0.0, eps));
    float down = sampleNoise(origin_coord + vec2(0.0, -eps));

    // Similar to this https://stackoverflow.com/questions/49640250/calculate-normals-from-heightmap
    return normalize(vec3((left - right) * vertexHeightAmplitude, 2.0 * eps, (down - up) * vertexHeightAmplitude));
}

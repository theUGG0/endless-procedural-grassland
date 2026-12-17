#include "TerrainChunk.h"
#include "RendererContext.h"
#include "noiselib.h"
#include "shader_util.h"

#include <random>
#include <glm/glm.hpp>
#include <stack>

// Terrain Shader uniforms
const float TERRAIN_SCALE = 120.0f; // Basically how subtle the mountains are: higher -> smoother
const float TERRAIN_AMPLITUDE = 0.5f; // I didnt feel a practical difference in my testing
const int TERRAIN_OCTAVES = 5; // How bumpy the terrain is
const float TERRAIN_VERTEX_Y_AMPLITUDE = 80.0f;
const float TERRAIN_EXPONENTATION = 4.0f; // How flat the terrain is

const int SIZE_OF_CHUNK = 100.0;
const int BLADES_PER_CHUNK = 100000;

TerrainChunk::TerrainChunk(glm::vec3 origin_pos, float size, int divs): position{origin_pos}  {
    initVertexData(size, divs);
    initIndices(divs);
    generateGrassPositions();
    uploadTerrainBuffer();
    uploadGrassBuffer();
}

// Based on this videos code https://www.youtube.com/watch?v=FKLbihqDLsg
// Generate the positions for the vertices of the plane
void TerrainChunk::initVertexData(float size, int divs) {
    float triangleSide = size / divs;
    float halfSize = size / 2.0f; // Used to center the origin of the plane
    for (int row = 0; row < divs + 1; row++) {   
        for (int col = 0; col < divs + 1; col++) {
          // Because this starts creating from the bottom left and we want it centered
          vertices.position.emplace_back(glm::vec3(
             (col * triangleSide) - halfSize, // We shift it left by half
             0.0,
             (row * -triangleSide) + halfSize) // And Back by half
             + position // And then add position
          );
        }
    }
}

// Based on this videos code https://www.youtube.com/watch?v=21gfE-zUym8&t=93s
// Generate the indices for the vertices of the plane
void TerrainChunk::initIndices(int divs) {
    for (int row = 0; row < divs; row++) {
        for (int col = 0; col < divs; col++) {
            int bottomLeftIdxSqr = row * (divs + 1) + col;

            // Indices for square (a single patch for tessellation)
            indices.push_back(bottomLeftIdxSqr);                   
            indices.push_back(bottomLeftIdxSqr + 1);               
            indices.push_back(bottomLeftIdxSqr + (divs + 1) + 1);  
            indices.push_back(bottomLeftIdxSqr + (divs + 1));
        }
    }
}

void TerrainChunk::uploadTerrainBuffer() {
    RendererContext& renderctx = RendererContext::get();

    glGenVertexArrays(1, &terrainVAO);
    glBindVertexArray(terrainVAO);

    // Store per vertex data and send it to the shader
    glUseProgram(renderctx.terrain_shader);
    renderctx.terrain_shader.attribute3fv("position", &vertices.position[0][0], vertices.position.size() * 3);

    // Passing the CPU side terrain data to the GPU, so they are always synced if we ever change them
    renderctx.terrain_shader.uniform1f("scale", TERRAIN_SCALE);
    renderctx.terrain_shader.uniform1f("amplitude", TERRAIN_AMPLITUDE);
    renderctx.terrain_shader.uniform1i("octaves", TERRAIN_OCTAVES);
    renderctx.terrain_shader.uniform1f("vertexHeightAmplitude", TERRAIN_VERTEX_Y_AMPLITUDE);
    renderctx.terrain_shader.uniform1f("exponentation", TERRAIN_EXPONENTATION);


    // values are used for normals in grass shader as well..
    glUseProgram(renderctx.grass_shader);
    renderctx.grass_shader.uniform1f("scale", TERRAIN_SCALE);
    renderctx.grass_shader.uniform1f("amplitude", TERRAIN_AMPLITUDE);
    renderctx.grass_shader.uniform1i("octaves", TERRAIN_OCTAVES);
    renderctx.grass_shader.uniform1f("vertexHeightAmplitude", TERRAIN_VERTEX_Y_AMPLITUDE);
    renderctx.grass_shader.uniform1f("exponentation", TERRAIN_EXPONENTATION);

    glUseProgram(renderctx.terrain_shader);

    // Store index data in the buffer
    GLuint ebo;
    glGenBuffers(1, &ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(indices[0]), indices.data(), GL_STATIC_DRAW);
}

void TerrainChunk::uploadGrassBuffer() {
    glGenBuffers(1, &grassVBO);
    glBindBuffer(GL_ARRAY_BUFFER, grassVBO);
    glBufferData(GL_ARRAY_BUFFER, grassPositions.size() * sizeof(glm::vec3), grassPositions.data(), GL_STATIC_DRAW);
}

void TerrainChunk::draw() const {
    drawTerrain();
    drawGrass();
}

void TerrainChunk::drawTerrain() const {
    RendererContext& renderctx = RendererContext::get();
  
    glUseProgram(renderctx.terrain_shader);

    // Chunk stack
    std::stack<glm::mat4> ms;
    ms.push(glm::mat4(1.0));
    ms.push(ms.top());
      // ms.top() = glm::translate(ms.top(), vec3(0.0, 0.0, 0.0));
      renderctx.terrain_shader.uniformMatrix4fv("modelMatrix", ms.top());
    ms.pop();
      
    // TODO: Get the showacase stuff working once it renders
    // ENABLE/DISABLE Tessellation showcase
    // if (showcase_tessellation) {
    //   renderctx.terrain_shader.uniform3f("lineColor", 0.0, 1.0, 0.0);
    // } else {
    //   renderctx.terrain_shader.uniform3f("lineColor", 0.0, 0.0, 0.0);  
    // }
    // 
    glBindVertexArray(terrainVAO);
    glDrawElements(GL_PATCHES, indices.size(), GL_UNSIGNED_INT, 0);
}

void TerrainChunk::drawGrass() const {
    RendererContext& renderctx = RendererContext::get();

    // Activate shader and send model Matrix
    glUseProgram(renderctx.grass_shader);
    renderctx.grass_shader.uniformMatrix4fv("modelMatrix", glm::mat4(1.0f));

    // Draw the grass
    glBindVertexArray(renderctx.grassModel);
    glBindBuffer(GL_ARRAY_BUFFER, grassVBO);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
    glVertexAttribDivisor(1, 1);
    glDrawElementsInstanced(
        GL_TRIANGLES, renderctx.grassModelIndexCount, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(grassPositions.size()));
}

void TerrainChunk::generateGrassPositions() {

    // Fixed seed makes the grass layout repeatable between runs.
    std::mt19937 rng(12345);
    float halfChunk = SIZE_OF_CHUNK / 2.0f;
    // Distribute the grass from the middle of the chunk
    std::uniform_real_distribution<float> dist(-halfChunk, halfChunk);

    // Generate all the grass positions and find the chunks highest point
    for (int i = 0; i < BLADES_PER_CHUNK; ++i) {
        float grassX = dist(rng) + position.x;
        float grassZ = dist(rng) + position.z;
        float grassY = terrainHeight(grassX, grassZ);
        grassPositions.emplace_back(grassX, grassY, grassZ);

        // Find the highest point on this chunk
        if (grassY > maxY) maxY = grassY;
        if (grassY < minY) minY = grassY;
    }
    maxY += 2.0f; // A little bit of leeway for the grass blades
}

float terrainHeight(float x, float z) {
  return TERRAIN_VERTEX_Y_AMPLITUDE *
   std::pow(
       fBm_noise(
          x/TERRAIN_SCALE,
          z/TERRAIN_SCALE,
          TERRAIN_OCTAVES,
          TERRAIN_AMPLITUDE
      ),
    TERRAIN_EXPONENTATION
  );
}

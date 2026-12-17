#include <GL/glew.h>

#include <GLFW/glfw3.h>
#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>
#include <vector>

// Terrain Shader uniforms
const float TERRAIN_SCALE = 120.0f; // Basically how subtle the mountains are: higher -> smoother
const float TERRAIN_AMPLITUDE = 0.5f; // I didnt feel a practical difference in my testing
const int TERRAIN_OCTAVES = 5; // How bumpy the terrain is
const float TERRAIN_VERTEX_Y_AMPLITUDE = 80.0f;
const float TERRAIN_EXPONENTATION = 4.0f; // How flat the terrain is

const int SIZE_OF_CHUNK = 100.0;
const int BLADES_PER_CHUNK = 100000;

// NOTE: If multiple things need this, then move to types.h
struct VertexData {
  std::vector<glm::vec3> position;
};

class TerrainChunk {
public:
  glm::vec3 position;
  VertexData vertices;
  std::vector<GLuint> indices;
  GLuint terrainVAO;
  GLuint grassVBO;

  std::vector<glm::vec3> grassPositions;

  float maxY = 0.0f;
  float minY = 0.0f;

  // Consturct a chunk plane with a center position, size and amount of divisions
  TerrainChunk(glm::vec3 origin_pos, float size, int divs);

  // Draws Both the chunk and the grass on it
  void draw() const;
  
private:

  // NOTE: This can and probably needs to be moved to a compute shader later on.
  // Generation time would be like a million times faster

  // Generate the positions for the vertices of the plane
  void initVertexData(float size, int divs);

  // Generate the indices for the vertices of the plane
  void initIndices(int divs);

  // Generates the initial grass positions
  void generateGrassPositions();
  
  // Upload the terrain data to a GPU buffer 
  void uploadTerrainBuffer();

  // Upload the grass data to a GPU buffer 
  void uploadGrassBuffer();

  // Render function helpers
  void drawTerrain() const;
  void drawGrass() const;
};

// Sample the terrain noise at (x,z)
float terrainHeight(float x, float z);

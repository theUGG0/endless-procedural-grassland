#include <GL/glew.h>

#include <GLFW/glfw3.h>
#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp>
#include <vector>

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

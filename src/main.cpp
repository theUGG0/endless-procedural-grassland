#include "shader_util.h"
#include "noiselib.h"
#include "Camera.h"
#include "TerrainChunk.h"
#include "ObjLoader.h"

#include <glm/geometric.hpp>
#include <iostream>
#include <stack>
#include <array>
#include <stdio.h>
#include <stdlib.h>

#include <GL/glew.h>

#include <GLFW/glfw3.h>
#include <glm/gtx/hash.hpp>
#include <glm/glm.hpp>
#include <vector>
#include <random>

#include <unordered_map>

using namespace glm;

// Window Constants
const float SCREEN_WIDTH = 640;
const float SCREEN_HEIGHT = 480;

// Showcase Options
bool WALKING_CAM_ACTIVE = true;
bool SHOW_TERRAIN_POLYGONS = false;
bool RENDER_GRASS = true;
bool DISTANCE_CUTOFF = true;

// Terrain variables
const int CHUNK_VIEW_DISTANCE = 2;
const int SIZE_OF_CHUNK = 100.0;

// Terrain Shader uniforms
const float TERRAIN_SCALE = 120.0f; // Basically how subtle the mountains are: higher -> smoother
const float TERRAIN_AMPLITUDE = 0.5f; // I didnt feel a practical difference in my testing
const int TERRAIN_OCTAVES = 5; // How bumpy the terrain is
const float TERRAIN_VERTEX_Y_AMPLITUDE = 80.0f;
const float TERRAIN_EXPONENTATION = 4.0f; // How flat the terrain is


// Camera variables
const float GRAVITY = -15.0;
const float CAMERA_HEIGHT = 1.0; // How "tall" the camera is
glm::vec3 cameraVelocity = glm::vec3(0.0, 0.0, 0.0);
bool onGround = false;

const float BLADE_DRAW_MAX_DIST = 60.0f;

//---------- Forward Declarations ----------//
void drawCube();
// void drawGrassBlade(float x, float y, float z);
void drawGrassBlade();

// Load shaders in
#define GLSL(src) #src
#define CONCAT_PATHS(A, B) A "/" B
#define ADD_ROOT(B) CONCAT_PATHS(PROJ_ROOT_PATH, B)

//----------------- Shaders ----------------//
shader_prog shader(ADD_ROOT("shaders/basic.vert.glsl"),
                   ADD_ROOT("shaders/basic.frag.glsl"));
shader_prog terrain_shader(
    ADD_ROOT("shaders/terrain/terrain.vert"),
    ADD_ROOT("shaders/terrain/terrain.frag"),
    ADD_ROOT("shaders/terrain/terrain.tesc"),
    ADD_ROOT("shaders/terrain/terrain.tese")
);
shader_prog grass_shader(ADD_ROOT("shaders/grass/grass.vert.glsl"),
                         ADD_ROOT("shaders/grass/grass.frag.glsl")
);

struct Plane {
  glm::vec3 n;
  float d;
};

// Stores both the grass and terrain VAO
struct GrassChunk {
  GLuint terrainVAO;
  std::vector<glm::vec3> grassPositions;
};

std::unordered_map<glm::ivec2, GrassChunk> chunkVAOMap; // Store Chunks and by X and Y chunk coords

int chunkIndexCount; // Stores index count for 1 chunk
GLuint cubeVAO;
GLuint grassBladeVAO;
GLuint instanceVBO;

Model grassModel;

Camera mainCamera(
    perspective(radians(90.0f), SCREEN_WIDTH/SCREEN_HEIGHT, 0.1f, 3000.0f), // Projection
    vec3(0.0, 10.0, 0.0) // Position
);

static void error_callback(int error, const char *description) {
  fputs(description, stderr);
}

// NOTE: Should move these to some inputManager class if we want it out of main.cpp
// ---------- Input Related Functions -----------//
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    glfwSetWindowShouldClose(window, GL_TRUE);
  else if (key == GLFW_KEY_T && action == GLFW_PRESS)
    SHOW_TERRAIN_POLYGONS = !SHOW_TERRAIN_POLYGONS; // toggle tessellation showcase
  else if (key == GLFW_KEY_V && action == GLFW_PRESS)
    WALKING_CAM_ACTIVE = !WALKING_CAM_ACTIVE; // Toggle walk cam
  else if (key == GLFW_KEY_G && action == GLFW_PRESS)
    RENDER_GRASS = !RENDER_GRASS; // Toggle grass rendering
  else if (key == GLFW_KEY_J && action == GLFW_PRESS)
    DISTANCE_CUTOFF = !DISTANCE_CUTOFF;
} 

double mousePosX = 0.0;
double mousePosY = 0.0;
float sensitivity = 0.2;
// Process Mouse movement
static void cursor_callback(GLFWwindow *window, double new_pos_x, double new_pos_y) {

  // Look around with camera based on mouse movement
  float mouse_dx = new_pos_x - mousePosX;
  float mouse_dy = new_pos_y - mousePosY;

  mainCamera.rotateCamera(mouse_dx * sensitivity, -mouse_dy * sensitivity);

  // Update mouse pos variables
  mousePosX = new_pos_x;
  mousePosY = new_pos_y;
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

// Process input with delta time. Using OS KeyCallbacks behaves
// like typing so we dont want that for movement
static void processFly(GLFWwindow* win, float delta_time) {
  float moveSpeed = 50.0f * delta_time;
  if (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT)) {
    moveSpeed *= 2.0;
  }
  if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) {
    mainCamera.move(glm::vec3(0.0, 0.0, -1.0 * moveSpeed));
  }
  if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) {
    mainCamera.move(glm::vec3(0.0, 0.0, 1.0 * moveSpeed));
  }
  if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS) {
    mainCamera.move(glm::vec3(-1.0 * moveSpeed, 0.0, 0.0));
  }
  if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS) {
    mainCamera.move(glm::vec3(1.0 * moveSpeed, 0.0, 0.0));
  }
}

//Process Fly, but with gravity and collision check against ground
static void processWalk(GLFWwindow* win, float delta_time) {
    float acceleration = 50.0f;
    float maxSpeed = 20.0f; // Due to friction always being applied, accel has to be real high to even reach this
    float jumpSpeed = 10.0f;
    float friction = 20.0f;
    glm::vec3 direction = glm::vec3(0.0);
    

    if (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT)) {
        acceleration *= 2.0;
        maxSpeed *= 2.0;
    }

    glm::vec3 originalForward = mainCamera.getForward();
    glm::vec3 forward = glm::normalize(glm::vec3(originalForward.x, 0.0, originalForward.z)); // Scrap the Y, so we cant fly
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0, 1.0, 0.0)));
    
    if (glfwGetKey(win, GLFW_KEY_W) == GLFW_PRESS) direction += forward;
    if (glfwGetKey(win, GLFW_KEY_S) == GLFW_PRESS) direction -= forward;
    if (glfwGetKey(win, GLFW_KEY_D) == GLFW_PRESS) direction += right;
    if (glfwGetKey(win, GLFW_KEY_A) == GLFW_PRESS) direction -= right;
    if (glm::length(direction) > 0.0f) direction = glm::normalize(direction);

    bool hasInput = 0.0f < glm::length(direction);
    if (onGround) {
      
      // Calculate new cameraVelocity
      glm::vec3 horizontalVelocity = glm::vec3(cameraVelocity.x, 0.0, cameraVelocity.z);
      horizontalVelocity += direction * acceleration * delta_time; 
    
      // Dont go over speed limit
      if (glm::length(horizontalVelocity) >= maxSpeed)
        horizontalVelocity = glm::normalize(horizontalVelocity) * maxSpeed;
      // Add friction to the movement to make it less glidy
      horizontalVelocity *= std::max(0.0f, 1.0f - (hasInput ? friction * 0.3f : friction) * delta_time);

      // If on the ground, add the movement
      cameraVelocity.x = horizontalVelocity.x;
      cameraVelocity.z = horizontalVelocity.z;

      // Jump
      if (glfwGetKey(win, GLFW_KEY_SPACE) == GLFW_PRESS) {
          cameraVelocity.y = jumpSpeed;
          onGround = false;
      }
    }

    cameraVelocity.y += GRAVITY * delta_time;    
    glm::vec3 newPos = mainCamera.getPosition() + cameraVelocity * delta_time;

    float groundY = terrainHeight(newPos.x, newPos.z) + CAMERA_HEIGHT;
    float fallingEpsilon = 0.1f; // Without this, you constantly start falling, making controls feel horrible
    if (newPos.y <= groundY) {
      newPos.y = groundY;
      if (cameraVelocity.y < 0.0f) cameraVelocity.y = 0.0f;
      onGround = true;
    } else if ((newPos.y - groundY) > fallingEpsilon) {
      onGround = false;
    }
    
    // Move camera
    mainCamera.lookAt(newPos, newPos + originalForward, glm::vec3(0.0, 1.0, 0.0));
}
    

static Plane makePlane(glm::vec4 p) {
  float len = glm::length(glm::vec3(p));
  return { glm::vec3(p) / len, p.w / len };
}

static glm::vec4 row(const glm::mat4& m, int i) {
  return glm::vec4(m[0][i], m[1][i], m[2][i], m[3][i]);
}

static void extractFrustrumPlanes(const glm::mat4& vp, Plane planes[6]) {
  glm::vec4 r0 = row(vp, 0);
  glm::vec4 r1 = row(vp, 1);
  glm::vec4 r2 = row(vp, 2);
  glm::vec4 r3 = row(vp, 3);

  planes[0] = makePlane(r3+r0); // left
  planes[1] = makePlane(r3-r0); // right
  planes[2] = makePlane(r3+r1); // bottom
  planes[3] = makePlane(r3-r1); // top
  planes[4] = makePlane(r3+r2); // near
  planes[5] = makePlane(r3-r2); // far
}

static bool aabbVisible(const Plane planes[6], const glm::vec3& center, const glm::vec3& extents) {
  for (const Plane& p : std::array<Plane, 6>{ planes[0], planes[1], planes[2], planes[3], planes[4], planes[5] }) {
    float radius = glm::dot(glm::abs(p.n), extents);
    if (glm::dot(p.n, center) + p.d + radius < 0.0f)
      return false;
  }
  return true;
}

std::vector<glm::vec3> createGrassInstances(glm::vec3 chunkCoords) {
  constexpr int bladeCount = 100000;

  // Fixed seed makes the grass layout repeatable between runs.
  std::mt19937 rng(12345);
  float halfChunk = SIZE_OF_CHUNK / 2.0f;
  // Distribute the grass from the middle of the chunk
  std::uniform_real_distribution<float> dist(-halfChunk, halfChunk);

  std::vector<glm::vec3> blades;
  blades.reserve(bladeCount);
  
  for (int i = 0; i < bladeCount; ++i) {
    float grassX = dist(rng) + chunkCoords.x;
    float grassZ = dist(rng) + chunkCoords.z;
    blades.emplace_back(grassX, terrainHeight(grassX, grassZ), grassZ);
  }
  return blades;
}

void setupGrassBuffer() {
  glGenBuffers(1, &instanceVBO);
  glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);

  // Must match the instanceOffset attribute in the vertex shader.
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
  glVertexAttribDivisor(1, 1);
  glBindVertexArray(0);
}

GLuint createGrassBlade() {

  grassModel = loadModel(ADD_ROOT("assets/grass.obj"));

  GLuint vertexArrayHandle;
  glGenVertexArrays(1, &vertexArrayHandle);
  glBindVertexArray(vertexArrayHandle);

  // Store per vertex data and send it to the shader
  grass_shader.attribute3fv("position", &grassModel.vertices.positions[0][0], grassModel.vertices.positions.size() * 3);

  // Store index data in the buffer
  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, grassModel.indices.size() * sizeof(GLuint), grassModel.indices.data(), GL_STATIC_DRAW);
  
  return vertexArrayHandle;
};

GLuint createChunk(glm::vec3 pos) {
  TerrainChunk testChunk {pos, SIZE_OF_CHUNK, 20};
  chunkIndexCount = testChunk.indices.size();
  
  GLuint vertexArrayHandle;
  glGenVertexArrays(1, &vertexArrayHandle);
  glBindVertexArray(vertexArrayHandle);

  // Store per vertex data and send it to the shader
  glUseProgram(terrain_shader);
  terrain_shader.attribute3fv("position", &testChunk.vertices.position[0][0], testChunk.vertices.position.size() * 3);

  // Passing the CPU side terrain data to the GPU, so they are always synced if we ever change them
  terrain_shader.uniform1f("scale", TERRAIN_SCALE);
  terrain_shader.uniform1f("amplitude", TERRAIN_AMPLITUDE);
  terrain_shader.uniform1i("octaves", TERRAIN_OCTAVES);
  terrain_shader.uniform1f("vertexHeightAmplitude", TERRAIN_VERTEX_Y_AMPLITUDE);
  terrain_shader.uniform1f("exponentation", TERRAIN_EXPONENTATION);

  
  // values are used for normals in grass shader as well..
  
  glUseProgram(grass_shader);

  grass_shader.uniform1f("scale", TERRAIN_SCALE);
  grass_shader.uniform1f("amplitude", TERRAIN_AMPLITUDE);
  grass_shader.uniform1i("octaves", TERRAIN_OCTAVES);
  grass_shader.uniform1f("vertexHeightAmplitude", TERRAIN_VERTEX_Y_AMPLITUDE);
  grass_shader.uniform1f("exponentation", TERRAIN_EXPONENTATION);
    
  glUseProgram(terrain_shader);

  // Store index data in the buffer
  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, testChunk.indices.size() * sizeof(testChunk.indices[0]), testChunk.indices.data(), GL_STATIC_DRAW);
  
  return vertexArrayHandle;
}

void drawChunk(glm::ivec2 chunk_pos, bool showcase_tessellation = false) {
    std::stack<mat4> ms;
    ms.push(mat4(1.0));

    // Chunk stack
    ms.push(ms.top());
      // ms.top() = glm::translate(ms.top(), vec3(0.0, 0.0, 0.0));
      terrain_shader.uniformMatrix4fv("modelMatrix", ms.top());
      
      // ENABLE/DISABLE Tessellation showcase
      if (showcase_tessellation) {
        terrain_shader.uniform3f("lineColor", 0.0, 1.0, 0.0);
      } else {
        terrain_shader.uniform3f("lineColor", 0.0, 0.0, 0.0);  
      }
      
      glBindVertexArray(chunkVAOMap[chunk_pos].terrainVAO);
      glDrawElements(GL_PATCHES, chunkIndexCount, GL_UNSIGNED_INT, 0);
    ms.pop();
}


// Generates AMOUNT OF CHUNKS from camera pos
void updateChunks() {
    glm::vec3 camPos = mainCamera.getPosition();
    glm::ivec2 cameraChunkCoords = glm::vec2(floor(camPos.x / SIZE_OF_CHUNK), floor(camPos.z / SIZE_OF_CHUNK));

    for (int chunkX = -CHUNK_VIEW_DISTANCE; chunkX <= CHUNK_VIEW_DISTANCE; chunkX++) {
        for (int chunkZ = -CHUNK_VIEW_DISTANCE; chunkZ <= CHUNK_VIEW_DISTANCE; chunkZ++) {
          
            glm::ivec2 chunkPos = cameraChunkCoords + glm::ivec2(chunkX, chunkZ);

            // If chunk does not exist, create it
            if (chunkVAOMap.find(chunkPos) == chunkVAOMap.end()) {
                glm::ivec2 chunkWorldPos = glm::vec2(chunkPos[0] * SIZE_OF_CHUNK, chunkPos[1] * SIZE_OF_CHUNK);
                chunkVAOMap[chunkPos].terrainVAO = createChunk(glm::vec3(chunkWorldPos[0], 0.0f, chunkWorldPos[1]));
                // TODO: ALSO CREATE THE GRASS FOR THAT CHUNK
                chunkVAOMap[chunkPos].grassPositions = createGrassInstances(glm::vec3(chunkWorldPos[0], 0.0f, chunkWorldPos[1]));
            }            
        }
    }
    
    // Loop over each chunk and check if it still needs to exist
    for (auto it = chunkVAOMap.begin(); it != chunkVAOMap.end();) {
        glm::ivec2 chunkPos = it->first;
        GLuint chunkVAO = it->second.terrainVAO;
        
        glm::ivec2 chunkDistance = glm::abs(cameraChunkCoords - chunkPos);
        if ( chunkDistance[0] > (CHUNK_VIEW_DISTANCE) || chunkDistance[1] > (CHUNK_VIEW_DISTANCE)) {
            glDeleteVertexArrays(1, &chunkVAO);
            it = chunkVAOMap.erase(it); // If something was deleted, keep going from there
        } else { ++it; } // If nothing was deleted keep going as normal
    }

}


// TODO: Remove per draw call data sending and render less grass in the distance
void drawGrassBlade() {
  const glm::mat4 vp = mainCamera.getProjection() * mainCamera.getView();
  Plane planes[6];
  extractFrustrumPlanes(vp, planes);

  const float halfSize = SIZE_OF_CHUNK * 0.5f;
  const float halfHeight = TERRAIN_VERTEX_Y_AMPLITUDE * 0.5f;
  
  std::vector<glm::vec3> visible;

  for (const auto& [chunkPos, data] : chunkVAOMap) {
    if (data.grassPositions.empty())
      continue;
 
    // chunkPos is a 2D grid index (x, y -> world X, Z),
    // and the chunk's origin is its middle point 
    const glm::vec3 center(chunkPos.x * SIZE_OF_CHUNK, halfHeight, chunkPos.y * SIZE_OF_CHUNK);
    const glm::vec3 extents(halfSize, halfHeight, halfSize);
 
    if (aabbVisible(planes, center, extents))
      visible.insert(visible.end(), data.grassPositions.begin(), data.grassPositions.end()); // Insert all the grass positions of that chunk
  }
  
  // TODO: Right now this is sending data on each draw call
  // We could just send all the grass data for a chunk once on chunk creation, and then let culling decide which of that data to use
  glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
  glBufferData(GL_ARRAY_BUFFER,
               visible.size() * sizeof(glm::vec3),
               visible.data(),
               GL_DYNAMIC_DRAW);

  grass_shader.uniformMatrix4fv("modelMatrix", mat4(1.0f));
  glBindVertexArray(grassBladeVAO);
  glDrawElementsInstanced(
      GL_TRIANGLES, grassModel.indices.size(), GL_UNSIGNED_INT, nullptr,
      static_cast<GLsizei>(visible.size()));
}


static void drawTerrain(glm::vec3 cam_pos) {
  
  // Render generated chunks
  for (int chunkX = -CHUNK_VIEW_DISTANCE; chunkX <= CHUNK_VIEW_DISTANCE; chunkX++) {
      for (int chunkZ = -CHUNK_VIEW_DISTANCE; chunkZ <= CHUNK_VIEW_DISTANCE; chunkZ++) {
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        glm::ivec2 cameraChunkCoords = glm::vec2(floor(cam_pos.x / SIZE_OF_CHUNK), floor(cam_pos.z / SIZE_OF_CHUNK));        
        glm::ivec2 chunkPos = glm::ivec2(chunkX + cameraChunkCoords[0], chunkZ + cameraChunkCoords[1]);
        
        
        drawChunk(chunkPos);  
        glDisable(GL_POLYGON_OFFSET_FILL);
        if (SHOW_TERRAIN_POLYGONS) {
          glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
          drawChunk(chunkPos, SHOW_TERRAIN_POLYGONS);
          glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }
    }
  }
}

static void render(GLFWwindow *window) {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glm::vec3 camPos = mainCamera.getPosition();
  
  glUseProgram(terrain_shader);
  drawTerrain(camPos);
  glUseProgram(grass_shader);
  if (RENDER_GRASS) {
    drawGrassBlade();
  }
}

int main(void) {
  GLFWwindow *window;

  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
  glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
  glfwWindowHint(GLFW_SAMPLES, 4);
  
  window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Grasslands", NULL, NULL);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  // GLFW setup
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1); // Vsync
  glewExperimental = GL_TRUE;
  glewInit();

  glfwSetKeyCallback(window, key_callback);
  glfwSetCursorPosCallback(window, cursor_callback);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Captures cursor

  // OpenGL settings
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glEnable(GL_MULTISAMPLE);
  glCullFace(GL_BACK);
  glClearColor(0.38f, 0.667f, 1.0f, 1.0f); // Background color is a nice blue

  glPatchParameteri(GL_PATCH_VERTICES, 4); // For tess shader
  
  // Compile shaders
  shader.use();
  terrain_shader.use();
  grass_shader.use();

  // Init scene (Chunks and grass)
  grassBladeVAO = createGrassBlade();
  setupGrassBuffer(); // Init the grass buffer for instanciated rendering ONCE
  updateChunks(); // Update chunks (including grass)


  float lastFrameTime = 0.0f;
  while (!glfwWindowShouldClose(window)) {
    
    // Delta Time for frames
    float currentFrame = static_cast<float>(glfwGetTime());
    float deltaTime = currentFrame - lastFrameTime;
    lastFrameTime = currentFrame;
    std::cout << "FPS:" << (1.0f / deltaTime) << '\n'; 

    if (!WALKING_CAM_ACTIVE) {
      processFly(window, deltaTime);    
    } else {
      processWalk(window, deltaTime);
    }
    
    
    // Chunk generation delete/generate logic
    updateChunks();
    
    // Give the shader our camera data before rendering
    glUseProgram(terrain_shader);
    terrain_shader.uniformMatrix4fv("projectionMatrix", mainCamera.getProjection());
    terrain_shader.uniformMatrix4fv("viewMatrix", mainCamera.getView());
    
    glUseProgram(shader);
    shader.uniformMatrix4fv("projectionMatrix", mainCamera.getProjection());
    shader.uniformMatrix4fv("viewMatrix", mainCamera.getView());
    glUseProgram(grass_shader);

    // TODO: figure out proper way to set these values?
    grass_shader.uniform1f("baseHeight", 1.8f);
    grass_shader.uniform1f("baseWidth", 0.05f);
    grass_shader.uniform1f("baseTilt", 0.5f);
    grass_shader.uniform1f("baseBend", 0.25f);

    grass_shader.uniformMatrix4fv("projectionMatrix", mainCamera.getProjection());
    grass_shader.uniformMatrix4fv("viewMatrix", mainCamera.getView());

    vec3 camPos = mainCamera.getPosition();
    grass_shader.uniform3f("cameraPos", camPos.x, camPos.y, camPos.z);
    if (DISTANCE_CUTOFF)
      grass_shader.uniform1f("bladeMaxDist", BLADE_DRAW_MAX_DIST);
    else
      grass_shader.uniform1f("bladeMaxDist", 1e6);
    
    render(window);

    glfwSwapBuffers(window);
    glfwPollEvents();
    // glfwWaitEvents();
  }

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
}

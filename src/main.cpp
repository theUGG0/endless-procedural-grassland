#include "shader_util.h"
#include "Camera.h"
#include <array>
#include <random>

#include <cmath>
#include <glm/common.hpp>
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/vector_float4.hpp>
#include <glm/geometric.hpp>
#include <stack>
#include <stdio.h>
#include <stdlib.h>

#include <GL/glew.h>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>




using namespace glm;

const float SCREEN_WIDTH = 640;
const float SCREEN_HEIGHT = 480;

//---------- Forward Declarations ----------//
void drawCube();
// void drawGrassBlade(float x, float y, float z);
void drawGrassBlade();

std::vector<glm::vec3> grassPositions;

// Load shaders in
#define GLSL(src) #src
#define CONCAT_PATHS(A, B) A "/" B
#define ADD_ROOT(B) CONCAT_PATHS(PROJ_ROOT_PATH, B)
shader_prog shader(ADD_ROOT("shaders/basic.vert.glsl"),
                   ADD_ROOT("shaders/basic.frag.glsl"));

struct Plane {
  glm::vec3 n;
  float d;
};

GLuint cubeVAO;
GLuint grassBladeVAO;
GLuint instanceVBO;
// GLuint createGrassBlade;

Camera mainCamera(
    perspective(radians(120.0f), SCREEN_WIDTH/SCREEN_HEIGHT, 0.1f, 100.0f), // Projection
    vec3(0.0, 0.0, 0.0) // Position
);

static void error_callback(int error, const char *description) {
  fputs(description, stderr);
}

// NOTE: Should move these to some inputManager class if we want it out of main.cpp
// ---------- Input Related Functions -----------//
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
  if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    glfwSetWindowShouldClose(window, GL_TRUE);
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

// Process input with delta time. Using OS KeyCallbacks behaves like typing
// which is not ideal for movement, as pressing a key would wait a bit before it starts repeating
static void processInput(GLFWwindow* win, float deltaTime) {
  float moveSpeed = 0.5f;
  if (glfwGetKey(win, GLFW_KEY_LEFT_SHIFT)) {
    moveSpeed = 2.0f;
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

static void render(GLFWwindow *window) {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  
  // Render a simple cube for testing
  // drawCube();  
   drawGrassBlade();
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

void createGrassInstances() {
  constexpr int bladeCount = 10000;
  constexpr float halfWidth = 25.0f;
  constexpr float nearZ = -2.0f;
  constexpr float farZ = -40.0f;

  grassPositions.clear();
  grassPositions.reserve(bladeCount);

  // Fixed seed makes the grass layout repeatable between runs.
  std::mt19937 rng(12345);
  std::uniform_real_distribution<float> xDist(-halfWidth, halfWidth);
  std::uniform_real_distribution<float> zDist(farZ, nearZ);

  for (int i = 0; i < bladeCount; ++i) {
    grassPositions.emplace_back(xDist(rng), 0.0f, zDist(rng));
  }

  glGenBuffers(1, &instanceVBO);
  glBindVertexArray(grassBladeVAO);
  glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
  glBufferData(GL_ARRAY_BUFFER,
               grassPositions.size() * sizeof(glm::vec3),
               grassPositions.data(),
               GL_STATIC_DRAW);

  // Must match the instanceOffset attribute in the vertex shader.
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                        sizeof(glm::vec3), nullptr);
  glVertexAttribDivisor(1, 1);

  glBindVertexArray(0);
}


GLuint createGrassBlade() {
  float s = 2.0;

  float h = (std::sqrt(3.0f)*s)/2.0f;

  GLfloat vertices[] = {
      -s/2.0f, 0.0f,  0.0f,
       s/2.0f, 0.0f,  0.0f,
       0.0f, h,  0.0f,
  };

  GLubyte indices[] = {
    // front
    0,1,2,
    // back
    0,2,1
  };

  GLuint vertexArrayHandle;
  glGenVertexArrays(1, &vertexArrayHandle);
  glBindVertexArray(vertexArrayHandle);

  // Store per vertex data and send it to the shader
  shader.attribute3fv("position", vertices, 9);

  // Store index data in the buffer
  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  return vertexArrayHandle;
};

// NOTE: Remove this afterwards
// create a cube for testing
GLuint createCube() {
  float s = 2.0;

  GLfloat vertices[] = {
      -s, -s,  s,
       s, -s,  s,
       s,  s,  s,
      -s,  s,  s,
      -s, -s, -s,
       s, -s, -s,
       s,  s, -s,
      -s,  s, -s,
  };

  GLubyte indices[] = {
      // Front
      0, 1, 2,
      0, 2, 3,

      // Back
      4, 7, 6,
      4, 6, 5,

      // Bottom
      4, 5, 1,
      4, 1, 0,

      // Top
      3, 2, 6,
      3, 6, 7,

      // Left
      4, 0, 3,
      4, 3, 7,

      // Right
      1, 5, 6,
      1, 6, 2,
  };


  

  GLuint vertexArrayHandle;
  glGenVertexArrays(1, &vertexArrayHandle);
  glBindVertexArray(vertexArrayHandle);

  // Store per vertex data and send it to the shader
  shader.attribute3fv("position", vertices, 24);

  // Store index data in the buffer
  GLuint vboHandle;
  glGenBuffers(1, &vboHandle);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboHandle);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

  return vertexArrayHandle;
}

void drawCube() {
  std::stack<mat4> ms;
  ms.push(mat4(1.0));

  // Cube stack
  ms.push(ms.top());
    ms.top() = glm::translate(ms.top(), vec3(0.0, 0.0, -5.0));
    shader.uniformMatrix4fv("modelMatrix", ms.top());
    glBindVertexArray(cubeVAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_BYTE, 0);
  ms.pop();
}

void drawGrassBlade() {
  const glm::mat4 vp = mainCamera.getProjection() * mainCamera.getView();
  Plane planes[6];
  extractFrustrumPlanes(vp, planes);

  std::vector<glm::vec3> visible;
  visible.reserve(grassPositions.size());

  for (const glm::vec3& offset : grassPositions) {
    const glm::vec3 center =
        offset + glm::vec3(0.0f, std::sqrt(3.0f) / 2.0f, 0.0f);
    const glm::vec3 extents(1.0f, std::sqrt(3.0f) / 2.0f, 0.001f);

    if (aabbVisible(planes, center, extents))
      visible.push_back(offset);
  }

  glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
  glBufferData(GL_ARRAY_BUFFER,
               visible.size() * sizeof(glm::vec3),
               visible.data(),
               GL_DYNAMIC_DRAW);

  shader.uniformMatrix4fv("modelMatrix", mat4(1.0f));
  glBindVertexArray(grassBladeVAO);
  glDrawElementsInstanced(
      GL_TRIANGLES, 6, GL_UNSIGNED_BYTE, nullptr,
      static_cast<GLsizei>(visible.size()));
}

int main(void) {
  GLFWwindow *window;

  glfwSetErrorCallback(error_callback);

  if (!glfwInit())
    exit(EXIT_FAILURE);

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
  glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

  window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Grasslands", NULL, NULL);
  if (!window) {
    glfwTerminate();
    exit(EXIT_FAILURE);
  }

  glfwMakeContextCurrent(window);
  glewExperimental = GL_TRUE;
  glewInit();

  glfwSetKeyCallback(window, key_callback);
  glfwSetCursorPosCallback(window, cursor_callback);
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Captures cursor

  shader.use();

  // Init scene (test cube)
  // cubeVAO = createCube();
  grassBladeVAO = createGrassBlade();
  // createGrassInstances();
  // creates insctances
  createGrassInstances();

  float lastFrameTime = 0.0f;
  while (!glfwWindowShouldClose(window)) {
    
    // Delta Time for frames
    float currentFrame = static_cast<float>(glfwGetTime());
    float deltaTime = currentFrame - lastFrameTime;

    processInput(window, deltaTime);
    
    // Give the shader our camera data before rendering
    shader.uniformMatrix4fv("projectionMatrix", mainCamera.getProjection());
    shader.uniformMatrix4fv("viewMatrix", mainCamera.getView());

    render(window);

    glfwSwapBuffers(window);
    glfwPollEvents();
    // glfwWaitEvents();
  }

  glfwDestroyWindow(window);

  glfwTerminate();
  exit(EXIT_SUCCESS);
}

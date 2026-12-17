#pragma once

#include "shader_util.h"
#include <GLFW/glfw3.h>
#include <cassert>
#include <sys/types.h>

// For loading shaders
#define GLSL(src) #src
#define CONCAT_PATHS(A, B) A "/" B
#define ADD_ROOT(B) CONCAT_PATHS(PROJ_ROOT_PATH, B)

// A simple singleton to hold the things we would need in many files
// This lets us not pass window into every function that uses something with input for example
class RendererContext {
    
public:
    GLFWwindow* window = nullptr;
    shader_prog basic_shader;
    shader_prog grass_shader;
    shader_prog terrain_shader;
    
    GLuint grassModel = -1;
    uint16_t grassModelIndexCount;

    // Delete Constructors to disallow multiple instances
    RendererContext(const RendererContext&) = delete;
    RendererContext(RendererContext&&) = delete;
    RendererContext& operator=(const RendererContext&) = delete;

    ~RendererContext() {
       glfwDestroyWindow(window);
    }

    // Access the singleton
    static RendererContext& get() {
        static RendererContext context;
        return context;
    }

    // Allow setting a window
    void setWindow(GLFWwindow* new_window) {
        assert(!window && "Window has already been set");
        window = new_window;
    }

     void setGrassModel(GLuint model_buffer_handle, uint16_t index_count) {
         assert(grassModel == -1 && "Grass model already loaded");
         grassModel = model_buffer_handle;
         grassModelIndexCount = index_count;
     }

private:
    // Initializes the shaders and compile them
    RendererContext() : 
        basic_shader(ADD_ROOT("shaders/basic.vert.glsl"),
                     ADD_ROOT("shaders/basic.frag.glsl")),
        
        terrain_shader(ADD_ROOT("shaders/terrain/terrain.vert"),
                       ADD_ROOT("shaders/terrain/terrain.frag"),
                       ADD_ROOT("shaders/terrain/terrain.tesc"),
                       ADD_ROOT("shaders/terrain/terrain.tese")),
    
        grass_shader(ADD_ROOT("shaders/grass/grass.vert.glsl"),
                     ADD_ROOT("shaders/grass/grass.frag.glsl"))
    {    
        // Compile shaders
        basic_shader.use();
        terrain_shader.use();
        grass_shader.use();
    }
};

#include <GL/glew.h>
#include <string>
#include <vector>
#include <glm/glm.hpp>

struct Vertices {
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
};

struct Model {
    Vertices vertices;
    std::vector<GLuint> indices;
};

Model loadModel(const std::string& path);

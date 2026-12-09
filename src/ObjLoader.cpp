#include <iostream>
#include <vector>
#include "ObjLoader.h"

#define TINYOBJLOADER_IMPLEMENTATION  // in exactly ONE .cpp file
#include "tiny_obj_loader.h"


Model loadModel(const std::string& path) {
    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(path)) {
        std::cerr << "Failed to load " << path << ": " << reader.Error() << std::endl;
        return {};
    }

    const auto& attrib = reader.GetAttrib();

    // Load vertices and normals into the model
    Model model;
    for (const auto& shape : reader.GetShapes()) {
        for (const auto& idx : shape.mesh.indices) {
            model.vertices.positions.push_back(glm::vec3(attrib.vertices[3 * idx.vertex_index + 0], attrib.vertices[3 * idx.vertex_index + 1], attrib.vertices[3 * idx.vertex_index + 2]));
            model.vertices.normals.push_back(glm::vec3(attrib.normals[3 * idx.normal_index + 0], attrib.normals[3 * idx.normal_index + 1], attrib.normals[3 * idx.normal_index + 2]));
            model.indices.push_back(static_cast<GLuint>(model.indices.size()));
        }
    }

    // Return the model
    return model;
}

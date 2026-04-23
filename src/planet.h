#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct Planet {
    std::string  name;
    float        orbitRadius;
    float        orbitSpeed;
    float        selfRotSpeed;
    float        size;
    unsigned int textureID = 0;
    bool         isSun     = false;
    float        orbitAngle = 0.0f;
    float        selfAngle  = 0.0f;
};

struct SphereMesh {
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    int indexCount = 0;

    void create(int sectors = 36, int stacks = 18) {
        std::vector<float>        vertices;
        std::vector<unsigned int> indices;

        for (int i = 0; i <= stacks; ++i) {
            float phi = (float)M_PI / 2.0f - i * (float)M_PI / stacks;
            float y   = sinf(phi);
            float xz  = cosf(phi);

            for (int j = 0; j <= sectors; ++j) {
                float theta = j * 2.0f * (float)M_PI / sectors;
                float x = xz * sinf(theta);
                float z = xz * cosf(theta);

                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(z);
                vertices.push_back(x);
                vertices.push_back(y);
                vertices.push_back(z);
                vertices.push_back((float)j / sectors);
                vertices.push_back((float)i / stacks);
            }
        }

        for (int i = 0; i < stacks; ++i) {
            for (int j = 0; j < sectors; ++j) {
                int k1 = i * (sectors + 1) + j;
                int k2 = k1 + sectors + 1;
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }

        indexCount = (int)indices.size();

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER,
                     vertices.size() * sizeof(float),
                     vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     indices.size() * sizeof(unsigned int),
                     indices.data(), GL_STATIC_DRAW);

        // layout 0: pozice (x, y, z)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                              8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // layout 1: normala (nx, ny, nz)
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                              8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // layout 2: UV souradnice (u, v)
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                              8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }

    void draw() const {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);
    }
};

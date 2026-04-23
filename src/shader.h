#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>
#include <iostream>

class Shader {
public:
    unsigned int ID; 

    Shader(const char* vertSrc, const char* fragSrc) {
        unsigned int vert = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vert, 1, &vertSrc, NULL);
        glCompileShader(vert);
        checkCompile(vert, "VERTEX");

        unsigned int frag = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(frag, 1, &fragSrc, NULL);
        glCompileShader(frag);
        checkCompile(frag, "FRAGMENT");

        ID = glCreateProgram();
        glAttachShader(ID, vert);
        glAttachShader(ID, frag);
        glLinkProgram(ID);
        checkLink(ID);

        glDeleteShader(vert);
        glDeleteShader(frag);
    }

    void use() { glUseProgram(ID); }

    void setMat4(const char* name, const float* val) {
        glUniformMatrix4fv(glGetUniformLocation(ID, name), 1, GL_FALSE, val);
    }
    void setVec3(const char* name, float x, float y, float z) {
        glUniform3f(glGetUniformLocation(ID, name), x, y, z);
    }
    void setVec3(const char* name, const glm::vec3& v) {
        glUniform3f(glGetUniformLocation(ID, name), v.x, v.y, v.z);
    }
    void setFloat(const char* name, float val) {
        glUniform1f(glGetUniformLocation(ID, name), val);
    }
    void setInt(const char* name, int val) {
        glUniform1i(glGetUniformLocation(ID, name), val);
    }
    void setBool(const char* name, bool val) {
        glUniform1i(glGetUniformLocation(ID, name), (int)val);
    }

private:
    void checkCompile(unsigned int shader, const char* type) {
        int success;
        char log[512];
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 512, NULL, log);
            std::cerr << "[SHADER ERROR] Typ: " << type << "\n" << log << "\n";
        }
    }
    void checkLink(unsigned int program) {
        int success;
        char log[512];
        glGetProgramiv(program, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(program, 512, NULL, log);
            std::cerr << "[LINK ERROR]\n" << log << "\n";
        }
    }
};

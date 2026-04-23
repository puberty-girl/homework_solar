#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

class Camera {
public:
    float radius = 25.0f;   // vzdalenost od stredu sceny
    float yaw    =  0.0f;   // horizontalni uhel (vlevo-vpravo), ve stupnich
    float pitch  = 20.0f;   // vertikalni uhel (nahoru-dolu), ve stupnich

    // Vrati matici 
    glm::mat4 getViewMatrix() const {
        glm::vec3 pos = getPosition();
        return glm::lookAt(pos, glm::vec3(0.0f, 0.0f, 0.0f),
                           glm::vec3(0.0f, 1.0f, 0.0f));
    }

    glm::vec3 getPosition() const {
        float pr = glm::radians(pitch);
        float yr = glm::radians(yaw);
        return glm::vec3(
            radius * cos(pr) * sin(yr),
            radius * sin(pr),
            radius * cos(pr) * cos(yr)
        );
    }

    void processMouseMove(float dx, float dy) {
        yaw   += dx * 0.25f;  
        pitch += dy * 0.25f; 
        if (pitch >  89.0f) pitch =  89.0f;
        if (pitch < -89.0f) pitch = -89.0f;
    }

    void processScroll(float offset) {
        radius -= offset * 2.0f;
        if (radius <  3.0f) radius =  3.0f;   
        if (radius > 120.0f) radius = 120.0f; 
    }
};

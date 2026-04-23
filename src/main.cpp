#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <stb_image.h>

#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

#include "shader.h"
#include "camera.h"
#include "planet.h"

const int SCR_W = 1280;
const int SCR_H = 720;

Camera camera;
float  lastMouseX   = SCR_W / 2.0f;
float  lastMouseY   = SCR_H / 2.0f;
bool   mousePressed = false;

void cb_mouseButton(GLFWwindow*, int btn, int action, int) {
    if (btn == GLFW_MOUSE_BUTTON_LEFT)
        mousePressed = (action == GLFW_PRESS);
}

void cb_mouseMove(GLFWwindow*, double xpos, double ypos) {
    float x = (float)xpos, y = (float)ypos;
    if (!mousePressed) { lastMouseX = x; lastMouseY = y; return; }
    camera.processMouseMove(x - lastMouseX, lastMouseY - y);
    lastMouseX = x; lastMouseY = y;
}

void cb_scroll(GLFWwindow* window, double xoffset, double yoffset) {
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS) {
        camera.processScroll((float)yoffset);
    } else {
        camera.yaw   -= (float)xoffset * 3.0f;
        camera.pitch += (float)yoffset * 2.0f;
        if (camera.pitch >  89.0f) camera.pitch =  89.0f;
        if (camera.pitch < -89.0f) camera.pitch = -89.0f;
    }
}

void cb_resize(GLFWwindow*, int w, int h) { glViewport(0, 0, w, h); }

// Shader planet 
const char* PLANET_VERT = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

void main() {
    FragPos  = vec3(model * vec4(aPos, 1.0));
    Normal   = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)glsl";

const char* PLANET_FRAG = R"glsl(
#version 330 core
in  vec3 FragPos;
in  vec3 Normal;
in  vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D texSampler;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform bool isSun;

void main() {
    vec3 texColor = texture(texSampler, TexCoord).rgb;

    if (isSun) {
        FragColor = vec4(min(texColor * 1.4, vec3(1.0)), 1.0);
        return;
    }

    vec3 ambient = 0.30 * texColor;

    vec3 norm     = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 diffuse  = max(dot(norm, lightDir), 0.0) * texColor;

    vec3 viewDir    = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    vec3 specular   = 0.15 * pow(max(dot(viewDir, reflectDir), 0.0), 16.0) * vec3(1.0);

    FragColor = vec4(ambient + diffuse + specular, 1.0);
}
)glsl";

// Shader obeznych drah 
const char* ORBIT_VERT = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 view;
uniform mat4 projection;
void main() {
    gl_Position = projection * view * vec4(aPos, 1.0);
}
)glsl";

const char* ORBIT_FRAG = R"glsl(
#version 330 core
out vec4 FragColor;
uniform vec3 lineColor;
void main() { FragColor = vec4(lineColor, 0.35); }
)glsl";

// Shader pozadi
const char* BG_VERT = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 2) in vec2 aTexCoord;
uniform mat4 view;
uniform mat4 projection;
out vec2 TexCoord;
void main() {
    TexCoord = aTexCoord;
    // xyww — vždy maximální hloubka (pozadí za vším)
    vec4 pos = projection * view * vec4(aPos, 1.0);
    gl_Position = pos.xyww;
}
)glsl";

const char* BG_FRAG = R"glsl(
#version 330 core
in  vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D texSampler;
void main() {
    // Zrcadlíme U, protože se díváme zevnitř sféry
    FragColor = texture(texSampler, vec2(1.0 - TexCoord.x, TexCoord.y)) * 1.6;
}
)glsl";

// Nacitac textur
unsigned int loadTexture(const char* path) {
    unsigned int id;
    glGenTextures(1, &id);
    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &ch, 0);
    if (data) {
        GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
        std::cout << "Textura načtena: " << path << " (" << w << "x" << h << ")\n";
    } else {
        std::cerr << "Chyba při načítání textury: " << path << "\n";
    }
    return id;
}

//  Prstenec obezne drahy
unsigned int buildOrbitRing(float radius, int segments = 128) {
    std::vector<float> pts;
    pts.reserve(segments * 3);
    for (int i = 0; i < segments; ++i) {
        float a = i * 2.0f * (float)M_PI / segments;
        pts.push_back(radius * cosf(a));
        pts.push_back(0.0f);
        pts.push_back(radius * sinf(a));
    }
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, pts.size() * sizeof(float), pts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    return VAO;
}

int main() {
    if (!glfwInit()) { std::cerr << "glfwInit failed\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(
        SCR_W, SCR_H, "Solar System  |  gesto=otoceni  Ctrl+gesto=zoom  ESC=konec",
        nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSetMouseButtonCallback(window,     cb_mouseButton);
    glfwSetCursorPosCallback(window,       cb_mouseMove);
    glfwSetScrollCallback(window,          cb_scroll);
    glfwSetFramebufferSizeCallback(window, cb_resize);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "GLAD init failed\n"; return -1;
    }

    glViewport(0, 0, SCR_W, SCR_H);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    std::cout << "OpenGL " << glGetString(GL_VERSION) << "\n";

    // Shadery 
    Shader planetShader(PLANET_VERT, PLANET_FRAG);
    Shader orbitShader (ORBIT_VERT,  ORBIT_FRAG);
    Shader bgShader    (BG_VERT,     BG_FRAG);

    //  Geometrie 
    SphereMesh sphere;
    sphere.create(64, 32);

    // Planety 
    // { name, orbitRadius, orbitSpeed, selfRotSpeed, size }
    Planet sun     = {"Sun",     0.0f,  0.00f, 0.20f, 2.20f};
    sun.isSun      = true;
    Planet mercury = {"Mercury", 4.5f,  1.60f, 0.80f, 0.28f};
    Planet venus   = {"Venus",   6.8f,  1.18f, 0.60f, 0.58f};
    Planet earth   = {"Earth",   9.5f,  1.00f, 1.10f, 0.65f};
    Planet moon    = {"Moon",    1.80f, 3.00f, 0.50f, 0.18f};
    Planet mars    = {"Mars",   13.0f,  0.80f, 1.05f, 0.45f};
    Planet jupiter = {"Jupiter",18.5f,  0.43f, 2.10f, 1.40f};
    Planet saturn  = {"Saturn", 25.0f,  0.32f, 1.90f, 1.15f};
    Planet uranus  = {"Uranus", 32.0f,  0.22f, 1.40f, 0.80f};
    Planet neptune = {"Neptune",40.0f,  0.18f, 1.30f, 0.75f};

    // Nacitani textur
    sun.textureID     = loadTexture(TEXTURE_DIR "2k_sun.jpg");
    mercury.textureID = loadTexture(TEXTURE_DIR "2k_mercury.jpg");
    venus.textureID   = loadTexture(TEXTURE_DIR "2k_venus_surface.jpg");
    earth.textureID   = loadTexture(TEXTURE_DIR "2k_earth_daymap.jpg");
    moon.textureID    = loadTexture(TEXTURE_DIR "2k_moon.jpg");
    mars.textureID    = loadTexture(TEXTURE_DIR "2k_mars.jpg");
    jupiter.textureID = loadTexture(TEXTURE_DIR "2k_jupiter.jpg");
    saturn.textureID  = loadTexture(TEXTURE_DIR "2k_saturn.jpg");
    uranus.textureID  = loadTexture(TEXTURE_DIR "2k_uranus.jpg");
    neptune.textureID = loadTexture(TEXTURE_DIR "2k_neptune.jpg");
    unsigned int bgTex = loadTexture(TEXTURE_DIR "2k_stars_milky_way.jpg");

    std::vector<Planet*> planets = {
        &sun, &mercury, &venus, &earth,
        &mars, &jupiter, &saturn, &uranus, &neptune
    };

    //  Prstence obeznych drah 
    struct OrbitRing { unsigned int VAO; int segs = 128; };
    std::vector<OrbitRing> rings;
    for (Planet* p : planets)
        if (!p->isSun)
            rings.push_back({buildOrbitRing(p->orbitRadius), 128});

    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f), (float)SCR_W / SCR_H, 0.1f, 500.0f);

    float lastTime = 0.0f;

    // Hlavni smycka 
    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt  = now - lastTime;
        lastTime  = now;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        glClearColor(0.0f, 0.0f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view   = camera.getViewMatrix();
        glm::vec3 camPos = camera.getPosition();

        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        bgShader.use();
        glm::mat4 viewNoTrans = glm::mat4(glm::mat3(view));
        bgShader.setMat4("view",       glm::value_ptr(viewNoTrans));
        bgShader.setMat4("projection", glm::value_ptr(projection));
        bgShader.setInt ("texSampler", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, bgTex);
        sphere.draw();
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);

        orbitShader.use();
        orbitShader.setMat4("view",       glm::value_ptr(view));
        orbitShader.setMat4("projection", glm::value_ptr(projection));
        orbitShader.setVec3("lineColor",  0.4f, 0.4f, 0.55f);
        for (auto& r : rings) {
            glBindVertexArray(r.VAO);
            glDrawArrays(GL_LINE_LOOP, 0, r.segs);
        }

        // 3. Planety
        planetShader.use();
        planetShader.setMat4("view",       glm::value_ptr(view));
        planetShader.setMat4("projection", glm::value_ptr(projection));
        planetShader.setVec3("lightPos",   0.0f, 0.0f, 0.0f);
        planetShader.setVec3("viewPos",    camPos);
        planetShader.setInt ("texSampler", 0);

        for (Planet* p : planets) {
            p->orbitAngle += p->orbitSpeed    * dt;
            p->selfAngle  += p->selfRotSpeed  * dt;

            float px = p->orbitRadius * sinf(p->orbitAngle);
            float pz = p->orbitRadius * cosf(p->orbitAngle);

            glm::mat4 model(1.0f);
            model = glm::translate(model, glm::vec3(px, 0.0f, pz));
            model = glm::rotate(model, p->selfAngle, glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, glm::vec3(p->size));

            planetShader.setMat4("model", glm::value_ptr(model));
            planetShader.setBool("isSun", p->isSun);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, p->textureID);
            sphere.draw();
        }

        // 4. Mesic
        {
            moon.orbitAngle += moon.orbitSpeed   * dt;
            moon.selfAngle  += moon.selfRotSpeed * dt;

            float ex = earth.orbitRadius * sinf(earth.orbitAngle);
            float ez = earth.orbitRadius * cosf(earth.orbitAngle);
            float mx = ex + moon.orbitRadius * sinf(moon.orbitAngle);
            float mz = ez + moon.orbitRadius * cosf(moon.orbitAngle);

            glm::mat4 m(1.0f);
            m = glm::translate(m, glm::vec3(mx, 0.05f, mz));
            m = glm::rotate(m, moon.selfAngle, glm::vec3(0.0f, 1.0f, 0.0f));
            m = glm::scale(m, glm::vec3(moon.size));

            planetShader.setMat4("model", glm::value_ptr(m));
            planetShader.setBool("isSun", false);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, moon.textureID);
            sphere.draw();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

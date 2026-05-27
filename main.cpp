#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>

// Carga de imágenes (debe ir antes de incluir stb_image)
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// VARIABLES GLOBALES 
float yaw = -90.0f, pitch = 0.0f;
float lastX = 400, lastY = 300;
bool firstMouse = true;

// Delta Time para velocidad constante
float deltaTime = 0.0f;
float lastFrame = 0.0f;

glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 6.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

//  FUNCIONES AUXILIARES 

// Función para cargar texturas PNG con transparencia
unsigned int loadTexture(const char* path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    stbi_set_flip_vertically_on_load(true); // Voltear para que OpenGL la lea bien
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1) format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else {
        std::cout << "Error: No se pudo cargar la textura en: " << path << std::endl;
        stbi_image_free(data);
    }
    return textureID;
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    // Solo se mueve si el click izquierdo está presionado
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        if (firstMouse) {
            lastX = (float)xpos; lastY = (float)ypos; firstMouse = false;
        }
        float xoffset = (float)xpos - lastX;
        float yoffset = lastY - (float)ypos;
        lastX = (float)xpos; lastY = (float)ypos;

        float sensitivity = 0.1f;
        xoffset *= sensitivity; yoffset *= sensitivity;
        yaw += xoffset; pitch += yoffset;

        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        cameraFront = glm::normalize(front);
    }
    else {
        firstMouse = true;
    }
}

glm::vec3 bezier(float t, glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3) {
    float u = 1.0f - t;
    return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3;
}

int main() {
    glfwInit();
    GLFWwindow* window = glfwCreateWindow(800, 600, "Bezier Star Texture", NULL, NULL);
    glfwMakeContextCurrent(window);
    gladLoadGL();
    glfwSetCursorPosCallback(window, mouse_callback);

    // --- ACTIVAR TRANSPARENCIA ---
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);

    // Shaders integrados para que no necesites archivos extra
    const char* vShader = "#version 330 core\nlayout(location=0)in vec3 aPos;layout(location=1)in vec2 aTex;out vec2 uv;uniform mat4 mvp;void main(){gl_Position=mvp*vec4(aPos,1.0);uv=aTex;}";
    const char* fShader = "#version 330 core\nout vec4 color;in vec2 uv;uniform sampler2D tex;uniform bool isTextured;uniform vec3 col;void main(){if(isTextured){color=texture(tex,uv);if(color.a<0.1)discard;}else{color=vec4(col,1.0);}}";

    // Compilación rápida (simplificada)
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vs, 1, &vShader, NULL); glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fs, 1, &fShader, NULL); glCompileShader(fs);
    unsigned int program = glCreateProgram(); glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);

    // --- CARGAR TEXTURA ---
    unsigned int starTexture = loadTexture("estrella.png");

    // --- GEOMETRÍA ---
    // Curva de Bézier
    glm::vec3 p0(-3, -1, 0), p1(-1, 3, 0), p2(1, -3, 0), p3(3, 1, 0);
    std::vector<float> curve;
    for (float t = 0; t <= 1.0; t += 0.01f) {
        glm::vec3 p = bezier(t, p0, p1, p2, p3);
        curve.push_back(p.x); curve.push_back(p.y); curve.push_back(p.z);
    }
    unsigned int cVAO, cVBO;
    glGenVertexArrays(1, &cVAO); glGenBuffers(1, &cVBO);
    glBindVertexArray(cVAO); glBindBuffer(GL_ARRAY_BUFFER, cVBO);
    glBufferData(GL_ARRAY_BUFFER, curve.size() * sizeof(float), curve.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Plano para la Estrella (Vértices: Posición X,Y,Z | UVs U,V)
    float sVerts[] = {
        -0.5f, -0.5f, 0.0f,  0.0f, 0.0f,
         0.5f, -0.5f, 0.0f,  1.0f, 0.0f,
         0.5f,  0.5f, 0.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, 0.0f,  0.0f, 1.0f
    };
    unsigned int sIndices[] = { 0, 1, 2, 2, 3, 0 };
    unsigned int sVAO, sVBO, sEBO;
    glGenVertexArrays(1, &sVAO); glGenBuffers(1, &sVBO); glGenBuffers(1, &sEBO);
    glBindVertexArray(sVAO); glBindBuffer(GL_ARRAY_BUFFER, sVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(sVerts), sVerts, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(sIndices), sIndices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);

    float tAnim = 0.0f;
    float speed = 0.4f;

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);

        // 1. Dibujar Curva
        glm::mat4 mvpCurve = proj * view;
        glUniformMatrix4fv(glGetUniformLocation(program, "mvp"), 1, GL_FALSE, glm::value_ptr(mvpCurve));
        glUniform1i(glGetUniformLocation(program, "isTextured"), 0);
        glUniform3f(glGetUniformLocation(program, "col"), 1.0f, 1.0f, 1.0f);
        glBindVertexArray(cVAO);
        glDrawArrays(GL_LINE_STRIP, 0, (GLsizei)curve.size() / 3);

        // 2. Dibujar Estrella
        tAnim += speed * deltaTime;
        if (tAnim > 1.0f) tAnim = 0.0f;
        glm::vec3 starPos = bezier(tAnim, p0, p1, p2, p3);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, starPos);
        model = glm::rotate(model, (float)glfwGetTime() * 2.0f, glm::vec3(0, 0, 1)); // Rotación
        glm::mat4 mvpStar = proj * view * model;

        glUniformMatrix4fv(glGetUniformLocation(program, "mvp"), 1, GL_FALSE, glm::value_ptr(mvpStar));
        glUniform1i(glGetUniformLocation(program, "isTextured"), 1);
        glBindTexture(GL_TEXTURE_2D, starTexture);
        glBindVertexArray(sVAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}
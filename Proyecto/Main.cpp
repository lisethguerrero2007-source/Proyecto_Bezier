#include<iostream>
#include<glad/glad.h>
#include<GLFW/glfw3.h>
#include<stb/stb_image.h>
#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>

#include"Texture.h"
#include"shaderClass.h"
#include"VAO.h"
#include"VBO.h"
#include"EBO.h"

const unsigned int width = 800;
const unsigned int height = 800;

// ----------- BEZIER -----------

// Puntos de control (CAMBIA ESTO si quieres otra trayectoria)
glm::vec3 P0(-2.0f, 0.5f, 2.0f);
glm::vec3 P1(-1.0f, 2.0f, -2.0f);
glm::vec3 P2(1.0f, 2.0f, 2.0f);
glm::vec3 P3(2.0f, 0.5f, -2.0f);

// Función Bezier
glm::vec3 bezierPoint(float t)
{
    float u = 1.0f - t;

    return (u * u * u) * P0 +
        (3 * u * u * t) * P1 +
        (3 * u * t * t) * P2 +
        (t * t * t) * P3;
}

// Vertices
GLfloat vertices[] =
{
    -0.5f, 0.0f,  0.5f,   0.83f,0.70f,0.44f,   0.0f,1.0f,
    -0.5f, 0.0f, -0.5f,   0.83f,0.70f,0.44f,   1.0f,1.0f,
     0.5f, 0.0f, -0.5f,   0.83f,0.70f,0.44f,   1.0f,0.0f,
     0.5f, 0.0f,  0.5f,   0.83f,0.70f,0.44f,   0.0f,0.0f,
     0.0f, 0.8f,  0.0f,   0.92f,0.86f,0.76f,   0.5f,0.5f
};

GLuint indices[] =
{
    0, 1, 2,
    0, 2, 3,

    0, 4, 1,
    1, 4, 2,
    2, 4, 3,
    3, 4, 0
};

int main()
{
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(width, height, "Bezier Camera", NULL, NULL);

    if (window == NULL)
    {
        std::cout << "Error creando ventana\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    glViewport(0, 0, width, height);

    Shader shaderProgram("default.vert", "default.frag");

    VAO VAO1;
    VAO1.Bind();

    VBO VBO1(vertices, sizeof(vertices));
    EBO EBO1(indices, sizeof(indices));

    VAO1.LinkAttrib(VBO1, 0, 3, GL_FLOAT, 8 * sizeof(float), (void*)0);
    VAO1.LinkAttrib(VBO1, 1, 3, GL_FLOAT, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    VAO1.LinkAttrib(VBO1, 2, 2, GL_FLOAT, 8 * sizeof(float), (void*)(6 * sizeof(float)));

    VAO1.Unbind();
    VBO1.Unbind();
    EBO1.Unbind();

    Texture tex("gato.jpg", GL_TEXTURE_2D, GL_TEXTURE0, GL_RGBA, GL_UNSIGNED_BYTE);
    tex.texUnit(shaderProgram, "tex0", 0);

    glEnable(GL_DEPTH_TEST);

    float tAnim = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.07f, 0.13f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shaderProgram.Activate();

        // ----------- ANIMACIÓN BEZIER -----------
        tAnim += 0.001f;
        if (tAnim > 1.0f)
            tAnim = 0.0f;

        glm::vec3 camPos = bezierPoint(tAnim);

        // ----------- MATRICES -----------
        glm::mat4 model = glm::mat4(1.0f);

        // 🔴 CLAVE: AQUÍ está la cámara animada
        glm::mat4 view = glm::lookAt(
            camPos,
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width / height, 0.1f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram.ID, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram.ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram.ID, "proj"), 1, GL_FALSE, glm::value_ptr(proj));

        tex.Bind();
        VAO1.Bind();

        glDrawElements(GL_TRIANGLES, sizeof(indices) / sizeof(int), GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    VAO1.Delete();
    VBO1.Delete();
    EBO1.Delete();
    tex.Delete();
    shaderProgram.Delete();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
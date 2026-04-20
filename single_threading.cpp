#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <iostream>
#include <cmath>

// --- Shaders: Solid Blue with Simple Lighting ---
const char* vertexShaderSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
out vec3 fragPos;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    fragPos = aPos; 
}
)glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
in vec3 fragPos;
out vec4 FragColor;
void main() {
    vec3 baseBlue = vec3(0.1, 0.4, 0.9);
    vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));
    vec3 normal = normalize(fragPos); 
    float diff = max(dot(normal, lightDir), 0.2); 
    FragColor = vec4(baseBlue * diff, 1.0);
}
)glsl";

// --- The Spherical Math Logic ---
glm::vec3 sphericalToCartesian(float radius, float theta, float phi) {
    return glm::vec3(
        radius * sin(theta) * cos(phi),
        radius * cos(theta),
        radius * sin(theta) * sin(phi)
    );
}

// --- Geometry Generation ---
std::vector<float> generateSphereVertices(int res, float radius) {
    std::vector<float> vertices;
    const float PI = 3.14159265359f;

    for (int i = 0; i < res; ++i) {
        float theta = (float)i / res * PI;
        float theta1 = (float)(i + 1) / res * PI;

        for (int j = 0; j < res; ++j) {
            float phi = (float)j / res * 2.0f * PI;
            float phi1 = (float)(j + 1) / res * 2.0f * PI;

            glm::vec3 v1 = sphericalToCartesian(radius, theta, phi);
            glm::vec3 v2 = sphericalToCartesian(radius, theta, phi1);
            glm::vec3 v3 = sphericalToCartesian(radius, theta1, phi);
            glm::vec3 v4 = sphericalToCartesian(radius, theta1, phi1);

            // Triangle 1
            vertices.insert(vertices.end(), {v1.x, v1.y, v1.z, v2.x, v2.y, v2.z, v3.x, v3.y, v3.z});
            // Triangle 2
            vertices.insert(vertices.end(), {v2.x, v2.y, v2.z, v4.x, v4.y, v4.z, v3.x, v3.y, v3.z});
        }
    }
    return vertices;
}

int main() {
    // 1. Initialize GLFW & GLEW
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(800, 600, "Gravity Sim - Sphere Render", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewInit();
    glEnable(GL_DEPTH_TEST);

    // 2. Build and Compile Shaders
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    // 3. Generate Sphere Data and Buffer it to GPU
    std::vector<float> sphereVerts = generateSphereVertices(32, 1.0f);
    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sphereVerts.size() * sizeof(float), sphereVerts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 4. Main Render Loop
    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(shaderProgram);

        // Matrix Math for 3D View
        glm::mat4 model = glm::rotate(glm::mat4(1.0f), (float)glfwGetTime(), glm::vec3(0, 1, 0));
        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, -3));
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), 800.0f/600.0f, 0.1f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(proj));

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, sphereVerts.size() / 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

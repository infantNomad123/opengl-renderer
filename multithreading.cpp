#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <thread>
#include <iostream>
#include <cmath>

// Helper to convert spherical to cartesian
glm::vec3 sphericalToCartesian(float radius, float theta, float phi) {
    return glm::vec3(
        radius * sin(theta) * cos(phi),
        radius * cos(theta),
        radius * sin(theta) * sin(phi)
    );
}

// Multithreaded vertex generation logic
std::vector<float> generateSphereVerticesMT(int res, float radius) {
    const float PI = 3.14159265359f;
    size_t totalFloats = (size_t)res * res * 18;
    std::vector<float> vertices(totalFloats);

    unsigned int numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 4;

    std::vector<std::thread> threads;
    int rowsPerThread = res / numThreads;

    for (unsigned int t = 0; t < numThreads; ++t) {
        int startRow = t * rowsPerThread;
        int endRow = (t == numThreads - 1) ? res : (t + 1) * rowsPerThread;

        threads.emplace_back([=, &vertices]() {
            for (int i = startRow; i < endRow; ++i) {
                float theta = (float)i / res * PI;
                float theta1 = (float)(i + 1) / res * PI;
                for (int j = 0; j < res; ++j) {
                    float phi = (float)j / res * 2.0f * PI;
                    float phi1 = (float)(j + 1) / res * 2.0f * PI;

                    glm::vec3 v1 = sphericalToCartesian(radius, theta, phi);
                    glm::vec3 v2 = sphericalToCartesian(radius, theta, phi1);
                    glm::vec3 v3 = sphericalToCartesian(radius, theta1, phi);
                    glm::vec3 v4 = sphericalToCartesian(radius, theta1, phi1);

                    size_t baseIdx = (size_t)(i * res + j) * 18;
                    vertices[baseIdx + 0] = v1.x; vertices[baseIdx + 1] = v1.y; vertices[baseIdx + 2] = v1.z;
                    vertices[baseIdx + 3] = v2.x; vertices[baseIdx + 4] = v2.y; vertices[baseIdx + 5] = v2.z;
                    vertices[baseIdx + 6] = v3.x; vertices[baseIdx + 7] = v3.y; vertices[baseIdx + 8] = v3.z;
                    vertices[baseIdx + 9] = v2.x; vertices[baseIdx + 10] = v2.y; vertices[baseIdx + 11] = v2.z;
                    vertices[baseIdx + 12] = v4.x; vertices[baseIdx + 13] = v4.y; vertices[baseIdx + 14] = v4.z;
                    vertices[baseIdx + 15] = v3.x; vertices[baseIdx + 16] = v3.y; vertices[baseIdx + 17] = v3.z;
                }
            }
        });
    }

    for (auto & th : threads) th.join();
    return vertices;
}

// Minimal Shaders
const char* vShaderSource = "#version 330 core\n layout(location=0) in vec3 aPos; out vec3 fragPos; uniform mat4 m,v,p; void main(){ gl_Position=p*v*m*vec4(aPos,1.0); fragPos=aPos; }";
const char* fShaderSource = "#version 330 core\n in vec3 fragPos; out vec4 color; void main(){ vec3 normal=normalize(fragPos); float diff=max(dot(normal,vec3(1,1,1)), 0.2); color=vec4(vec3(0.1, 0.4, 0.9) * diff, 1.0); }";

int main() {
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(800, 600, "MT Sphere", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewInit();
    glEnable(GL_DEPTH_TEST);

    // Compile Shader Program
    GLuint vs = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vs, 1, &vShaderSource, NULL); glCompileShader(vs);
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fs, 1, &fShaderSource, NULL); glCompileShader(fs);
    GLuint prog = glCreateProgram(); glAttachShader(prog, vs); glAttachShader(prog, fs); glLinkProgram(prog);

    // Generate Data (Using the Multithreaded function)
    std::vector<float> sphereData = generateSphereVerticesMT(60, 0.8f);

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sphereData.size() * sizeof(float), sphereData.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    while (!glfwWindowShouldClose(window)) {
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(prog);

        // Simple rotation matrix based on time
        glm::mat4 m = glm::rotate(glm::mat4(1.0f), (float)glfwGetTime(), glm::vec3(0, 1, 0));
        glm::mat4 v = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, -3));
        glm::mat4 p = glm::perspective(glm::radians(45.0f), 800.0f/600.0f, 0.1f, 100.0f);

        glUniformMatrix4fv(glGetUniformLocation(prog, "m"), 1, GL_FALSE, glm::value_ptr(m));
        glUniformMatrix4fv(glGetUniformLocation(prog, "v"), 1, GL_FALSE, glm::value_ptr(v));
        glUniformMatrix4fv(glGetUniformLocation(prog, "p"), 1, GL_FALSE, glm::value_ptr(p));

        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, sphereData.size() / 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(prog);
    glfwTerminate();
    return 0;
}

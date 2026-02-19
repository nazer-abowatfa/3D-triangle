#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// ===== Shaders =====

const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"uniform float offsetX;\n"
"void main()\n"
"{\n"
"   gl_Position = vec4(aPos.x + offsetX, aPos.y, aPos.z, 1.0);\n"
"}\0";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec3 triangleColor;\n"
"uniform float alpha;\n"
"void main()\n"
"{\n"
"   FragColor = vec4(triangleColor, alpha);\n"
"}\n\0";

// ===== Global Variables =====

float offsetX = 0.0f;
bool wireframe = false;

// RGB color values
float colorR = 0.1f;
float colorG = 0.4f;
float colorB = 0.9f;

// Alpha value for transparency
float alphaValue = 0.5f; // نصف شفاف

// ===== Input =====

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Move right
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        if (offsetX < 0.5f) offsetX += 0.01f;

    // Move left
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        if (offsetX > -0.5f) offsetX -= 0.01f;

    // Change color of front triangle
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
    {
        colorR = static_cast<float>(rand()) / RAND_MAX;
        colorG = static_cast<float>(rand()) / RAND_MAX;
        colorB = static_cast<float>(rand()) / RAND_MAX;
    }

    // Toggle wireframe
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS)
    {
        wireframe = !wireframe;
        if (wireframe)
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// ===== Main =====

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Z-axis Transparency", NULL, NULL);
    if (!window)
    {
        std::cout << "Failed to create window\n";
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cout << "Failed to init GLEW\n";
        return -1;
    }

    // ===== Enable Z-axis and Transparency =====
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ===== Compile Shaders =====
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

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // ===== Two Triangles =====
    float vertices[] = {
        // Back triangle (static, Z = -0.3)
        -0.5f, -0.5f, -0.3f,
         0.5f, -0.5f, -0.3f,
         0.0f,  0.5f, -0.3f,

         // Front triangle (moving, Z = 0.0)
         -0.5f, -0.5f, 0.0f,
          0.5f, -0.5f, 0.0f,
          0.0f,  0.5f, 0.0f
    };

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // ===== Render Loop =====
    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glBindVertexArray(VAO);

        // ===== Draw back triangle (static, opaque) =====
        glUniform1f(glGetUniformLocation(shaderProgram, "offsetX"), 0.0f);
        glUniform3f(glGetUniformLocation(shaderProgram, "triangleColor"), 0.9f, 0.3f, 0.1f); // orange
        glUniform1f(glGetUniformLocation(shaderProgram, "alpha"), 1.0f);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // ===== Draw front triangle (moving, transparent) =====
        glUniform1f(glGetUniformLocation(shaderProgram, "offsetX"), offsetX);
        glUniform3f(glGetUniformLocation(shaderProgram, "triangleColor"), colorR, colorG, colorB);
        glUniform1f(glGetUniformLocation(shaderProgram, "alpha"), alphaValue);
        glDrawArrays(GL_TRIANGLES, 3, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}
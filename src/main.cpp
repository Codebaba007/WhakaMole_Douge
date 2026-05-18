#include <glad.h>
#include <glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <ctime>

// --- Settings ---
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

struct Mole {
    float x, y;
    float scale = 1.0f;
    float spawnTime = 0.0f;
    float hitTime = 0.0f;
    float lifeSpan = 2.0f; 
    bool hit = false;
};

Mole mole;
int score = 0;

// A 3x3 grid of positions for the "holes"
glm::vec2 holes[9] = {
    glm::vec2(-0.5f,  0.5f), glm::vec2(0.0f,  0.5f), glm::vec2(0.5f,  0.5f), // Top row
    glm::vec2(-0.5f,  0.0f), glm::vec2(0.0f,  0.0f), glm::vec2(0.5f,  0.0f), // Middle row
    glm::vec2(-0.5f, -0.5f), glm::vec2(0.0f, -0.5f), glm::vec2(0.5f, -0.5f)  // Bottom row
};

// --- Shaders ---
const char* vShader = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec2 aTexCoord;\n"
"out vec2 TexCoord;\n"
"uniform mat4 transform;\n"
"void main() {\n"
"   gl_Position = transform * vec4(aPos, 1.0);\n"
"   TexCoord = aTexCoord;\n"
"}";

const char* fShader = "#version 330 core\n"
"out vec4 FragColor;\n"
"in vec2 TexCoord;\n"
"uniform sampler2D moleTexture;\n"
"uniform vec4 overlayColor;\n"
"void main() {\n"
"   vec4 texColor = texture(moleTexture, TexCoord);\n"
"   if(texColor.a < 0.1) discard;\n" 
"   FragColor = texColor * overlayColor;\n"
"}";

// Utility to reset the mole to a new spot
void spawnMole(float now) {
    int holeIndex = rand() % 9; // Pick a random hole (0 through 8)
    mole.x = holes[holeIndex].x;
    mole.y = holes[holeIndex].y;
    mole.scale = 1.0f;
    mole.hit = false;
    mole.spawnTime = now;
}

int main() {
    srand((unsigned int)time(0));
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mole Whacker Ultra", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    // 1. Transparency & Alpha Blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 2. Texture Loading (mole.png or mole.gif)
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    // Make sure you have a real image file named "wack-mole.gif" or ".png" in your project folder!
    unsigned char *data = stbi_load("wack-mole.gif", &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Texture error: " << stbi_failure_reason() << std::endl;
    }
    stbi_image_free(data);

    // 3. Quad Geometry
    float vertices[] = {
         0.5f,  0.5f, 0.0f,  1.0f, 1.0f,
         0.5f, -0.5f, 0.0f,  1.0f, 0.0f,
        -0.5f, -0.5f, 0.0f,  0.0f, 0.0f,
        -0.5f,  0.5f, 0.0f,  0.0f, 1.0f
    };
    unsigned int indices[] = { 0, 1, 3, 1, 2, 3 };

    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO); glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO); glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);

    // 4. Shaders
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vs, 1, &vShader, NULL); glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fs, 1, &fShader, NULL); glCompileShader(fs);
    unsigned int program = glCreateProgram(); glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);

    // Start game
    spawnMole((float)glfwGetTime());
    static bool mousePressedLastFrame = false; 

    // --- Render Loop ---
    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();

        // Background Color (Grass)
        glClearColor(0.2f, 0.4f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // --- Game State & Logic ---
        bool mousePressedNow = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;

        if (mole.hit) {
            // Shrink the mole into the hole
            if (mole.scale > 0.0f) mole.scale -= 0.1f; 
            
            // Wait a brief moment, then spawn a new one
            if (now - mole.hitTime > 0.3f) {
                spawnMole(now);
            }
        } else {
            // Respawn if time runs out
            if (now - mole.spawnTime > mole.lifeSpan) {
                std::cout << "Missed! Mole got away.\n";
                spawnMole(now);
            }

            // Click Detection (Debounced)
            if (mousePressedNow && !mousePressedLastFrame) {
                double mx, my; glfwGetCursorPos(window, &mx, &my);
                float xNDC = (2.0f * (float)mx) / SCR_WIDTH - 1.0f;
                float yNDC = 1.0f - (2.0f * (float)my) / SCR_HEIGHT;

                if (glm::distance(glm::vec2(xNDC, yNDC), glm::vec2(mole.x, mole.y)) < 0.2f) {
                    mole.hit = true;
                    mole.hitTime = now;
                    score++;
                    
                    std::cout << "WHACK! Score: " << score << std::endl;

                    // Make the game harder
                    if (mole.lifeSpan > 0.6f) {
                        mole.lifeSpan -= 0.05f; 
                    }
                }
            }
        }
        mousePressedLastFrame = mousePressedNow;

        // --- Drawing ---
        glUseProgram(program);
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(mole.x, mole.y, 0.0f));
        model = glm::scale(model, glm::vec3(0.4f * mole.scale)); 
        
        glUniformMatrix4fv(glGetUniformLocation(program, "transform"), 1, GL_FALSE, glm::value_ptr(model));
        
        // Flash bright when hit
        if (mole.hit) glUniform4f(glGetUniformLocation(program, "overlayColor"), 2.0f, 2.0f, 2.0f, 1.0f);
        else glUniform4f(glGetUniformLocation(program, "overlayColor"), 1.0f, 1.0f, 1.0f, 1.0f);

        glBindTexture(GL_TEXTURE_2D, texture);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
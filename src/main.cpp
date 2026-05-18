#include <glad.h>
#include <glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <ctime>
#include <vector>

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

glm::vec2 holes[9] = {
    glm::vec2(-0.6f,  0.6f), glm::vec2(0.0f,  0.6f), glm::vec2(0.6f,  0.6f), 
    glm::vec2(-0.6f,  0.0f), glm::vec2(0.0f,  0.0f), glm::vec2(0.6f,  0.0f), 
    glm::vec2(-0.6f, -0.6f), glm::vec2(0.0f, -0.6f), glm::vec2(0.6f, -0.6f)  
};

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
"uniform sampler2D ourTexture;\n"
"uniform vec4 overlayColor;\n"
"void main() {\n"
"   vec4 texColor = texture(ourTexture, TexCoord);\n"
"   if(texColor.a < 0.1) discard;\n" 
"   if(texColor.r > 0.9 && texColor.g > 0.9 && texColor.b > 0.9) discard;\n"
"   FragColor = texColor * overlayColor;\n"
"}";

void spawnMole(float now) {
    int holeIndex = rand() % 9;
    mole.x = holes[holeIndex].x;
    mole.y = holes[holeIndex].y + 0.1f; // Slightly above hole center
    mole.scale = 1.0f;
    mole.hit = false;
    mole.spawnTime = now;
}

unsigned int loadTexture(char const * path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    
    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format = (nrComponents == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
    } else {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }
    return textureID;
}

int main() {
    srand((unsigned int)time(0));
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Mole Whacker Ultra", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;
    
    // Hide the OS cursor so we can draw our own hammer
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    stbi_set_flip_vertically_on_load(true);
    unsigned int texBg = loadTexture("assets/bg_grass.png");
    unsigned int texHole = loadTexture("assets/hole.png");
    unsigned int texMole = loadTexture("assets/mole.png");
    unsigned int texHammer = loadTexture("assets/hammer.png");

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

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vs, 1, &vShader, NULL); glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fs, 1, &fShader, NULL); glCompileShader(fs);
    unsigned int program = glCreateProgram(); glAttachShader(program, vs); glAttachShader(program, fs); glLinkProgram(program);

    spawnMole((float)glfwGetTime());
    static bool mousePressedLastFrame = false; 

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        bool mousePressedNow = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        double mx, my; glfwGetCursorPos(window, &mx, &my);
        float xNDC = (2.0f * (float)mx) / SCR_WIDTH - 1.0f;
        float yNDC = 1.0f - (2.0f * (float)my) / SCR_HEIGHT;

        if (mole.hit) {
            if (mole.scale > 0.0f) mole.scale -= 0.1f; 
            if (now - mole.hitTime > 0.3f) spawnMole(now);
        } else {
            if (now - mole.spawnTime > mole.lifeSpan) {
                std::cout << "Missed! Mole got away.\n";
                spawnMole(now);
            }

            if (mousePressedNow && !mousePressedLastFrame) {
                if (glm::distance(glm::vec2(xNDC, yNDC), glm::vec2(mole.x, mole.y)) < 0.3f) {
                    mole.hit = true;
                    mole.hitTime = now;
                    score++;
                    std::cout << "WHACK! Score: " << score << std::endl;
                    if (mole.lifeSpan > 0.6f) mole.lifeSpan -= 0.05f; 
                }
            }
        }
        mousePressedLastFrame = mousePressedNow;

        glUseProgram(program);
        glUniform4f(glGetUniformLocation(program, "overlayColor"), 1.0f, 1.0f, 1.0f, 1.0f);
        glBindVertexArray(VAO);

        // 1. Draw Background
        glBindTexture(GL_TEXTURE_2D, texBg);
        glm::mat4 modelBg = glm::scale(glm::mat4(1.0f), glm::vec3(2.0f, 2.0f, 1.0f)); 
        glUniformMatrix4fv(glGetUniformLocation(program, "transform"), 1, GL_FALSE, glm::value_ptr(modelBg));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // 2. Draw Holes
        glBindTexture(GL_TEXTURE_2D, texHole);
        for(int i = 0; i < 9; i++) {
            glm::mat4 modelHole = glm::translate(glm::mat4(1.0f), glm::vec3(holes[i].x, holes[i].y, 0.0f));
            modelHole = glm::scale(modelHole, glm::vec3(0.4f)); 
            glUniformMatrix4fv(glGetUniformLocation(program, "transform"), 1, GL_FALSE, glm::value_ptr(modelHole));
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // 3. Draw Mole
        glBindTexture(GL_TEXTURE_2D, texMole);
        if (mole.hit) glUniform4f(glGetUniformLocation(program, "overlayColor"), 2.0f, 0.5f, 0.5f, 1.0f);
        else glUniform4f(glGetUniformLocation(program, "overlayColor"), 1.0f, 1.0f, 1.0f, 1.0f);
        
        float popOffset = 0.0f;
        if (!mole.hit) {
            float progress = (now - mole.spawnTime) / mole.lifeSpan;
            popOffset = sin(progress * 3.14159f) * 0.15f; 
        }
        
        glm::mat4 modelMole = glm::translate(glm::mat4(1.0f), glm::vec3(mole.x, mole.y + popOffset, 0.0f));
        modelMole = glm::scale(modelMole, glm::vec3(0.4f * mole.scale)); 
        glUniformMatrix4fv(glGetUniformLocation(program, "transform"), 1, GL_FALSE, glm::value_ptr(modelMole));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // 4. Draw Hammer Cursor
        glBindTexture(GL_TEXTURE_2D, texHammer);
        glUniform4f(glGetUniformLocation(program, "overlayColor"), 1.0f, 1.0f, 1.0f, 1.0f);
        glm::mat4 modelHammer = glm::translate(glm::mat4(1.0f), glm::vec3(xNDC + 0.15f, yNDC - 0.15f, 0.0f));
        if (mousePressedNow) {
            modelHammer = glm::rotate(modelHammer, glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        }
        modelHammer = glm::scale(modelHammer, glm::vec3(0.5f));
        glUniformMatrix4fv(glGetUniformLocation(program, "transform"), 1, GL_FALSE, glm::value_ptr(modelHammer));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
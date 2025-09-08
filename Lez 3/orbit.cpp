#include <cmath>
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>

#include "shader.h"


#include <vector>
#include <iostream>
#include <ostream>


// g++ orbit.cpp glad.c -o orbit -I./include -lglfw -lGL -ldl -lpthread


void processInput(GLFWwindow *window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;

int main()
{
    glfwInit(); 
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Prima finestra", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    } 
    glfwMakeContextCurrent(window); 

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);   
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    Shader circle_Shader("circle.vs", "circle.fs");
    Shader ray_Shader("ray.vs", "ray.fs");


    //questo poi lo rendiamo una funzione
    int N_triangles = 100;
    float radius = 0.3f;
    std::vector<float> circle_vertices((N_triangles+1) * 3);
    circle_vertices[0] = 0.0f; // centro x
    circle_vertices[1] = 0.0f; // centro y
    circle_vertices[2] = 0.0f; // centro z
    for (int i=0; i<N_triangles; i++)
    {
        float angle = 2.0f * M_PI* float(i) / float(N_triangles);
        circle_vertices[i * 3 + 3] = cos(angle) * radius;       // x
        circle_vertices[i * 3 + 4] = sin(angle) * radius;   // y
        circle_vertices[i * 3 + 5] = 0.0f;                 // z
    }

    //questi indici indicano i set di vertici che ciascun triangolo deve utilizzare
    std::vector<unsigned int> circle_indices(N_triangles * 3);
    for (int i=0; i<N_triangles; i++)
    {
        circle_indices[i * 3] = 0; // centro
        circle_indices[i * 3 + 1] = i + 1; // vertice corrente
        circle_indices[i * 3 + 2] = (i + 1) % N_triangles + 1; // prossimo vertice
    }

    std::vector<float> ray_vertices = {
        //posizioni                   
        0.0f, 0.05f, 0.0f,  
        0.0f, -0.05f, 0.0f,     
        0.05f, 0.0f, 0.0f
    };

    std::vector<float> offset(2);

    // Circle
    unsigned int circle_VBO, circle_VAO, circle_EBO;
    glGenVertexArrays(1, &circle_VAO);
    glGenBuffers(1, &circle_VBO);
    glGenBuffers(1, &circle_EBO);

    glBindVertexArray(circle_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, circle_VBO);
    glBufferData(GL_ARRAY_BUFFER, circle_vertices.size() * sizeof(float), circle_vertices.data(), GL_STATIC_DRAW); //.data passa il puntatore al primo elemento, come se fosse un array standard

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, circle_EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, circle_indices.size() * sizeof(unsigned int), circle_indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Ray
    unsigned int ray_VBO, ray_VAO;
    glGenVertexArrays(1, &ray_VAO);
    glGenBuffers(1, &ray_VBO);

    glBindVertexArray(ray_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, ray_VBO);
    glBufferData(GL_ARRAY_BUFFER, ray_vertices.size() * sizeof(float), ray_vertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

        while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        //Draw circle
        circle_Shader.use();
        glBindVertexArray(circle_VAO);
        glDrawElements(GL_TRIANGLES, circle_indices.size(), GL_UNSIGNED_INT, 0);

        // Draw ray
        ray_Shader.use();
        float timeValue = glfwGetTime();
        offset[0] = sin(timeValue) * 0.5f;
        offset[1] = cos(timeValue) * 0.5f;
        ray_Shader.setVec2("offset", offset);

        glBindVertexArray(ray_VAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);


        glfwSwapBuffers(window);
        glfwPollEvents(); 
    }

    glDeleteVertexArrays(1, &circle_VAO);
    glDeleteVertexArrays(1, &ray_VAO);
    glDeleteBuffers(1, &circle_VBO);
    glDeleteBuffers(1, &circle_EBO);
    glDeleteBuffers(1, &ray_VBO);

    glfwTerminate();
    return 0;
}
#include <cmath>
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>

#include "shader.h"


#include <vector> //meglio per robe che cambiano dimensione, se no uso un array
#include <iostream>
#include <ostream>

// g++ first_ray.cpp glad.c -o first_ray -I./include -lglfw -lGL -ldl -lpthread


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
    Shader trail_Shader("trail.vs", "trail.fs");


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

    std::vector<float> ray_head_vertices = {
        //posizioni                   
        -1.0f, 0.02f, 0.0f,  
        -1.0f, -0.02f, 0.0f,     
        -0.97f, 0.0f, 0.0f
    };


    int max_trail_length = 200;
    float ray_speed = 0.2f; // unità al secondo
    float initial_x = -1.0f;
    float initial_y = 0.0f;

    std::vector<float> ray_trail;
    ray_trail.push_back(initial_x);
    ray_trail.push_back(initial_y);
    ray_trail.push_back(0.0f);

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

    // Ray_head
    unsigned int ray_head_VBO, ray_head_VAO;
    glGenVertexArrays(1, &ray_head_VAO);
    glGenBuffers(1, &ray_head_VBO);

    glBindVertexArray(ray_head_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, ray_head_VBO);
    glBufferData(GL_ARRAY_BUFFER, ray_head_vertices.size() * sizeof(float), ray_head_vertices.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    //Ray_trail
    unsigned int ray_trail_VBO, ray_trail_VAO;
    glGenVertexArrays(1, &ray_trail_VAO);
    glGenBuffers(1, &ray_trail_VBO);

    glBindVertexArray(ray_trail_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, ray_trail_VBO);
    glBufferData(GL_ARRAY_BUFFER, ray_trail.size() * sizeof(float), ray_trail.data(), GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3* sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

        while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        //calcoli

        //l'offset è lo spostamento che avviene ad ogni frame. in realtà è "cumulativo", cioè si accumula nel tempo e rappresenta ad ogni frame la totalità della strada percorsa dall'inizio
        float timeValue = glfwGetTime();
        offset[0] = timeValue * ray_speed;
        offset[1] = 0.0f * ray_speed;

        //calcolo la posizione attuale del raggio
        float current_ray_x = initial_x + offset[0];
        float current_ray_y = initial_y + offset[1];

        //aggiorno la posizione della coda del raggio
        ray_trail.push_back(current_ray_x);
        ray_trail.push_back(current_ray_y);
        ray_trail.push_back(0.0f);

        //limito la lunghezza della coda del raggio, rimuovendo le posizioni troppo vecchie
        if (ray_trail.size() > max_trail_length * 3)
        {
            ray_trail.erase(ray_trail.begin(), ray_trail.begin() + 3);
        }

        //metto tutte le posizioni nel VBO in modo da mandarle alla GPU tutte insieme per disegnare
        glBindBuffer(GL_ARRAY_BUFFER, ray_trail_VBO);
        glBufferData(GL_ARRAY_BUFFER, ray_trail.size() * sizeof(float), ray_trail.data(), GL_DYNAMIC_DRAW);

        //Draw circle
        circle_Shader.use();
        glBindVertexArray(circle_VAO);
        glDrawElements(GL_TRIANGLES, circle_indices.size(), GL_UNSIGNED_INT, 0);

        // Draw ray_head
        ray_Shader.use();
        ray_Shader.setVec2("offset", offset);

        glBindVertexArray(ray_head_VAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        // Draw ray_trail
        trail_Shader.use();
        glBindVertexArray(ray_trail_VAO);
        glDrawArrays(GL_LINE_STRIP, 0, ray_trail.size() / 3);

        glfwSwapBuffers(window);
        glfwPollEvents(); 
    }

    glDeleteVertexArrays(1, &circle_VAO);
    glDeleteVertexArrays(1, &ray_head_VAO);
    glDeleteBuffers(1, &circle_VBO);
    glDeleteBuffers(1, &circle_EBO);
    glDeleteBuffers(1, &ray_head_VBO);
    glDeleteVertexArrays(1, &ray_trail_VAO);
    glDeleteBuffers(1, &ray_trail_VBO);

    glfwTerminate();
    return 0;
}
#include <cmath>
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>

#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp> //matematica e vettori in openGL

#include "shader.h"
#include "cosmic.h"


#include <vector> 
#include <iostream>
#include <ostream>

// g++ first_ray_new.cpp glad.c -o first_ray_new -I./include -lglfw -lGL -ldl -lpthread

void processInput(GLFWwindow *window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}
//sta funzione per ora le lascio qui a chillare, poi le sistemo

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;



int main()
{

    //creo il contesto
    GLFWwindow* window = nullptr;
    if (!initOpenGL(window)) {
        return -1;
    }

    //creo gli shader program
    Shader circle_Shader("circle.vs", "circle.fs");
    Shader trail_Shader("trail.vs", "trail.fs");




    //inizializzo le variabili
    double scalingFactor = 10.0;
    float M = 1.0; 
    int N_triangles = 100;
    float Rs = 2.0 * M; 

    BH black_hole(M);
    black_hole.init(N_triangles, scalingFactor);



    //creo il raggio
    std::vector<Ray> all_rays;
    int n_rays = 300;
    // double b = 6; // PARAMETRO D'IMPATTO: Prova a cambiarlo! Valori critici sono attorno a 5.2
    // glm::vec3 pos = glm::vec3(-35.0, b, 0.0); //posizione iniziale del raggio "reale", prima di applicare il fattore di scala
    int max_trail_length = 10000;

    double start_x = -10.0;     // Tutti i raggi partono dalla stessa ascissa (bordo sinistro)
    double y_max = 9.0;        // Limite superiore del muro
    double y_min = -9.0;       // Limite inferiore del muro
    double y_spacing = (y_max - y_min) / (n_rays - 1); // Spaziatura tra i raggi

    for (int i = 0; i < n_rays; ++i) {
        double b = y_min + i * y_spacing; // Modifica il valore di b per ogni raggio
        glm::vec3 pos = glm::vec3(start_x, b, 0.0); //posizione iniziale del raggio "reale", prima di applicare il fattore di scala

        all_rays.emplace_back(pos, b, max_trail_length, scalingFactor);
    }

    for (Ray& ray : all_rays) {
        ray.initOpenGL(); // Inizializza le risorse OpenGL per il raggio
    }

    while (!glfwWindowShouldClose(window))
    {
        processInput(window);

        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        //calcoli
        float currentFrame = glfwGetTime();
        static float lastFrame = 0.0f;
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Update ray
        for (Ray& ray : all_rays) {
            ray.update();
        }

        //Draw circle
        black_hole.draw(circle_Shader);

        for (Ray& ray : all_rays) {
            ray.draw(trail_Shader);
        }
        // ray.Debug();

        glfwSwapBuffers(window);
        glfwPollEvents(); 
    }

    black_hole.destroyOpenGL();

    for (Ray& ray : all_rays) {
        ray.destroyOpenGL();
    }

    glfwTerminate();
    return 0;
}
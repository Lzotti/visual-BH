#include <cmath>
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>

#include <glm/glm.hpp> //matematica e vettori in openGL

#include "shader.h"


#include <vector> 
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


    float M = 1.0; // massa del buco nero in unità geometriche
    //questo poi lo rendiamo una funzione
    int N_triangles = 100;
    float Rs = 2.0 * M; //raggio di schwarzchild per M=1, unità geometriche
    float Rs_screen = Rs / 20.0; //raggio di schwarzchild per M=1, unità geometriche e riscalato di 20 rispetto alle coordinate dello schermo
    std::vector<float> circle_vertices((N_triangles+1) * 3);
    circle_vertices[0] = 0.0f; // centro x
    circle_vertices[1] = 0.0f; // centro y
    circle_vertices[2] = 0.0f; // centro z
    for (int i=0; i<N_triangles; i++)
    {
        float angle = 2.0f * M_PI* float(i) / float(N_triangles);
        circle_vertices[i * 3 + 3] = cos(angle) * Rs_screen;       // x
        circle_vertices[i * 3 + 4] = sin(angle) * Rs_screen;   // y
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

    //definisco una posizione iniziale del centro del triangolo, e poi definisco i vertici in base a quella posizione, sarà più facile il dopo così
    glm::vec2 initial_head_pos(+0.0f, 0.0f);

    std::vector<float> ray_head_vertices = {
        //posizioni                   
        initial_head_pos.x, initial_head_pos.y + 0.02f, 0.0f,  
        initial_head_pos.x, initial_head_pos.y - 0.02f, 0.0f,     
        initial_head_pos.x + 0.02f, initial_head_pos.y, 0.0f
    };

    //"lunghezza" della scia
    int max_trail_length = 10000;


    // double r_start = 20.0; // Distanza iniziale "lontana"

    // Stato iniziale del raggio inizio ad usare delle coordinate polari
    double b = 6.0; // PARAMETRO D'IMPATTO: Prova a cambiarlo! Valori critici sono attorno a 5.2
    double phi = M_PI; //angolo attuale
    double r = 20.0; // Distanza iniziale (fattore di scala del nostro mondo)
    double u = 1.0 / r;

    // Questo definisce il "parametro d'impatto". du/dphi = v
    // v=0 -> caduta radiale.
    // v < 0 -> si avvicina con un momento angolare.
    double v = -sqrt( (1.0/(b*b)) - (1.0/(r*r)) * (1.0 - Rs/r)); // con M=1, devo vedere bene come si effettua il calcolo 

    glm::vec2 ray_position;
    ray_position.x = static_cast<float>(r * cos(phi) / 20.0); // Dividiamo per il fattore di scala
    ray_position.y = static_cast<float>(r * sin(phi) / 20.0);

    std::cout << "Initial Ray Position X: " << ray_position.x << std::endl; // Debug: stampa la posizione x del raggio
    std::cout << "Initial Ray Position Y: " << ray_position.y << std::endl; // Debug: stampa la posizione y del raggio

    // la scia deve comunque essere un vector per tenere dentro tutte le posizioni
    // FORSE si può usare un vector di vec3, lo proviamo in futuro
    std::vector<float> ray_trail;
    ray_trail.push_back(ray_position.x);
    ray_trail.push_back(ray_position.y);
    ray_trail.push_back(0.0f);

    glm::vec2 offset(0.0f, 0.0f);


    double dphi = 0.001; //passo di integrazione angolare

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
        //visto che i frame dipendono dalla velocità del pc, il deltaTime mi slega da ciò e mi lega al tempo reale passato, rendendo la simulazione più fluida e realistica
        float currentFrame = glfwGetTime();
        //in questo modo, usando static float, il valore di lastFrame viene mantenuto tra i vari frame e non viene reinizializzato a 0 ogni volta
        static float lastFrame = 0.0f;
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;


        // Dentro il while, dopo il calcolo del deltaTime
        for (int i = 0; i < 10; ++i) 
        {
            // Equazioni della geodetica (Eulero)
            double du = v * dphi;
            double dv = (3.0 * M * u * u - u) * dphi; // Con M=1

            // Aggiorna lo stato
            u += du;
            // std::cout << "u: " << u << std::endl; // Debug: stampa il valore di u
            // std::cout << "r: " << 1.0 / u << std::endl; // Debug: stampa il valore di r
            v += dv;
            phi += dphi;
        }

        double current_r = 1.0 / u;


        //lo scrivo così ora che ho un solo raggio, ma quando avrò più raggi dovrò trovare il modo di interrompere la simulazione solo per il singolo raggio. magari facendo funzioni esterne per aggiornamento e disegno del raggio, e una classe che le gestisca
        if(std::fabs(current_r) < Rs)
        {
            std::cout << "Il raggio ha attraversato l'orizzonte degli eventi." << std::endl;
            break; // Esci dal ciclo se il raggio attraversa l'orizzonte degli eventi
        }

        // AGGIUNGI QUESTO CONTROLLO:
        if (u < 0) {
            std::cout << "Instabilità numerica: u è diventato negativo. Fermo il raggio." << std::endl;
            // In futuro, qui imposteremo un flag tipo raggio.isActive = false;
            break; 
        }


        ray_position.x = static_cast<float>(current_r * cos(phi) / 20.0); // Dividiamo per il fattore di scala
        std::cout << "Ray Position X: " << ray_position.x << std::endl; // Debug: stampa la posizione x del raggio
        ray_position.y = static_cast<float>(current_r * sin(phi) / 20.0);
        std::cout << "Ray Position Y: " << ray_position.y << std::endl; // Debug: stampa la posizione y del raggio
        //aggiorno la posizione della coda del raggio
        ray_trail.push_back(ray_position.x);
        ray_trail.push_back(ray_position.y);
        ray_trail.push_back(0.0f);

        //limito la lunghezza della coda del raggio, rimuovendo le posizioni troppo vecchie
        if (ray_trail.size() > max_trail_length * 3)
        {
            ray_trail.erase(ray_trail.begin(), ray_trail.begin() + 3);
        }

        //calcolo l'offset ossia lo spostamento della testa del raggio rispetto alla sua posizione iniziale
        offset = ray_position;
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
    glDeleteVertexArrays(1, &ray_trail_VAO);
    glDeleteBuffers(1, &ray_trail_VBO);

    glfwTerminate();
    return 0;
}
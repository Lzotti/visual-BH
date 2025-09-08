#ifndef COSMIC_H
#define COSMIC_H

#include <cmath>
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>

#include <glm/ext/vector_float3.hpp>
#include <glm/glm.hpp> //matematica e vettori in openGL

#include <vector> 
#include <iostream>
#include <ostream>

#include "shader.h"

struct Ray {
    double b, phi, u, v, M_BH; //parametro d'impatto, angolo attuale, 1/r, dr/dphi, massa del buco nero
    double scalingFactor;
    int max_trail_length;
    bool isActive;
    glm::vec3 current_pos;
    std::vector<glm::vec3> trail;
    GLuint vao = 0;
    GLuint vbo = 0;

    double dphi; //passo di integrazione angolare SARA DA LEGARE ALLA FISICA

    // Costruttore per adesso funziona proprio male, perchè usare b come parametro d'impatto, che è anche y è mega storto, poi mi metto a sistemare tutto
    // Ray(double b,  double r, int max_trail_length, double phi = M_PI, double scalingFactor = 1.0, double M_BH = 1.0)
    //     : b(b), phi(phi), u(1.0 / r), max_trail_length(max_trail_length), isActive(true), scalingFactor(scalingFactor), M_BH(M_BH)
    // {
    //     current_pos = glm::vec3(r * cos(phi) / scalingFactor, r * sin(phi) / scalingFactor, 0.0f);//ricordo fattore di scala quando disegno
    //     trail.push_back(current_pos);

    //     v = -sqrt( (1.0/(b*b)) - (1.0/(r*r)) * (1.0 - 2.0 * M_BH / r)); // con M=1, devo vedere bene come si effettua il calcolo
    // }

    //costruttore cartesiano che non capisco una fava maura cannolo
    Ray(glm::vec3 pos, double b, int max_trail_length, double scalingFactor = 1.0, double M_BH = 1.0) // passo la posizione nello schermo, non scalata
        : b(b), max_trail_length(max_trail_length), isActive(true), scalingFactor(scalingFactor), M_BH(M_BH)
    {
        double r = sqrt(pos.x * pos.x + pos.y * pos.y) ; //ricordo fattore di scala quando disegno
        phi = atan2(pos.y, pos.x);
        u = 1.0 / r;

        if (pos.y < 0){
            dphi = +0.001; //se il raggio parte sotto l'asse x, dphi deve essere positivo
        }
        else {
            dphi = -0.001; //se il raggio parte sopra l'asse x, dphi deve essere negativo
        }

        //check caduta radiale-> non funziona per nulla ora... capiremo poi
        if(b == 0){
            v = 0;
        }
        else{
            v = -sqrt( (1.0/(b*b)) - (1.0/(r*r)) * (1.0 - 2.0 * M_BH / r)); // con M=1, devo vedere bene come si effettua il calcolo
        }   

        if (pos.y<0){
            v = -v;             //TUTTO DA RISCRIVERE IN MODO PIÙ CORRETTO E LEGGIBILE
        }

        current_pos = glm::vec3(pos.x / scalingFactor, pos.y / scalingFactor, 0.0f);
        trail.push_back(current_pos);
    }

    //inizializzatore di OpenGL da usare SOLO dopo la creazione del contesto
    void initOpenGL() {
        // Sicurezza: non fare nulla se le risorse sono già state create
        if (vao != 0) return;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);

        //PER MASSIMA COMPATIBILITÀ DOVREI APPIATTIRE TRAIL, CHE È UN VECTOR DI VEC3 IN UN VECTOR DI FLOAT. SE FUNZIONA ASPETTO A FARLO
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, trail.size() * sizeof(glm::vec3), nullptr, GL_DYNAMIC_DRAW); // Allocazione iniziale VALUTO SE LASCIARE NULLPTR

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
        glEnableVertexAttribArray(0);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }


    void update(){ //sta funzione sarà da rifare nel caso, che devo mettere rk4 e legare al tempo 
        if (!isActive) return;
        double Rs = 2.0 * M_BH; //raggio di schwarzchild per M=1, unità geometriche
        int steps = 10; //sarà pure lui da legare e capire, per ora lo lasciamo così
        double r = 1.0 / u;

        // QUA TUTTO DA RIVEDERE BENE
        for (int i = 0; i < steps; ++i) 
        {
            // Equazioni della geodetica (Eulero)
            double du = v * dphi;
            double dv = (3.0 * M_BH * u * u - u) * dphi; // Con M=1

            // Aggiorna lo stato
            u += du;
            // std::cout << "u: " << u << std::endl; // Debug: stampa il valore di u
            // std::cout << "r: " << 1.0 / u << std::endl; // Debug: stampa il valore di r
            v += dv;
            phi += dphi;
        }
        r = 1.0 / u;
        //check sulla posizione della particella
        if (fabs(r) < Rs) {
            // La particella ha attraversato l'orizzonte degli eventi
            isActive = false;
        }

        this->tooDistant();

        current_pos = glm::vec3(r * cos(phi) / scalingFactor, r * sin(phi) / scalingFactor, 0.0f);
        trail.push_back(current_pos);
        if(trail.size() > max_trail_length){
            trail.erase(trail.begin()); //rimuovo il primo elemento
        }

        // Aggiorna il VBO con le nuove posizioni della scia
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, trail.size() * sizeof(glm::vec3), trail.data(), GL_DYNAMIC_DRAW); // Allocazione
    }

    void draw(Shader& shader){
        if (vao == 0) return; // Sicurezza: non fare nulla se le risorse non sono state create
        // Disegno la scia
        shader.use();
        glBindVertexArray(vao);
        glDrawArrays(GL_LINE_STRIP, 0, trail.size());
        glBindVertexArray(0);
    }

    void tooDistant() {
        if ((pow(current_pos.x, 2) + pow(current_pos.y, 2)) > 10.0 ) { // distanza > 10 nelle coordinate della finestra, non in quelle reali
            isActive = false;
            // std::cout << "Ray is too distant and has been deactivated." << std::endl;
        }
    }

    void destroyOpenGL() {
        if (vao != 0) {
            glDeleteVertexArrays(1, &vao);
            vao = 0;
        }
        if (vbo != 0) {
            glDeleteBuffers(1, &vbo);
            vbo = 0;
        }
    }

    //distruttore
    ~Ray() {
    }

    void Debug() {
        std::cout << "Ray Debug Info:" << std::endl;
        std::cout << "Current Position: (" << current_pos.x << ", " << current_pos.y << ", " << current_pos.z << ")" << std::endl;
        std::cout << "Trail Length: " << trail.size() << std::endl;
        std::cout << "Is Active: " << (isActive ? "Yes" : "No") << std::endl;
    }
};




//---------------------------------------------------------------------------------------------------------------------------------------------------
//BH struct

struct BH{
    double M; // massa del buco nero
    double Rs; // raggio di Schwarzschild
    double scalingFactor;
    std::vector<float> circle_vertices; // vertici del cerchio
    std::vector<unsigned int> circle_indices; // indici del cerchio

    //parte di openGL
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;

    BH(double M) : M(M), Rs(2.0 * M) {} // con G=c=1

    void init ( int N_triangles, double scalingFactor){
        this->scalingFactor = scalingFactor;
        float Rs_screen = Rs / scalingFactor; //raggio di schwarzchild per M=1, unità geometriche e riscalato di 20 rispetto alle coordinate dello schermo
        circle_vertices.resize((N_triangles+1) * 3);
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
        circle_indices.resize(N_triangles * 3);
        for (int i=0; i<N_triangles; i++)
        {
            circle_indices[i * 3] = 0; // centro
            circle_indices[i * 3 + 1] = i + 1; // vertice corrente
            circle_indices[i * 3 + 2] = (i + 1) % N_triangles + 1; // prossimo vertice
        }

    
        //parte di openGL
        if (vao != 0) return;
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, circle_vertices.size() * sizeof(float), circle_vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, circle_indices.size() * sizeof(unsigned int), circle_indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindVertexArray(0);
    }

    void draw(Shader& shader){
        if (vao == 0) return; // Sicurezza: non fare nulla se le risorse non sono state create

        shader.use();
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, circle_indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void destroyOpenGL(){
        if (vao != 0) {
            glDeleteVertexArrays(1, &vao);
            vao = 0;
        }
        if (vbo != 0) {
            glDeleteBuffers(1, &vbo);
            vbo = 0;
        }
        if (ebo != 0) {
            glDeleteBuffers(1, &ebo);
            ebo = 0;
        }
    }
};






//----------------------------------------------------------------------------------------------------------------------------------------------------
//additional functions

//questa poi la devo sistemare con quella dopo
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

bool initOpenGL(GLFWwindow*& window, unsigned int SCR_WIDTH = 800, unsigned int SCR_HEIGHT = 800, const char* title = "OpenGL Window") {
    glfwInit(); 
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, title, NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return false;
    } 
    glfwMakeContextCurrent(window); 

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);   
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return false;
    }

    return true;
}



#endif

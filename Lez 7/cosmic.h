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
    double r, phi, vr, vphi, b, Rs; // coordinate polari e velocità radiale e angolare
    double M_BH; //parametro d'impatto, angolo attuale, 1/r, dr/dphi, massa del buco nero
    double scalingFactor;
    int max_trail_length;
    bool isActive;
    glm::vec3 current_pos;
    std::vector<glm::vec3> trail;
    GLuint vao = 0;
    GLuint vbo = 0;

    //costruttore cartesiano che non capisco una fava maura cannolo
    Ray(glm::vec3 pos, glm::vec3 vel, int max_trail_length, double scalingFactor = 1.0, double mass = 1.0) // passo la posizione nello schermo, non scalata
        : max_trail_length(max_trail_length), isActive(true), scalingFactor(scalingFactor), M_BH(mass)
    {
        r = sqrt(pos.x * pos.x + pos.y * pos.y) ; //ricordo fattore di scala quando disegno
        phi = atan2(pos.y, pos.x);
        b = fabs(pos.x * vel.y - pos.y * vel.x);
        Rs = 2.0 * M_BH; //raggio di Schwarzschild
        //calcolo velocità

        if (r>1e-6){ //piccolo controllo per non dividere per 0, in teoria con Rs non dovrebbe comunque succedere 
            vr = (pos.x * vel.x + pos.y * vel.y) / r;
            vphi = (pos.x * vel.y - pos.y * vel.x) / (r * r);
        }
        else{
            vr = 0;
            vphi = 0;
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

    private:
        struct State { double r, phi, vr, vphi; };
        struct Derivatives { double dr, dphi, dvr, dvphi; };
        //devo commentare ma ho capito
        Derivatives evaluate (const State& s){
            Derivatives d;

            double L = b; // Momento angolare = parametro d'impatto

            d.dr = s.vr;
            d.dphi = s.vphi;
            d.dvr = (L*L / (s.r*s.r*s.r)) * (1.0 - Rs / s.r) - (M_BH / (s.r*s.r));
            d.dvphi = -2.0 / s.r * s.vr * s.vphi;
            return d;
    }
        

    public:

    void update(float deltaTime){ //sta funzione sarà da rifare nel caso, che devo mettere rk4 e legare al tempo 
        if (!isActive) return;

        // Leghiamo il passo di integrazione al tempo reale
        double dt = deltaTime ; // sim_speed = 0.2
        int steps = 5; // Facciamo più passi per frame per maggiore precisione
        double step_size = dt / steps;

        for (int i = 0; i < steps; ++i) {
            State current_state = {r, phi, vr, vphi};
            
            Derivatives k1 = evaluate(current_state);
            State s2 = {r + k1.dr*step_size/2.0, phi + k1.dphi*step_size/2.0, vr + k1.dvr*step_size/2.0, vphi + k1.dvphi*step_size/2.0};
            Derivatives k2 = evaluate(s2);
            State s3 = {r + k2.dr*step_size/2.0, phi + k2.dphi*step_size/2.0, vr + k2.dvr*step_size/2.0, vphi + k2.dvphi*step_size/2.0};
            Derivatives k3 = evaluate(s3);
            State s4 = {r + k3.dr*step_size, phi + k3.dphi*step_size, vr + k3.dvr*step_size, vphi + k3.dvphi*step_size};
            Derivatives k4 = evaluate(s4);

            // Aggiornamento finale
            r += (k1.dr + 2*k2.dr + 2*k3.dr + k4.dr) / 6.0 * step_size;
            phi += (k1.dphi + 2*k2.dphi + 2*k3.dphi + k4.dphi) / 6.0 * step_size;
            vr += (k1.dvr + 2*k2.dvr + 2*k3.dvr + k4.dvr) / 6.0 * step_size;
            vphi += (k1.dvphi + 2*k2.dvphi + 2*k3.dvphi + k4.dvphi) / 6.0 * step_size;
        }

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

    void draw(Shader& shader) const{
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

#include <cmath>
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>
#include <iostream>
#include <ostream>

// g++ circle.cpp glad.c -o circle -I./include -lglfw -lGL -ldl -lpthread

const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    void main() {
        gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);
    }
)"; 

const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    void main() {
        FragColor = vec4(1.0f, 0.0f, 0.0f, 1.0f); // Un bel colore rosso
    }
)"; 


void processInput(GLFWwindow *window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}


void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;


int main(){

    glfwInit(); //inizializza GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4); //configura GLFW per usare OpenGL 4.6
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // imposta il profilo OpenGL con il core profile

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


    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader); //compila lo shader
    int  success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);

    if(!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if(!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }


    unsigned int shaderProgram;
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader); 
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram); 

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if(!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    // voglio disegnare un cerchio, formato da tanti triangoli con lo stesso centro. stavolta utilizzo raggio 1, ma nel caso moltiplicare i veritici per un raggio e sommare ai vertici una quantità permette cerchi di diverse posizioni e dimensioni 
    int N_triangles = 100;
    float vertices[(N_triangles+1) * 3];
    vertices[0] = 0.0f; // centro x
    vertices[1] = 0.0f; // centro y
    vertices[2] = 0.0f; // centro z
    for (int i=0; i<N_triangles; i++)
    {
        float angle = 2.0f * M_PI* float(i) / float(N_triangles);
        vertices[i * 3 + 3] = cos(angle);       // x
        vertices[i * 3 + 4] = sin(angle);   // y
        vertices[i * 3 + 5] = 0.0f;                 // z
    }

    //questi indici indicano i set di vertici che ciascun triangolo deve utilizzare
    unsigned int indices[N_triangles * 3];
    for (int i=0; i<N_triangles; i++)
    {
        indices[i * 3] = 0; // centro
        indices[i * 3 + 1] = i + 1; // vertice corrente
        indices[i * 3 + 2] = (i + 1) % N_triangles + 1; // prossimo vertice
    }


    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    unsigned int EBO; //element buffer object, serve a memorizzare gli indici
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);  
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    //chiamiamo il bind buffer e copiamo dentro i dati esattamente come il VBO. anche qui bisogna farlo in mezzo a due bind e unbind del VAO. ovviamente cambia tipo di buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);  



    glBindBuffer(GL_ARRAY_BUFFER, 0); 
    glBindVertexArray(0);

    // inserire e togliere la visualizzazione dei soli spigoli, senza facce riempite
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); 
    // glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    while(!glfwWindowShouldClose(window)) 
    {
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f); 
        glClear(GL_COLOR_BUFFER_BIT); 

        processInput(window); 
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);  //il Vao tiene dentro anche l'ultima chiamata di un bind di EBO mentre era bindato lui stesso, quindi il VAO tiene anche il rispettivo EBO, topperia.
        //usiamo la funzione draw elements che prende tipo di cose da disegnare, numero totale vertici di quelle cose, tipo degli indici e tipo offset, boh rileggo un po' 
        glDrawElements(GL_TRIANGLES, N_triangles * 3, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();  
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}
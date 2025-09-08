#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>
#include <iostream>
#include <ostream>


// g++ triangle.cpp glad.c -o triangle -I./include -lglfw -lGL -ldl -lpthread


// Vertex Shader: dice alla GPU dove posizionare i vertici è scritto in GLSL e viene passato così alla cpu. normalmente sta in un altro file ed è più complicato. spiegazioni degli argomenti a https://learnopengl.com/Getting-started/Hello-Triangle
const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    void main() {
        gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);
    }
)"; //molto semplice perchè ci immaginiamo i dati già precisi perfetti, senzza bisogno di alcuna trasformazione.

// Fragment Shader: dice alla GPU di che colore colorare i pixel. stesse caratteristiche del vertex shader
const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;
    void main() {
        FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f); // Un bel colore arancione
    }
)"; //molto ez, facciamo tutto arancione qua

// funzione che chiude la finestra se è stato premuto esc
void processInput(GLFWwindow *window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}
//funzione che ridimensiona il viewport quando la finestra viene ridimensionata
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// settings
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;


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
    } //check se la finestra è stata creata con successo
    glfwMakeContextCurrent(window); // rende il contesto della finestra la finestra corrente per il thread principale

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);   //imposta su che parte della finestra mostrare le cose e richiama la funzione se la finestra viene ridimensionata così da mantenere le proporzioni e posizioni relative ai bordi.
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    } // inizializza GLAD


    //creo un oggetto shader come vertex shader
    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);

    /*The glShaderSource function takes the shader object to compile to as its first argument.
    The second argument specifies how many strings we're passing as source code, which is only one.
    The third parameter is the actual source code of the vertex shader and we can leave the 4th parameter to NULL.*/
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader); //compila lo shader

    //VERIFICHIAMO se tutto è andato a buon fine
    //preparo variabili per successo, eventuale messaggio di errore e faccio il check
    int  success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);

    if(!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }




    //faccio uguale con il fragment shader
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


    //linkiamo le shaders tramite uno shaders program
    unsigned int shaderProgram;
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader); //attacchiamo le shaders
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram); //linkiamo le shaders

    //cancello gli oggetti shaders che non servono più, son già linkati nel programma
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    //check se tutto ha funzionato: (simile a prima, stavolta non c'è glGetShaderiv ma Program, e lo stesso per ottenere l'infolog)
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if(!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }



    //per un triangolo, do le coordinate dei vertici. devono essere in 3d, normalizzate tra -1 e 1, float e con 0.0 nel centro della finestra
    float vertices[] = {
        -0.5f, -0.5f, 0.0f,
        0.5f, -0.5f, 0.0f,
        0.0f,  0.5f, 0.0f
    };  


    //ogni oggetto ha un tot di robe che lo identificano e fanno funzionare, che altrimenti dovrebbero essere chiamate ogni volta. il VAO memorizza il set di info per ogni oggetto così basta una chiamata sola ed ez
    unsigned int VAO;
    glGenVertexArrays(1, &VAO);
    // bind the Vertex Array Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s).
    glBindVertexArray(VAO);

    //in genere bindi il VAO stabilisci tutto, poi crei tutti gli altri VAO e VBO e tutto. quando devi disegnare una cosa bindi il VAO giusto, disegni e poi unbindi

    // il VBO è il vertex buffer object, serve a memorizzare tanti veritici per mandarli tutti insieme alla gpu e salvarli là. il processo lento è il passaggio dei vertici da CPU a GPU quindi meglio passarne tanti tutti insieme
    unsigned int VBO;
    glGenBuffers(1, &VBO); //queste due righe vanno bene anche inserite tra quelle prima

    //colleghiamo il nostro oggetto VBO a un buffer di vertici
    glBindBuffer(GL_ARRAY_BUFFER, VBO);  

    //inserisco i miei vertici nel buffer. il quarto argomento è importante, vedo a https://learnopengl.com/Getting-started/Hello-Triangle
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    //devo dire a openGL come gli sto passando i dati, tramite tanti argomenti: vedi a https://learnopengl.com/Getting-started/Hello-Triangle
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);  

    // note that this is allowed, the call to glVertexAttribPointer registered VBO as the vertex attribute's bound vertex buffer object so afterwards we can safely unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0); 


    // You can unbind the VAO afterwards so other VAO calls won't accidentally modify this VAO, but this rarely happens. Modifying other
    // VAOs requires a call to glBindVertexArray anyways so we generally don't unbind VAOs (nor VBOs) when it's not directly necessary.
    glBindVertexArray(0);


    // ciclo principale di rendering
    while(!glfwWindowShouldClose(window)) //check se la finestra è chiusa
    {
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f); // imposta il colore di sfondo
        glClear(GL_COLOR_BUFFER_BIT); // cancella il buffer di colore

        processInput(window); //check se è premuto esc a ogni frame


        // draw our first triangle
        glUseProgram(shaderProgram);
        glBindVertexArray(VAO); // seeing as we only have a single VAO there's no need to bind it every time, but we'll do so to keep things a bit more organized
        glDrawArrays(GL_TRIANGLES, 0, 3);
        // glBindVertexArray(0); // no need to unbind it every time 


        // Scambia i buffer (mostra l'immagine che hai disegnato) ((ci son due buffer. disegni su quello dietro e poi lo scambi con quello davanti per evitare flickering)) 
        glfwSwapBuffers(window);
        glfwPollEvents();  //controlla se sono avvenuti eventi che hanno cambiato la window state
    }

    // optional: de-allocate all resources once they've outlived their purpose:
    // ------------------------------------------------------------------------
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    // Rilascia le risorse e termina
    glfwTerminate();
    return 0;
}
#include <glad/glad.h> // sempre includere glad prima delle altre librerie openGL
#include <GLFW/glfw3.h>
#include <iostream>
#include <ostream>


// g++ finestra.cpp glad.c -o finestra -I./include -lglfw -lGL -ldl -lpthread


// funzione che chiude la finestra se è stato premuto esc
void processInput(GLFWwindow *window){
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}




int main(){

    glfwInit(); //inizializza GLFW
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4); //configura GLFW per usare OpenGL 4.6
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // imposta il profilo OpenGL con il core profile

    GLFWwindow* window = glfwCreateWindow(800, 600, "Prima finestra", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    } //check se la finestra è stata creata con successo
    glfwMakeContextCurrent(window); // rende il contesto della finestra la finestra corrente per il thread principale
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    } // inizializza GLAD

    glViewport(0, 0, 800, 600); //imposta su che parte della finestra mostrare le cose (per ora tutta) se c'è bisogno di ridimensionare guardo un prototipo di funzione a https://learnopengl.com/Getting-started/Hello-Window


    //ciclo principale di rendering
    while(!glfwWindowShouldClose(window)) //check se la finestra è chiusa
    {
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f); // imposta il colore di sfondo
        glClear(GL_COLOR_BUFFER_BIT); // cancella il buffer di colore

        processInput(window); //check se è premuto esc a ogni frame

        // Scambia i buffer (mostra l'immagine che hai disegnato) ((ci son due buffer. disegni su quello dietro e poi lo scambi con quello davanti per evitare flickering)) 
        glfwSwapBuffers(window);
        glfwPollEvents();  //controlla se sono avvenuti eventi che hanno cambiato la window state
    }

    // 11. Rilascia le risorse e termina
    glfwTerminate();
    return 0;
}
#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h> // include glad to get all the required OpenGL headers
#include <GLFW/glfw3.h>
#include <string>
#include <fstream>
#include <sstream>
#include <ostream>
#include <iostream>
#include <vector>


// per tutti i riferimenti a main e cose manuali, vedere programmi tipo triangle.cpp

class Shader
{
public:
    // the program ID
    unsigned int ID;

// constructor generates the shader on the fly
    // ------------------------------------------------------------------------
    Shader(const char* vertexPath, const char* fragmentPath)
    {
        // 1. retrieve the vertex/fragment source code from filePath
        std::string vertexCode;
        std::string fragmentCode;
        std::ifstream vShaderFile; //oggetto ifstream = input (from) file stream
        std::ifstream fShaderFile;

        // ensure ifstream objects can throw exceptions: (in pratica predispone i due oggetti alla gestione di questi due tipi di eccezioni, che poi sono spesso gli unici due che serve gestire perchè potrebbero interrompere)
        vShaderFile.exceptions (std::ifstream::failbit | std::ifstream::badbit);
        fShaderFile.exceptions (std::ifstream::failbit | std::ifstream::badbit);
        try 
        {
            // open files
            vShaderFile.open(vertexPath);
            fShaderFile.open(fragmentPath);
            std::stringstream vShaderStream, fShaderStream; //rappresenta uno stream in/outbasato sule stringhe. il contenuto viene memorizzato in una stringa in memoria, ma è tipo simile a leggere un file su disco (credo)
            // read file's buffer contents into streams
            vShaderStream << vShaderFile.rdbuf(); //trasferisce tutto il contenuto del file nello stream in blocco, senza dover leggere riga per riga, carattere per carattere
            fShaderStream << fShaderFile.rdbuf(); // usare stringstream permette di fare questa operazione senza leggere il file "manualmente" per poi concatenare ogni parte alla stringa 
            // close file handlers
            vShaderFile.close();
            fShaderFile.close();
            // convert stream into string
            vertexCode   = vShaderStream.str();
            fragmentCode = fShaderStream.str();
        }
        catch (std::ifstream::failure& e) // se accadono degli errori predisposti, come failbit o badbit, il sistema crea automaticamente un oggetto di tipo failure "e", che viene passato per reference (&) a catch che lo usa per eseguire il suo blocco di codice
        {
            std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << e.what() << std::endl; // e.what() restituisce una descrizione dell'errore
        }
        const char* vShaderCode = vertexCode.c_str(); // le funzioni di openGL si aspettano di ricevere il codice sorgente degli shader come puntatore a carattere (const char*). 
        const char * fShaderCode = fragmentCode.c_str(); // il metodo Il metodo .c_str() di std::string restituisce un puntatore al buffer interno della stringa, compatibile con le API C/C++ che richiedono una stringa in stile C
        // 2. compile shaders 
        unsigned int vertex, fragment;
        // vertex shader --> faccio qua tutte le operazioni di creazione e compilazione del vertex shader che fino a prima facevo nel main, compreso il check degli errori
        vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vShaderCode, NULL);
        glCompileShader(vertex);
        checkCompileErrors(vertex, "VERTEX");
        // fragment Shader --> faccio qua tutte le operazioni di creazione e compilazione del fragment shader che fino a prima facevo nel main, compreso il check degli errori
        fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fShaderCode, NULL);
        glCompileShader(fragment);
        checkCompileErrors(fragment, "FRAGMENT");
        // shader Program --> faccio tutte le operazioni del program
        ID = glCreateProgram();
        glAttachShader(ID, vertex);
        glAttachShader(ID, fragment);
        glLinkProgram(ID);
        checkCompileErrors(ID, "PROGRAM");
        // delete the shaders as they're linked into our program now and no longer necessary
        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }
    // use/activate the shader
    void use()
    {
        glUseProgram(ID); 
    }
    // utility uniform functions ---> se il program shader ha delle variabili uniform 
    // ------------------------------------------------------------------------

    //WARNING, DEVO EVENTUALMENTE AGGIUNGERE FUNZIONI SE VOGLIO UNIFORM VETTORI
    void setBool(const std::string& name, bool value) const
    {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value); 
    }

    void setInt(const std::string& name, int value) const
    {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), value); 
    }

    void setFloat(const std::string& name, float value) const // i parametri sono il nome della variabile uniform come stringa e il valore da assegnare
    {
        glUniform1f(glGetUniformLocation(ID, name.c_str()), value); 
    }

    void setVec2(const std::string& name, const glm::vec2& value) const //cambio bene per vec2 glm
    {
        glUniform2f(glGetUniformLocation(ID, name.c_str()), value.x, value.y);
    }

private:
    // utility function for checking shader compilation/linking errors. --> le stesse che mettevo ogni volta manualmente
    // ------------------------------------------------------------------------
    void checkCompileErrors(unsigned int shader, const std::string& type)
    {
        int success;
        char infoLog[1024];
        if (type != "PROGRAM")
        {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success)
            {
                glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
            }
        }
        else
        {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success)
            {
                glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
            }
        }
    }
};

#endif // SHADER_H
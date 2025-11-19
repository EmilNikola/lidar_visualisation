#include "Shader.h"

#include <fstream>
#include <sstream>
#include <iostream>

// Konstruktor tøídy Shader, který pøijímá cesty k vertex a fragment shaderu
Shader::Shader(const char* vertexPath, const char* fragmentPath)
{
    // 1. Naètení zdrojového kódu vertex/fragment shaderu ze souboru
    std::string vertexCode;
    std::string fragmentCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;

    // Zajištìní, aby ifstream objekty mohly vyvolávat výjimky:
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);

    try
    {
        // Otevøení souborù
        vShaderFile.open(vertexPath);
        fShaderFile.open(fragmentPath);
        std::stringstream vShaderStream, fShaderStream;

        // Naètení obsahu souborù do proudù
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();

        // Uzavøení souborù
        vShaderFile.close();
        fShaderFile.close();

        // Konverze obsahu proudù do øetìzcù
        vertexCode = vShaderStream.str();
        fragmentCode = fShaderStream.str();
    }
    // Výpis chybové zprávy v pøípadì problémù
    catch (std::ifstream::failure& e)
    {
        std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << e.what() << std::endl;
    }

    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();

    // 2. Kompilace shaderù
    unsigned int vertex, fragment;

    // Vertex shader
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");

    // Fragment shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");

    // Shader program
    ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");

    // Smazání shaderù, protože jsou nyní propojeny v programu a již nejsou potøeba
    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

// Aktivace nebo použití shader programu spojeného s tímto objektem Shader
void Shader::use()
{
    glUseProgram(ID);  // Nastaví OpenGL, aby používal shader program identifikovaný 'ID'
}

// Nastavení uniformní promìnné typu 'boolean' v shaderu
void Shader::setBool(const std::string& name, bool value) const
{
    // Získání umístìní uniformní promìnné v shader programu
    // a nastavení na danou hodnotu 'boolean'
    glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
}

// Nastavení uniformní promìnné typu 'int'
void Shader::setInt(const std::string& name, int value) const
{
    glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
}

// Nastavení uniformní promìnné typu 'float'
void Shader::setFloat(const std::string& name, float value) const
{
    glUniform1f(glGetUniformLocation(ID, name.c_str()), value);
}

// Nastavení uniformní promìnné typu vektor se dvìma složkami (vec2) v shaderu
void Shader::setVec2(const std::string& name, const glm::vec2& value) const
{
    glUniform2fv(glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
}

// Funkce pro nastavení uniformní promìnné vec2 pomocí dvou hodnot typu float místo vektoru
void Shader::setVec2(const std::string& name, float x, float y) const
{
    glUniform2f(glGetUniformLocation(ID, name.c_str()), x, y);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const
{
    glUniform3fv(glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
}

void Shader::setVec3(const std::string& name, float x, float y, float z) const
{
    glUniform3f(glGetUniformLocation(ID, name.c_str()), x, y, z);
}

void Shader::setVec4(const std::string& name, const glm::vec4& value) const
{
    glUniform4fv(glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
}

void Shader::setVec4(const std::string& name, float x, float y, float z, float w) const
{
    glUniform4f(glGetUniformLocation(ID, name.c_str()), x, y, z, w);
}

// Nastavení uniformní promìnné typu matice 2x2 (mat2) v shaderu
void Shader::setMat2(const std::string& name, const glm::mat2& mat) const
{
    // GL_FALSE znamená, že matice by nemìla být transponována pøed nastavením
    glUniformMatrix2fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}

// Nastavení uniformní promìnné typu matice 3x3 (mat3) v shaderu
void Shader::setMat3(const std::string& name, const glm::mat3& mat) const
{
    glUniformMatrix3fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}

// Nastavení uniformní promìnné typu matice 4x4 (mat4) v shaderu
void Shader::setMat4(const std::string& name, const glm::mat4& mat) const
{
    glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}

// Kontrola chyb bìhem kompilace shaderu nebo propojení programu
// Podobný kód se používá i pro kontrolu chyb pøi inicializaci GLFW, GLAD a dalších
void Shader::checkCompileErrors(unsigned int shader, const std::string type)
{
    int success;
    char infoLog[1024];
    if (type != "PROGRAM")
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER_COMPILATION_ERROR typu: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
    else
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "ERROR::PROGRAM_LINKING_ERROR typu: " << type << "\n" << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
}

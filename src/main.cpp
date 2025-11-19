#include <glad/glad.h> // loader generator pro OpenGl
#include <GLFW/glfw3.h> // knihovna pro OpenGL, ma API na vytvareni oken, kontextu, prijma input a eventy...

#include <stb_image.h> // knihovna na práci s obrázky (pro textury)

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp> // 3 knihovny, které umožòují snadnou práci s maticemi a vektory, specificky pøipravené pro OpenGL

#include "Shader.h" //vlastní class na práci se shadery
#include "Camera.h" //vlastní class na volný pohyb v 3D prostoru
#include "data_processing.h" //zpracování dat z lidaru do podoby která se mi zamlouvá

#include <iostream> // základní i/o pro C++

//----------------

#include <fstream> // na práci s textovým souborem
#include <cmath>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

//funkce na zmìnu viewportu, kterou koná OS nebo uživatel
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
//funkce starající se o input z myši
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
//funkce starající se o input z klávesnice
void processInput(GLFWwindow* window);

//default velikost okna - rozmìry mé obrazovky
const unsigned int SCR_WIDTH = 2880;
const unsigned int SCR_HEIGHT = 1800;

//kamera
Camera camera(glm::vec3(0.0f, 0.0f, -3.0f)); //výchozí pozice kamery s dalšími pomocnými vektory viz Camera class
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f; //pozice kurzoru, inicializovaná do støedu obrazovky
bool firstMouse = true;

//promìnné pro naèasování zpracování framù
float deltaTime = 0.0f; //èas mezi souèasným a posledním framem
float lastFrame = 0.0f;

int main() {

    //inicializace a konfigurace glfw
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3); //používám verzi 3.3 místo 3.4 protože ta mi dìlala problémy
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    //vytvoøení glfw okna, test selhání
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Lidar Data", NULL, NULL); //3. parametr název okna, 4. jestli chci full screen mode, 5. sdílení obrazu s další obrazovkou
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl; // test úspìšnìho vytvoøení, pøípadné ukonèení programu
        glfwTerminate();
        return -1;
    }

    //vytvoøení kontextu pro okno + registrace funkcí (øádek 26-31)
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    //zachycení myši na prostøedek obrazovky a skrytí myši
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    //inicializace GLAD knihovny, která naète pointery na funkce OpenGL, glfwGetProcAdress slouží k získání adres funkcí, GLADloadproc je typecast který odpovídá oèekávaným informacím, test selhání
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    //aktivace funkce OpenGL, která testuje vzdálenost bodù od uživatelova PoV a pøekrývá vzdálenìjší body bližšími
    glEnable(GL_DEPTH_TEST);

    //sestavení a kompilace shaderù (viz ShaderClass)
    Shader ourShader("C:/Users/emiln/source/repos/Lidar_graphics_final/shaders/vertex_shader.glsl", "C:/Users/emiln/source/repos/Lidar_graphics_final/shaders/fragment_shader.glsl");

    // zpracování dat z .txt souboru -------------------------------------------------------------------------------------------------------------------------------------------------

    int matrix[4][4];
    int matrix_extended[5][5];
    float matrix_final[5][5][3];

    //naètení dat z lidaru do 4x4 array
    if (!loadData("C:/Users/emiln/source/repos/Lidar_graphics_final/data/data.txt", matrix)) {
        return EXIT_FAILURE;
    }

    //pøetransformování 4x4 dat na 5x5 data (pøiblíženo v classe)
    extendMatrix(matrix, matrix_extended);
    //pøetransformování údajù o vzdálenosti do 3D x,y,z souøadnic
    transformData(matrix_extended, matrix_final);

    //------------------------------------------------------------------------------------------------------------------------------------------------------------------------------

    //vrchol outline tak, aby FoV který má symbolizovat byl 60°, všechny geometrické výpoèty v pøiloženém dokumentu
    float z = sqrt(2) / 2;

    //vertex data krychle
    float vertices[] = {
        //2D údaje pro správné usazení textury
//x     //y     //z     //(levému spodnímu okraji kostky pøipadá [0,0] textury, pravému hornímu [1,1] atd
-0.05f, -0.05f, -0.05f,  0.0f,  0.0f, //1. hrana
 0.05f, -0.05f, -0.05f,  1.0f,  0.0f,
 0.05f,  0.05f, -0.05f,  1.0f,  1.0f, //každé stranì krychle pøísluší 6 souøadnic
 0.05f,  0.05f, -0.05f,  1.0f,  1.0f, //které dohromady tvoøí 2 trojúhelníky
-0.05f,  0.05f, -0.05f,  0.0f,  1.0f, //takže 2 souøadnice jsou vždy duplikované
-0.05f, -0.05f, -0.05f,  0.0f,  0.0f, //sice by staèily 4 ale vzhledem ke zpùsobu jak se ty souøadnice 
//vytváøí mi tohle pøišlo nejjednodušší
-0.05f, -0.05f,  0.05f,  0.0f,  0.0f, //2. hrana
 0.05f, -0.05f,  0.05f,  1.0f,  0.0f,
 0.05f,  0.05f,  0.05f,  1.0f,  1.0f,
 0.05f,  0.05f,  0.05f,  1.0f,  1.0f,
-0.05f,  0.05f,  0.05f,  0.0f,  1.0f,
-0.05f, -0.05f,  0.05f,  0.0f,  0.0f,

-0.05f,  0.05f,  0.05f,  1.0f,  0.0f, //3.
-0.05f,  0.05f, -0.05f,  1.0f,  1.0f,
-0.05f, -0.05f, -0.05f,  0.0f,  1.0f,
-0.05f, -0.05f, -0.05f,  0.0f,  1.0f,
-0.05f, -0.05f,  0.05f,  0.0f,  0.0f,
-0.05f,  0.05f,  0.05f,  1.0f,  0.0f,

 0.05f,  0.05f,  0.05f,  1.0f,  0.0f, //4.
 0.05f,  0.05f, -0.05f,  1.0f,  1.0f,
 0.05f, -0.05f, -0.05f,  0.0f,  1.0f,
 0.05f, -0.05f, -0.05f,  0.0f,  1.0f,
 0.05f, -0.05f,  0.05f,  0.0f,  0.0f,
 0.05f,  0.05f,  0.05f,  1.0f,  0.0f,

-0.05f, -0.05f, -0.05f,  0.0f,  1.0f, //5.
 0.05f, -0.05f, -0.05f,  1.0f,  1.0f,
 0.05f, -0.05f,  0.05f,  1.0f,  0.0f,
 0.05f, -0.05f,  0.05f,  1.0f,  0.0f,
-0.05f, -0.05f,  0.05f,  0.0f,  0.0f,
-0.05f, -0.05f, -0.05f,  0.0f,  1.0f,

-0.05f,  0.05f, -0.05f,  0.0f,  1.0f, //6.
 0.05f,  0.05f, -0.05f,  1.0f,  1.0f,
 0.05f,  0.05f,  0.05f,  1.0f,  0.0f,
 0.05f,  0.05f,  0.05f,  1.0f,  0.0f,
-0.05f,  0.05f,  0.05f,  0.0f,  0.0f,
-0.05f,  0.05f, -0.05f,  0.0f,  1.0f
    };

    float outlineVertices[] = {
    -0.5f, -z, -0.5f, // Vertex 1 (levý spodní vrchol podstavy)
     0.5f, -z, -0.5f, // Vertex 2 (pravý spodní vrchol podstavy)
     0.5f, -z,  0.5f, // Vertex 3 (pravý vrchní vrchol podstavy)
    -0.5f, -z,  0.5f, // Vertex 4 (levý vrchní vrchol podstavy)

    // vrchol jehlanu (FoV lidaru je vlastnì jehlan s vrcholem v místì ze kterého se dívá)
    0.0f,  0.0f,  0.0f  // Vertex 5 (vrchol)
    };

    unsigned int indices[] = { //tyto hodnoty mi udávají jakým zpùsobem se mají spojovat vrcholy  jehlanu
        0, 1, 4,               //takže nemusím duplikovat hodnoty
        1, 2, 4,
        2, 3, 4,
        3, 0, 4
    };

    //pozice objektù ve worldspace, vec3 je 3x1 vektor, z 5x5x3 array dìlám 25x(3x1 vektor)
    glm::vec3 cubePositions[25];

    int index = 0;
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            for (int k = 0; k < 3; k++) {
                matrix_final[i][j][k] /= 10; //velikost (délku) svìta jsem nastavil na 100(1m) jednotek, jednotky z lidaru pøichází
            }                                //v milimetrech, tak je dìlím 10 aby to nìjak sedìlo, jsou to jen provizorní hodnoty, podle toho jak to bude fungovat pak v praxi to upravím
            cubePositions[index] = glm::vec3(matrix_final[i][j][0], matrix_final[i][j][1], matrix_final[i][j][2]);
            index++;
        }
    }

    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            std::cout << matrix_extended[i][j] << ", ";
        }
        std::cout << "\n" << std::endl;
    }

    for (int i = 0; i < 25; ++i) {
        std::cout << "glm::vec3("
            << cubePositions[i].x << ", "
            << cubePositions[i].y << ", "
            << cubePositions[i].z << "),"
            << std::endl; //tisk dat v terminálu pro kontrolu
    }

    float f = (atan(1 / 2.0) * 180) / 3.14;
    std::cout << f << std::endl;

    float axisVertices[] = {
        // X axis
       -0.5f, 0.0f, 0.0f, //jen prosté èáry pro osy, pøímky tvoøím ze 2 bodù
        0.5f, 0.0f, 0.0f,

        // Y axis
        0.0f, -0.5f, 0.0f,
        0.0f,  0.5f, 0.0f,

        // Z axis
        0.0f, 0.0f, -0.5f,
        0.0f, 0.0f,  0.5f
    };

    //generace buffer a array objektu pro krychli

    //VBO - vertex buffer array, skladuje vertices(vrcholy v GPU), VAO - vertex array object, skladuje stav vertices, jak ty data správnì volat
    // co chápu tak slouží k urychlení procesu, s vìtším poètem objektù to i urychluje práci

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO); //prvnì je vygeneruji
    glGenBuffers(1, &VBO);

    //navážu na array buffer(VAO) (v angliètinì je to "bind the VAO" tak to volnì pøekládám),  
    glBindVertexArray(VAO);

    //poté navážu na korespondující VBO a konfiguruji jej
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW); // 2. parametr jaký je objem dat, 3. jaká to jsou data, 4. zpùsob jakým se s daty pracuje

    //pøesná specifikace rozložení dat vertices
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); // index dat (koresponduje  k lokaci atributu v shaderu), 2. poèet elementù (x, y a z), 3. typ dat , 4. normalizace dat (nevyužiju),
    //aktivace/povolení VAO                                                       //5. velikost jednoho celkového údaje (xyz = 3, textura = 2, dohromady 5x float), offset
    glEnableVertexAttribArray(0);

    //to samé ale pro texturu
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); // zde je offset 3xfloat protože data o textuøe jsou až po xyz floatech
    glEnableVertexAttribArray(1);

    //kompilace shaderu a shader programu, viz Shader class, shadery pro krychli jsem kompiloval už na øádku 85
    Shader outlineShader("C:/Users/emiln/source/repos/Lidar_graphics_final/shaders/outline_vertex.glsl", "C:/Users/emiln/source/repos/Lidar_graphics_final/shaders/outline_fragment.glsl");

    // Generace buffers a vertex array pro outline, stejný postup jako v pøípadì krychle, jen je tu navíc EBO
    // EBO - element buffer object, skladuje ty indices data, která urèují jaké vrcholy chci spojovat

    unsigned int outlineVAO, outlineVBO, EBO;
    glGenVertexArrays(1, &outlineVAO);
    glGenBuffers(1, &outlineVBO);
    glGenBuffers(1, &EBO); // øídí se podobným principem jako VBO

    glBindVertexArray(outlineVAO); // tím že navážu na tento array se automaticky odpojím od toho na který jsem byl navázán pøedtím

    glBindBuffer(GL_ARRAY_BUFFER, outlineVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(outlineVertices), outlineVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    Shader axisShader("C:/Users/emiln/source/repos/Lidar_graphics_final/shaders/axis_vertex.glsl", "C:/Users/emiln/source/repos/Lidar_graphics_final/shaders/axis_fragment.glsl");

    //for axis, znova opakuji to samé
    unsigned int  VAOaxis, VBOaxis;
    glGenVertexArrays(1, &VAOaxis);
    glGenBuffers(1, &VBOaxis);

    glBindVertexArray(VAOaxis);

    glBindBuffer(GL_ARRAY_BUFFER, VBOaxis);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axisVertices), axisVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    //generace textury
    unsigned int texture;

    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    // parametry pro pokrývání texturou
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    // parametry pro filtrování textury - úpravu rozlišení podle toho kolik místa zabírá na obrazovce (mñì místa - menší rozložení pro co nejvìtší úsporu výpoèetní síly)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // naètení textury + generace mipmapy
    // mipmapa kdo by nevìdìl je, když vezmu pùvodní texturu a k ní pøidám ještì její kopie, ale každá následující je 2x menší oproti pøedchozí, program pak vybere jaká velikost
    // se nejvíc hodí pro každý daný objekt, podle toho kolik na obrazovce zabírá místa
    int width, height, nrChannels;

    // naètení obrázku; 1. path, 2. pointer na int který obdrží šíøku 3. výšku, 4. kolik color channels (RGB, RGBA), kolik chanellù má mít output (0 = originální poèet)
    unsigned char* data = stbi_load("C:/Users/emiln/source/repos/Lidar_graphics_final/textures/wp11435301.jpg", &width, &height, &nrChannels, 0);
    if (data)
    {
        // specifikace 2D, textury; 2. level mipmapy - 0 je originál, 3. - jak se textura skladuje, 6. - formát pixeldat
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture" << std::endl; //kontrola selhání
    }
    stbi_image_free(data); //uvolnìní dat

    //urèení správné lokace, OpenGL mùže skladovat více textur ale každá z nich musí mít svùj index
    //prvnì aktivuji shader
    ourShader.use();
    // pak to pošlu shaderu, funkce viz Shader Class
    ourShader.setInt("texture", 0);
    
    //použití textury
    glActiveTexture(GL_TEXTURE0); // prvnì ji musím aktivovat
    glBindTexture(GL_TEXTURE_2D, texture); // a pak navázat

    // render loop
    while (!glfwWindowShouldClose(window)) //probíhá dokud se nezmìní tento bool
    {
        // stanovení deltaTime
        float currentFrame = float(glfwGetTime()); // glfwGetTime vrací poèet sekund od inicializace GLFW
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame; // využití deltaTime zjevné na jiném místì v kódu

        // spracování inputu zpùsobem jakým jsem ho nastavil
        processInput(window);

        // nastavení barvy kterou bude resetován color buffer (zabarví celou obrazovku než se na ní renderuje zbytek objektù)
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // reset color bufferu a bufferu který skladuje hodnotu vzdálenosti každého pixelu pro správné vykreslování

        // render krychlí
        // aktivace shaderu, opìt
        ourShader.use();

        // projection matrix - udává perspektivu jakou se dívám
        // parametry: 1. FoV ve smìru Y (definován viz Camera class), 2. aspekt ratio, pro zachování FoV pøi zmìnì rozmìrù okna, 3. a 4. near a far plane,
        // omezení jak blízko a jak daleko se ještì renderují objekty (používám nìjaké nespecifikované jednotky, aby dávaly smysl musím je nìjak ponastavit s velikostmi objektù a tak
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        // pak to pošlu Shaderu, všechny set___ funkce fungují stejnì, odkazuji se na comment na øádku 308
        ourShader.setMat4("projection", projection);

        // view matrix, definice zase viz Camera class
        glm::mat4 view = camera.GetViewMatrix();
        // poslat shaderu
        ourShader.setMat4("view", view);

        // model matrix
        // pro kreslení/ vyobrazení objektu potøebuji navázat VAO
        glBindVertexArray(VAO);
        for (unsigned int i = 0; i < 25; i++)
        {
            // pro každou z 25 krychlí musím vypoèítat její pozici
            glm::mat4 model = glm::mat4(1.0f); // prvnì inicializuji matici a není prázdná (toto ji naplní jednièkami po hlavní diagonále, viz pøedmìt MA1 :))
            model = glm::translate(model, cubePositions[i]); //prvnì je umístím na správné místo pomocí 3x1 souøadnicového vektoru
            model = glm::rotate(model, (float)glfwGetTime(), glm::vec3(0.0f, 1.0f, 0.0f)); // tato funkce je pro efekt otáèí kolem osy Y, zde se dá dobøe využít konstantnì mìnící se getTime funkce
            ourShader.setMat4("model", model); // poslat shaderu

            glDrawArrays(GL_TRIANGLES, 0, 36); // kreslím krychle; 1. jakým zpùsobem, 2. z jakého místa zaèínám malovat, 3. poèet vrcholù (i tìch co se pøekrývají)
        }

        // render axis, opakuji stejný proces
        axisShader.use();

        // staèí jen poslat shaderu, jsou nastavené z pøedchozího renderu kostek
        axisShader.setMat4("projection", projection);
        axisShader.setMat4("view", view);

        // protože mohu objekty malovat jen v rozmezí -0.5f až 0.5f tak pokud chci aby byly velké, použiju scale funkci
        glm::mat4 modelAxis = glm::mat4(1.0f);
        modelAxis = glm::scale(modelAxis, glm::vec3(100.0f, 100.0f, 100.0f));
        axisShader.setMat4("model", modelAxis);

        glBindVertexArray(VAOaxis);
        glDrawArrays(GL_LINES, 0, 6); // nemaluju trojúhelníky ale jen linie, ostatní parametry stejné

        // Render outline
        outlineShader.use();

        outlineShader.setMat4("projection", projection);
        outlineShader.setMat4("view", view);

        glm::mat4 modelOutline = glm::mat4(1.0f);
        // aby míøil stejným smìrem jako krychle - body, musel jsem ho otoèit o 270° kolem x, nezjišoval jsem proè to tak vlastnì je
        modelOutline = glm::rotate(modelOutline, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        // opìt zvìtšuji
        modelOutline = glm::scale(modelOutline, glm::vec3(10.0f, 10.0f, 10.0f));
        outlineShader.setMat4("model", modelOutline);

        glBindVertexArray(outlineVAO);

        // outline má v shaderu u barvy kromì RGB jestì A(alpha) hodnotu, která udává její prùhlednost
        // aby se to správnì vyrenderovalo musím vypnout depth testing a povolit blending (míchání barev pixelu)
        // po dokonèení vyobrazování tyto 2 vìci opìt vrátím zpìt abych mohl správnì vyobrazovat neprùhledné vìci
        glDisable(GL_DEPTH_TEST);

        glEnable(GL_BLEND);
        // specifikace jak pøesnì probíhá blending
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glDrawElements(GL_TRIANGLES, 12, GL_UNSIGNED_INT, 0);

        glEnable(GL_DEPTH_TEST);

        glDisable(GL_BLEND);

        // výmìna všech bufferù + poll IO eventy (klávesnice a myš)
        // color buffer, depth buffer, ... mají 2 kopie, jednu která se používá pro aktuální frame a druhou která se plní daty na pøíští frame
        // a byla již plnì pøipravena v momentu kdy bude potøeba, proto je na konci vymìòuju
        glfwSwapBuffers(window);
        // funkce která kontroluje jestli došlo k nìjakému uživatelskému inputu, pokud ano, tak se odkáže na moji funkci
        // která specifikuje, jak pøesnì má být ten input vyhodnocen
        glfwPollEvents();
    }

    //dealokace nepotøebných objektù
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &outlineVBO);
    glDeleteVertexArrays(1, &outlineVAO);
    glDeleteBuffers(1, &EBO);
    glDeleteVertexArrays(1, &VAOaxis);
    glDeleteBuffers(1, &VBOaxis);

    //smazání všech doposud obsazených zdrojù od GLFW
    glfwTerminate();

    return 0;
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) // pokud je escape zmáèknutý, bool se nastaví na true
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) // pokud je __ zmáèklý, provede se funkce definovaná v Camera class
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // nastavení viewportu -- obdélník v rámci okna kde probíhá render; 1. a 2. specifikují x,z souøadnice levého spodního okraje viewprotu, 3. a 4. nastaví novou šíøku
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

// zbývá mi zacomentovat jen classy a mouse_callback funkci, pak pøipravit dokument s goniometrií

//DODÌLAT
//  popisky os
//  okraje outline-triangle, možná se jednotlivé strany mohou trochu lišit barvou/ vzorem
//  dojebany input data unfortunatelly
// lepši starting point
// scale pohybu aby vyhovoval potøebám
// výraznìjší osy
// lepší ikony bodù
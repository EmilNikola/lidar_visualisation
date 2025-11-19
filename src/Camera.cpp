#include "Camera.h"

// Tento konstruktor inicializuje kameru pomocí pozice, smìru nahoru, yaw (horizontální úhel) a pitch (vertikální úhel).
Camera::Camera(glm::vec3 position, glm::vec3 up, float yaw, float pitch)
    : Front(glm::vec3(0.0f, 0.0f, -1.0f)), // Výchozí smìr, kterým kamera smìøuje
    MovementSpeed(SPEED),                // Výchozí rychlost pohybu
    MouseSensitivity(SENSITIVITY),       // Výchozí citlivost myši
    Zoom(ZOOM)                           // Výchozí úroveò pøiblížení
{
    Position = position;  // Pozice kamery ve svìtì
    WorldUp = up;         // Smìr nahoru ve svìtì (kladná osa Y)
    Yaw = yaw;            // Horizontální orientace (vlevo/vpravo)
    Pitch = pitch;        // Vertikální orientace (nahoru/dolù)
    updateCameraVectors(); // Aktualizace smìrových vektorù kamery na základì výchozích hodnot
}

// Vrací view matici, která je používána grafickým pipeline k transformaci svìtových souøadnic na souøadnice kamery.
// View matice je vypoèítána pomocí aktuální pozice kamery, smìru, kterým je obrácená, a vektoru nahoru.
glm::mat4 Camera::GetViewMatrix()
{
    return glm::lookAt(Position, Position + Front, Up); // glm::lookAt vytváøí view matici
}

// Zpracovává vstup z klávesnice k pohybu kamery ve všech smìrech
// Množství pohybu je úmìrné rychlosti pohybu a uplynulému èasu (deltaTime).
void Camera::ProcessKeyboard(Camera_Movement direction, float deltaTime)
{
    float velocity = MovementSpeed * deltaTime; // Vypoèítá rychlost pohybu na základì rychlosti a uplynulého èasu
    if (direction == FORWARD)
        Position += Front * velocity; // Pohyb kamery dopøedu
    if (direction == BACKWARD)
        Position -= Front * velocity; // Pohyb kamery dozadu
    if (direction == LEFT)
        Position -= Right * velocity; // Pohyb kamery vlevo
    if (direction == RIGHT)
        Position += Right * velocity; // Pohyb kamery vpravo
}

// Zpracovává pohyb myši k rotaci kamery na základì pohybu myši ve smìru osy X a Y.
// Yaw (horizontální rotace) a Pitch (vertikální rotace) jsou odpovídajícím zpùsobem upraveny.
void Camera::ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch)
{
    xoffset *= MouseSensitivity; // Upravit X offset na základì citlivosti myši
    yoffset *= MouseSensitivity; // Upravit Y offset na základì citlivosti myši

    Yaw += xoffset; // Aktualizovat yaw na základì X offsetu (horizontální pohyb)
    Pitch += yoffset; // Aktualizovat pitch na základì Y offsetu (vertikální pohyb)

    // Omezit hodnotu pitch, aby se zabránilo pøevrácení kamery.
    if (constrainPitch)
    {
        if (Pitch > 89.0f)
            Pitch = 89.0f;
        if (Pitch < -89.0f)
            Pitch = -89.0f;
    }

    updateCameraVectors(); // Aktualizovat smìrové vektory kamery na základì nových hodnot yaw a pitch
}

// Zpracovává vstup z koleèka myši pro pøiblížení nebo oddálení kamery
// Omezuje úroveò pøiblížení na minimální a maximální hodnotu.
void Camera::ProcessMouseScroll(float yoffset)
{
    Zoom -= (float)yoffset; // Upravit úroveò zoomu na základì vstupu koleèka myši
    if (Zoom < 1.0f)
        Zoom = 1.0f; // Omezit zoom na minimální hodnotu
    if (Zoom > 60.0f)
        Zoom = 60.0f; // Omezit zoom na maximální hodnotu
}

// Aktualizuje smìrové vektory kamery (Front, Right, Up) na základì aktuálních hodnot yaw a pitch.
// Tyto vektory jsou používány k pohybu a orientaci kamery v 3D prostoru.
void Camera::updateCameraVectors()
{
    glm::vec3 front;
    front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch)); // Vypoèítá X složku front vektoru
    front.y = sin(glm::radians(Pitch));                          // Vypoèítá Y složku front vektoru
    front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch)); // Vypoèítá Z složku front vektoru
    Front = glm::normalize(front);                               // Normalizuje front vektor pro zajištìní konzistentní rychlosti pohybu, pardon že tu chybí znázornìní proè se to poèítá jak se to poèítá

    // Pøepoèítá Right a Up vektory pomocí vektorového, aby zùstaly kolmé k front vektoru.
    Right = glm::normalize(glm::cross(Front, WorldUp)); // Right vektor je kolmý na front a WorldUp
    Up = glm::normalize(glm::cross(Right, Front));   // Up vektor je kolmý na Right a Front
}

#include "data_processing.h"

// Funkce pro nacteni dat z textoveho souboru do 4x4 matice
bool loadData(const std::string& filePath, int matrix[4][4]) {
    std::ifstream file(filePath); // Otevreni souboru pro cteni
    if (!file) { // Kontrola, zda se soubor uspesne otevrel
        std::cerr << "Unable to open file" << std::endl;
        return false;
    }

    std::string buffer;
    int row = 0, col = 3; // Inicializace radku a sloupcu pro zapis do matice (cteni zprava doleva)

    // Preskoceni prvniho radku, ktery obsahuje pouze nadpisy
    std::getline(file, buffer);

    // Nacteni 16 hodnot do 4x4 matice
    for (int i = 0; i < 16; ++i) {
        if (std::getline(file, buffer)) { // Cteni radku ze souboru
            int distance;
            // Extrakce vzdalenosti z textoveho radku pomoci sscanf
            if (sscanf(buffer.c_str(), "Zone : %*d, Status : %*d, Distance : %d mm", &distance) == 1) {
                matrix[row][col] = distance; // Ulozeni vzdalenosti do prislusne pozice v matici
                col--; // Posun ve sloupci doleva
                if (col < 0) { // Pokud dosahneme konce radku
                    col = 3; // Reset sloupce na pravou stranu
                    row++;  // Posun na dalsi radek
                }
            }
        }
    }

    file.close(); // Zavreni souboru
    return true; // Uspesne nacteni dat
}

// Transformace dat z 4x4 matice na 5x5 matici vrcholu zon
void extendMatrix(const int matrix[4][4], int matrix_extended[5][5]) {
    for (int i = 0; i < 5; ++i) { // Prochazime radky 5x5 matice
        for (int j = 4; j >= 0; --j) { // Prochazime sloupce zprava doleva
            // Pokud je vrchol na okraji (rohy)
            if ((i == 4 || i == 0) && (j == 4 || j == 0)) {
                matrix_extended[i][j] = matrix[i - i / 4][j - j / 4]; // Kopirovani hodnoty prislusneho stredu
            }
            // Pokud je vrchol na horni nebo dolni hrane (bez rohu)
            else if (i == 4 || i == 0) {
                matrix_extended[i][j] = std::min(matrix[i - i / 4][j], matrix[i - i / 4][j - 1]); // Nejblizsi bod z horizontalni osy
            }
            // Pokud je vrchol na leve nebo prave hrane (bez rohu)
            else if (j == 4 || j == 0) {
                matrix_extended[i][j] = std::min(matrix[i][j - j / 4], matrix[i - 1][j - j / 4]); // Nejblizsi bod z vertikalni osy
            }
            // Ostatni body (uvnitr mrizky)
            else {
                int min = matrix[i][j]; // Inicializace s hodnotou aktualniho bodu
                if (matrix[i - 1][j] < min) min = matrix[i - 1][j]; // Srovnani s hornim bodem
                if (matrix[i][j - 1] < min) min = matrix[i][j - 1]; // Srovnani s levym bodem
                if (matrix[i - 1][j - 1] < min) min = matrix[i - 1][j - 1]; // Srovnani s diagonalnim bodem
                matrix_extended[i][j] = min; // Ulozeni nejblizsi hodnoty
            }
        }
    }
}

// Transformace dat z 5x5 matice na souradnice x, y, z
void transformData(const int matrix_extended[5][5], float matrix_final[5][5][3]) {
    for (int i = 0; i < 5; ++i) { // Prochazime radky matice
        for (int j = 0; j < 5; ++j) { // Prochazime sloupce matice
            // Pokud je bod na okraji (rohy)
            if ((i == 4 || i == 0) && (j == 4 || j == 0)) {
                matrix_final[i][j][0] = cos(zero) * matrix_extended[i][j] * cos(zero); // X souradnice
                if (j < 2) matrix_final[i][j][0] *= -1; // Negace X pro body vlevo
                matrix_final[i][j][1] = cos(zero) * matrix_extended[i][j] * cos(zero); // Y souradnice
                if (i > 2) matrix_final[i][j][1] *= -1; // Negace Y pro body dole
                matrix_final[i][j][2] = cos(zero) * matrix_extended[i][j]; // Z souradnice
            }
            // Pokud je bod blizko rohu (napr. stredni body kolem okraje)
            else if ((i == 3 || i == 1) && (j == 3 || j == 1)) {
                matrix_final[i][j][0] = cos(six) * matrix_extended[i][j] * cos(zero) / 2; // X souradnice
                if (j < 2) matrix_final[i][j][0] *= -1; // Negace X pro body vlevo
                matrix_final[i][j][1] = cos(six) * matrix_extended[i][j] * cos(zero) / 2; // Y souradnice
                if (i > 2) matrix_final[i][j][1] *= -1; // Negace Y pro body dole
                matrix_final[i][j][2] = cos(six) * matrix_extended[i][j]; // Z souradnice
            }
            // Stred matice (i=2, j=2)
            else if (i == 2 && j == 2) {
                matrix_final[i][j][0] = 0; // X souradnice
                matrix_final[i][j][1] = 0; // Y souradnice
                matrix_final[i][j][2] = matrix_extended[i][j]; // Z souradnice
            }
            // Body na ose x nebo y (suda i, j)
            else if (i % 2 == 0 && j % 2 == 0) {
                if (j != 2) {
                    matrix_final[i][j][0] = sin(two) * matrix_extended[i][j]; // X souradnice
                    matrix_final[i][j][1] = 0; // Y souradnice
                    if (j == 0) matrix_final[i][j][0] *= -1; // Negace X pro body vlevo
                }
                else {
                    matrix_final[i][j][0] = 0; // X souradnice
                    matrix_final[i][j][1] = sin(two) * matrix_extended[i][j]; // Y souradnice
                    if (i == 4) matrix_final[i][j][1] *= -1; // Negace Y pro body dole
                }
                matrix_final[i][j][2] = cos(two) * matrix_extended[i][j]; // Z souradnice
            }
            // Body blizko stredu na diagonale
            else if (i + j > 1 && i + j < 7 && abs(i - j) == 1) {
                if (j != 2) {
                    matrix_final[i][j][0] = sin(seven) * matrix_extended[i][j]; // X souradnice
                    matrix_final[i][j][1] = 0; // Y souradnice
                    if (j == 1) matrix_final[i][j][0] *= -1; // Negace X pro body vlevo
                }
                else {
                    matrix_final[i][j][0] = 0; // X souradnice
                    matrix_final[i][j][1] = sin(seven) * matrix_extended[i][j]; // Y souradnice
                    if (i == 3) matrix_final[i][j][1] *= -1; // Negace Y pro body dole
                }
                matrix_final[i][j][2] = cos(seven) * matrix_extended[i][j]; // Z souradnice
            }
            // Ostatni body v matice
            else {
                if (i == 0 || i == 4) {
                    matrix_final[i][j][0] = sin(one) * matrix_extended[i][j] * cos(atan(2)); // X souradnice
                    matrix_final[i][j][1] = sin(one) * matrix_extended[i][j] * sin(atan(2)); // Y souradnice
                }
                else {
                    matrix_final[i][j][0] = sin(one) * matrix_extended[i][j] * sin(atan(2)); // X souradnice
                    matrix_final[i][j][1] = sin(one) * matrix_extended[i][j] * cos(atan(2)); // Y souradnice
                }
                if (i > 2) matrix_final[i][j][1] *= -1; // Negace Y pro body dole
                if (j < 2) matrix_final[i][j][0] *= -1; // Negace X pro body vlevo
                matrix_final[i][j][2] = cos(one) * matrix_extended[i][j]; // Z souradnice
            }
        }
    }
}

#version 330 core
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0, 1.0, 1.0, 0.2); // nastavuji barvu na bílou ale má alpha value 0.2 taže výsledný pixel bude mít jen 20% barvy z tohoto objektu
}
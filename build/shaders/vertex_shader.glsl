#version 330 core
layout (location = 0) in vec3 aPos;  # index pro x,y,z souřadnice, vektor 3x1
layout (location = 1) in vec2 aTexCoord; # index pro x,y umístění 2D textury, vektor 2x1

out vec2 TexCoord; # v main() jen do této proměnné nahraju informace získané inputem a dám je na output

uniform mat4 model; # definice 4x4 matic které pak v main.cpp používám dle potřeb
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0); # vektor rozšířím na 4x1 aby byl kompatibilní pro násobení s 4x4 maticemi (x,y,z,1) a pak jej vynásobím danými maticemi specificky v tomto pořadí
    TexCoord = aTexCoord;
}

# u všech ostatních vertex shaderů funguje úplně stejný princip, jen třeba místo dat o textuře mám data o barvě
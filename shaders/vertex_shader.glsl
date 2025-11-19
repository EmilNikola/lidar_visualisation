#version 330 core

layout (location = 0) in vec3 aPos; // Vertex position
layout (location = 1) in vec2 aTexCoord; // Texture coordinates

out vec2 TexCoord; // Output texture coordinates to fragment shader

uniform mat4 model; // Model transformation matrix
uniform mat4 view; // View transformation matrix
uniform mat4 projection; // Projection transformation matrix

void main()
{
    // Calculate the final position of the vertex
    gl_Position = projection * view * model * vec4(aPos, 1.0); 
    TexCoord = aTexCoord; // Pass texture coordinates to fragment shader
}

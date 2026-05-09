#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;
layout (location = 2) in vec2 aTexCoords;

out vec2 TexCoords;
out vec3 Normal;
out vec3 FragPos;

uniform mat4 projection;
uniform mat4 model;
uniform mat4 view;

void main()
{	
	TexCoords = aTexCoords;
	FragPos = vec3(model * vec4(aPos, 1.0));
	// Calculamos la normal matemática de la esfera
	Normal = mat3(transpose(inverse(model))) * aPos;
	
	gl_Position = projection * view * vec4(FragPos, 1.0);
}
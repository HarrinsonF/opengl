#version 330 core

out vec4 FragColor;

in vec2 TexCoords;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D currentTexture;
uniform int isLightSource; // Variable para saber si el objeto brilla por sí solo

void main()
{
	vec4 texColor = texture(currentTexture, TexCoords);
	
	// Si es el núcleo (protones/neutrones) o el fondo, solo mostramos su textura (brillan)
	if(isLightSource == 1) {
		FragColor = texColor;
	} else {
		// Si es un electrón, calculamos luz (Modelo Lambertiano/Phong)
		vec3 norm = normalize(Normal);
		vec3 lightPos = vec3(0.0, 0.0, 0.0); // La luz sale del centro del átomo
		vec3 lightDir = normalize(lightPos - FragPos); 
		
		// Luz difusa (la parte que le pega la luz)
		float diff = max(dot(norm, lightDir), 0.0);
		vec3 diffuse = diff * vec3(1.0) * texColor.rgb;
		
		// Luz ambiental (para que la parte oscura no sea totalmente negra)
		vec3 ambient = 0.2 * texColor.rgb; 
		
		FragColor = vec4(ambient + diffuse, texColor.a);
	}
}
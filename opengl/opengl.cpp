#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>

#include "src/Shader.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "stb_image/stb_image.h"

#define SCR_WIDTH 1000
#define SCR_HEIGHT 800

const float PI = 3.14159265359f;

// Vectores globales para almacenar la geometría de la esfera
std::vector<float> sphereVertices;
std::vector<unsigned int> sphereIndices;

// Función para generar la esfera
void buildSphere(float radius, int sectorCount, int stackCount) {
	sphereVertices.clear();
	sphereIndices.clear();

	float x, y, z, xy;                              // Posición del vértice
	float s, t;                                     // Coordenadas de textura
	float sectorStep = 2 * PI / sectorCount;
	float stackStep = PI / stackCount;
	float sectorAngle, stackAngle;

	for (int i = 0; i <= stackCount; ++i) {
		stackAngle = PI / 2 - i * stackStep;        // De pi/2 a -pi/2
		xy = radius * cosf(stackAngle);
		z = radius * sinf(stackAngle);

		for (int j = 0; j <= sectorCount; ++j) {
			sectorAngle = j * sectorStep;           // De 0 a 2pi

			// Posición (x, y, z)
			x = xy * cosf(sectorAngle);
			y = xy * sinf(sectorAngle);
			sphereVertices.push_back(x);
			sphereVertices.push_back(y);
			sphereVertices.push_back(z);

			// Color (RGB) - Usamos la posición normalizada para dar un efecto colorido
			sphereVertices.push_back(x / radius + 0.5f);
			sphereVertices.push_back(y / radius + 0.5f);
			sphereVertices.push_back(z / radius + 0.5f);

			// Coordenadas de textura (s, t)
			s = (float)j / sectorCount;
			t = (float)i / stackCount;
			sphereVertices.push_back(s);
			sphereVertices.push_back(t);
		}
	}

	// Generar índices para dibujar mediante GL_TRIANGLES
	int k1, k2;
	for (int i = 0; i < stackCount; ++i) {
		k1 = i * (sectorCount + 1);     // Inicio del "stack" actual
		k2 = k1 + sectorCount + 1;      // Inicio del siguiente "stack"

		for (int j = 0; j < sectorCount; ++j, ++k1, ++k2) {
			if (i != 0) {
				sphereIndices.push_back(k1);
				sphereIndices.push_back(k2);
				sphereIndices.push_back(k1 + 1);
			}
			if (i != (stackCount - 1)) {
				sphereIndices.push_back(k1 + 1);
				sphereIndices.push_back(k2);
				sphereIndices.push_back(k2 + 1);
			}
		}
	}
}

// Variables para el anillo
std::vector<float> ringVertices;
unsigned int ringVAO, ringVBO;

void buildRing(int segments) {
	ringVertices.clear();
	for (int i = 0; i < segments; i++) {
		float theta = 2.0f * PI * float(i) / float(segments);
		float x = cosf(theta);
		float z = sinf(theta);

		// Posición (X, Y=0, Z)
		ringVertices.push_back(x); ringVertices.push_back(0.0f); ringVertices.push_back(z);
		// Color falso (Blanco)
		ringVertices.push_back(1.0f); ringVertices.push_back(1.0f); ringVertices.push_back(1.0f);
		// Textura Coordenadas falsas
		ringVertices.push_back(0.0f); ringVertices.push_back(0.0f);
	}
}

void responsive(GLFWwindow* window, int width, int height);
void userInput(GLFWwindow* window);
void mouse_cursor_position(GLFWwindow* window, double xpos, double ypos);
void mouse_scroll_position(GLFWwindow* window, double xoffset, double yoffset);

unsigned int load_texture(const char* texture_path);

glm::mat4 projection;
glm::mat4 model;
glm::mat4 view;

glm::vec3 myPos = glm::vec3(0.0f);

// Variables de Cámara
float cameraRadius = 20.0f; // Distancia inicial al núcleo
float camYaw = -90.0f;      // Rotación horizontal
float camPitch = 0.0f;      // Rotación vertical
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

struct Electron {
	float distance;
	float orbitSpeed;
	float inclinationX;
	float inclinationZ;
	GLuint texture;
};

struct Nucleon {
	glm::vec3 pos;
	GLuint tex;
};

// Vectores que dibujará el while
std::vector<Electron> currentAtomElectrons;
std::vector<Nucleon> nucleusParticles;

// Variables para las texturas
GLuint texProton, texNeutron, texElectron;

// Control para no recargar el mismo átomo 60 veces por segundo
int currentAtomState = 0;

void cargarHidrogeno() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 1 Protón en el centro
	nucleusParticles.push_back({ glm::vec3(0.0f, 0.0f, 0.0f), texProton });

	// Electrones: 1 en la primera capa
	currentAtomElectrons.push_back({ 3.0f, 2.5f, 45.0f, 45.0f, texElectron });
}

void cargarCarbono() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 6 Protones, 6 Neutrones
	nucleusParticles = {
		{ glm::vec3(0.2f,  0.2f,  0.2f), texProton }, { glm::vec3(-0.2f, -0.2f, -0.2f), texProton },
		{ glm::vec3(0.2f, -0.2f, -0.2f), texProton }, { glm::vec3(-0.2f,  0.2f,  0.2f), texProton },
		{ glm::vec3(0.3f,  0.0f,  0.0f), texProton }, { glm::vec3(-0.3f,  0.0f,  0.0f), texProton },
		{ glm::vec3(0.0f,  0.3f,  0.0f), texNeutron }, { glm::vec3(0.0f, -0.3f,  0.0f), texNeutron },
		{ glm::vec3(0.0f,  0.0f,  0.3f), texNeutron }, { glm::vec3(0.0f,  0.0f, -0.3f), texNeutron },
		{ glm::vec3(0.2f,  0.0f,  0.2f), texNeutron }, { glm::vec3(-0.2f,  0.0f, -0.2f), texNeutron }
	};

	// Electrones: 6 (2 internos, 4 externos)
	currentAtomElectrons = {
		{ 3.0f,  2.0f,   0.0f,   0.0f, texElectron }, { 3.0f,  2.0f,  90.0f,   0.0f, texElectron },
		{ 6.0f,  1.2f,  45.0f,  45.0f, texElectron }, { 6.0f,  1.2f, -45.0f, -45.0f, texElectron },
		{ 6.0f,  1.2f,  45.0f, -45.0f, texElectron }, { 6.0f,  1.2f, -45.0f,  45.0f, texElectron }
	};
}

void cargarOxigeno() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 8 Protones, 8 Neutrones (Un racimo un poco más grande)
	nucleusParticles = {
		{ glm::vec3(0.2f,  0.2f,  0.2f), texProton }, { glm::vec3(-0.2f, -0.2f, -0.2f), texProton },
		{ glm::vec3(0.2f, -0.2f, -0.2f), texProton }, { glm::vec3(-0.2f,  0.2f,  0.2f), texProton },
		{ glm::vec3(0.3f,  0.0f,  0.0f), texProton }, { glm::vec3(-0.3f,  0.0f,  0.0f), texProton },
		{ glm::vec3(0.0f,  0.3f,  0.3f), texProton }, { glm::vec3(0.0f, -0.3f, -0.3f), texProton },
		{ glm::vec3(0.0f,  0.3f,  0.0f), texNeutron }, { glm::vec3(0.0f, -0.3f,  0.0f), texNeutron },
		{ glm::vec3(0.0f,  0.0f,  0.3f), texNeutron }, { glm::vec3(0.0f,  0.0f, -0.3f), texNeutron },
		{ glm::vec3(0.2f,  0.0f,  0.2f), texNeutron }, { glm::vec3(-0.2f,  0.0f, -0.2f), texNeutron },
		{ glm::vec3(0.3f,  0.3f,  0.0f), texNeutron }, { glm::vec3(-0.3f, -0.3f,  0.0f), texNeutron }
	};

	// Electrones: 8 (2 internos, 6 externos)
	currentAtomElectrons = {
		{ 3.0f,  2.2f,   0.0f,   0.0f, texElectron }, { 3.0f,  2.2f,  90.0f,   0.0f, texElectron },
		{ 6.5f,  1.0f,  45.0f,  45.0f, texElectron }, { 6.5f,  1.0f, -45.0f, -45.0f, texElectron },
		{ 6.5f,  1.0f,  45.0f, -45.0f, texElectron }, { 6.5f,  1.0f, -45.0f,  45.0f, texElectron },
		{ 6.5f,  1.0f,  75.0f,  15.0f, texElectron }, { 6.5f,  1.0f, -75.0f, -15.0f, texElectron }
	};
}

void cargarHelio() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 2 Protones, 2 Neutrones
	nucleusParticles = {
		{ glm::vec3(0.1f,  0.1f,  0.1f), texProton },  { glm::vec3(-0.1f, -0.1f, -0.1f), texProton },
		{ glm::vec3(0.1f, -0.1f, -0.1f), texNeutron }, { glm::vec3(-0.1f,  0.1f,  0.1f), texNeutron }
	};

	// Electrones: 2 en la capa interna
	currentAtomElectrons = {
		{ 3.0f,  2.5f,   0.0f,   0.0f, texElectron },
		{ 3.0f,  2.5f,  90.0f,  90.0f, texElectron }
	};
}

void cargarNitrogeno() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 7 Protones, 7 Neutrones
	nucleusParticles = {
		// Protones (7)
		{ glm::vec3(0.2f,  0.2f,  0.2f), texProton }, { glm::vec3(-0.2f, -0.2f, -0.2f), texProton },
		{ glm::vec3(0.2f, -0.2f, -0.2f), texProton }, { glm::vec3(-0.2f,  0.2f,  0.2f), texProton },
		{ glm::vec3(0.3f,  0.0f,  0.0f), texProton }, { glm::vec3(-0.3f,  0.0f,  0.0f), texProton },
		{ glm::vec3(0.0f,  0.3f,  0.3f), texProton },
		// Neutrones (7)
		{ glm::vec3(0.0f,  0.3f,  0.0f), texNeutron }, { glm::vec3(0.0f, -0.3f,  0.0f), texNeutron },
		{ glm::vec3(0.0f,  0.0f,  0.3f), texNeutron }, { glm::vec3(0.0f,  0.0f, -0.3f), texNeutron },
		{ glm::vec3(0.2f,  0.0f,  0.2f), texNeutron }, { glm::vec3(-0.2f,  0.0f, -0.2f), texNeutron },
		{ glm::vec3(0.3f,  0.3f,  0.0f), texNeutron }
	};

	// Electrones: 7 (2 internos, 5 externos)
	currentAtomElectrons = {
		// Capa 1 (Orbital s) - Más cerca, más rápido
		{ 3.0f,  2.0f,   0.0f,   0.0f, texElectron }, { 3.0f,  2.0f,  90.0f,   0.0f, texElectron },
		// Capa 2 (Orbital p) - Más lejos, un poco más lento, diferentes ángulos 3D
		{ 6.0f,  1.1f,  45.0f,  45.0f, texElectron }, { 6.0f,  1.1f, -45.0f, -45.0f, texElectron },
		{ 6.0f,  1.1f,  45.0f, -45.0f, texElectron }, { 6.0f,  1.1f, -45.0f,  45.0f, texElectron },
		{ 6.0f,  1.1f,   0.0f,  90.0f, texElectron }
	};
}

int main()
{
	//Inicializar GLFW
	glfwInit();

	//Inicializar la version
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

	//Crear ventana
	GLFWwindow* window = glfwCreateWindow(1200, 800, "Mi primera ventana", NULL, NULL);

	//Validar la ventana
	if (!window)
	{
		std::cout << "Error en la inicialización de la ventana\n";
		glfwTerminate();
	}

	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, responsive);
	glfwSetCursorPosCallback(window, mouse_cursor_position);
	glfwSetScrollCallback(window, mouse_scroll_position);

	//Validar GLEW
	if (glewInit() != GLEW_OK)
	{
		std::cout << "Error al cargar GLEW\n";
		glfwTerminate();
	}

	glEnable(GL_DEPTH_TEST);

	// Generar la esfera antes de configurar los buffers (radio: 0.5, sectores: 36, stacks: 18)
	buildSphere(0.5f, 36, 18);

	// Buffers:
	unsigned int VBO, VAO, EBO;
	glGenVertexArrays(1, &VAO);
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	glBindVertexArray(VAO);

	// Configurar VBO (Vértices)
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sphereVertices.size() * sizeof(float), sphereVertices.data(), GL_STATIC_DRAW);

	// Configurar EBO (Índices)
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphereIndices.size() * sizeof(unsigned int), sphereIndices.data(), GL_STATIC_DRAW);

	// Punteros de Atributos de Vértices
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	// Colores (Atributo 1: 3 floats)
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	// Textura Coordenadas (Atributo 2: 2 floats)
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	buildRing(100); // Un anillo de 100 segmentos para que sea redondo
	glGenVertexArrays(1, &ringVAO);
	glGenBuffers(1, &ringVBO);

	glBindVertexArray(ringVAO);
	glBindBuffer(GL_ARRAY_BUFFER, ringVBO);
	glBufferData(GL_ARRAY_BUFFER, ringVertices.size() * sizeof(float), ringVertices.data(), GL_STATIC_DRAW);

	// Mismos atributos para reutilizar el mismo shader
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	//Textura
	stbi_set_flip_vertically_on_load(true);
	// Asignamos a las variables globales
	texProton = load_texture("res/Texture/red.jpg");
	texNeutron = load_texture("res/Texture/blue.jpg");
	texElectron = load_texture("res/Texture/yellow.jpg");
	GLuint texStars = load_texture("res/Texture/stars.jpg");

	// Shader
	Shader myShader("res/Shader/vertexShader.glsl", "res/Shader/fragmentShader.glsl");
	myShader.use();
	myShader.setInt("currentTexture", 0);

	//Se carga el Carbono por defecto al abrir el programa
	cargarCarbono();
	currentAtomState = 2;

	// Iniciamos el bucle de renderizado
	while (!glfwWindowShouldClose(window))
	{
		userInput(window);
		float time = glfwGetTime();

		// Render Color (Fondo del espacio)
		glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		myShader.use();

		//Proyección
		projection = glm::perspective(glm::radians(45.0f), float(SCR_WIDTH) / float(SCR_HEIGHT), 0.1f, 200.0f);
		myShader.setMat4("projection", projection);

		//Vista (Cámara)
		float camX = cameraRadius * cos(glm::radians(camYaw)) * cos(glm::radians(camPitch));
		float camY = cameraRadius * sin(glm::radians(camPitch));
		float camZ = cameraRadius * sin(glm::radians(camYaw)) * cos(glm::radians(camPitch));
		glm::vec3 cameraPos = glm::vec3(camX, camY, camZ);

		view = glm::lookAt(cameraPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
		myShader.setMat4("view", view);
		myShader.setMat4("view", view);

		glBindVertexArray(VAO);
		myShader.setInt("isLightSource", 1);

		for (const auto& nucleon : nucleusParticles)
		{
			glm::mat4 model = glm::mat4(1.0f);

			model = glm::rotate(model, time * 0.5f, glm::vec3(0.0f, 1.0f, 0.0f));

			model = glm::translate(model, nucleon.pos); // Posicionarlo en el racimo
			model = glm::scale(model, glm::vec3(0.25f)); // Hacer cada partícula más pequeña que la esfera original

			myShader.setMat4("model", model);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, nucleon.tex);
			glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);
		}
		myShader.setInt("isLightSource", 0);
		for (const auto& electron : currentAtomElectrons)
		{
			glm::mat4 modelOrbit = glm::mat4(1.0f);
			// Rotamos igual que el electrón
			modelOrbit = glm::rotate(modelOrbit, glm::radians(electron.inclinationX), glm::vec3(1.0f, 0.0f, 0.0f));
			modelOrbit = glm::rotate(modelOrbit, glm::radians(electron.inclinationZ), glm::vec3(0.0f, 0.0f, 1.0f));
			// Escalamos al tamaño de su distancia
			modelOrbit = glm::scale(modelOrbit, glm::vec3(electron.distance));

			myShader.setMat4("model", modelOrbit);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, texElectron);
			glBindVertexArray(ringVAO);
			glDrawArrays(GL_LINE_LOOP, 0, 100);
			glBindVertexArray(VAO);
			glm::mat4 model = glm::mat4(1.0f);

			//Rotar el plano orbital entero para que no sea solo horizontal
			model = glm::rotate(model, glm::radians(electron.inclinationX), glm::vec3(1.0f, 0.0f, 0.0f));
			model = glm::rotate(model, glm::radians(electron.inclinationZ), glm::vec3(0.0f, 0.0f, 1.0f));

			//Trasladar el electrón (Calculando X y Z basados en el tiempo)
			float currentAngle = time * electron.orbitSpeed;
			float x = electron.distance * cos(currentAngle);
			float z = electron.distance * sin(currentAngle);
			model = glm::translate(model, glm::vec3(x, 0.0f, z));

			//Hace que el electrón rote sobre sí mismo (para que la textura gire)
			model = glm::rotate(model, time * 5.0f, glm::vec3(0.0f, 1.0f, 0.0f));

			//Escalar el electrón
			model = glm::scale(model, glm::vec3(0.15f));

			myShader.setMat4("model", model);
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, electron.texture);
			glDrawElements(GL_TRIANGLES, (GLsizei)sphereIndices.size(), GL_UNSIGNED_INT, 0);
		}

		// Traspaso de la pantalla 
		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// Limpiar
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

void responsive(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

void userInput(GLFWwindow* window)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GLFW_TRUE);

	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_TRUE) myPos.y += 0.005f;
	else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_TRUE) myPos.y -= 0.005f;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_TRUE) myPos.x += 0.005f;
	else if (glfwGetKey(window, GLFW_KEY_A) == GLFW_TRUE) myPos.x -= 0.005f;

	if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS && currentAtomState != 1) {
		cargarHidrogeno();
		currentAtomState = 1;
		std::cout << "Cargando modelo: HIDROGENO" << std::endl;
	}
	if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS && currentAtomState != 2) { 
		cargarCarbono();
		currentAtomState = 2;
		std::cout << "Cargando modelo: CARBONO" << std::endl;
	}
	if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS && currentAtomState != 3) {
		cargarOxigeno();
		currentAtomState = 3;
		std::cout << "Cargando modelo: OXIGENO" << std::endl;
	}
	if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS && currentAtomState != 4) {
		cargarHelio();
		currentAtomState = 4;
		std::cout << "Cargando modelo: HELIO" << std::endl;
	}
	if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS && currentAtomState != 5) {
		cargarNitrogeno();
		currentAtomState = 5;
		std::cout << "Cargando modelo: NITROGENO" << std::endl;
	}
}

void mouse_cursor_position(GLFWwindow* window, double xpos, double ypos) {
	if (firstMouse) {
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos;
	lastX = xpos;
	lastY = ypos;

	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
		float sensitivity = 0.3f;
		camYaw += xoffset * sensitivity;
		camPitch += yoffset * sensitivity;
		if (camPitch > 89.0f) camPitch = 89.0f;
		if (camPitch < -89.0f) camPitch = -89.0f;
	}
}

void mouse_scroll_position(GLFWwindow* window, double xoffset, double yoffset) {
	// Acercar y alejar el zoom
	cameraRadius -= (float)yoffset * 1.5f;
	if (cameraRadius < 5.0f) cameraRadius = 5.0f;   // Límite de cerca
	if (cameraRadius > 60.0f) cameraRadius = 60.0f; // Límite de lejos
}

unsigned int load_texture(const char* texture_path)
{
	unsigned int textureID;
	glGenTextures(1, &textureID);
	glBindTexture(GL_TEXTURE_2D, textureID);

	//Filtros
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_NEAREST);

	int width, height, nrChannels;
	unsigned char* data = stbi_load(texture_path, &width, &height, &nrChannels, 0);

	if (data)
	{
		GLenum format = GL_RGB;
		bool formatSupported = true;

		if (nrChannels == 1)
			format = GL_RED;
		else if (nrChannels == 2)
			format = GL_RG; // Soporte para imágenes de 2 canales
		else if (nrChannels == 3)
			format = GL_RGB;
		else if (nrChannels == 4)
			format = GL_RGBA;
		else {
			std::cout << "Advertencia: La imagen tiene " << nrChannels << " canales, formato no soportado." << std::endl;
			formatSupported = false;
		}

		if (formatSupported) {
			glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
			glGenerateMipmap(GL_TEXTURE_2D);
		}
	}
	else
	{
		std::cout << "Error al cargar la Textura\n";
	}

	stbi_image_free(data);

	return textureID;
}
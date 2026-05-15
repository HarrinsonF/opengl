#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <vector>

#include "src/Shader.h"
#include "src/Camera.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "stb_image/stb_image.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#define SCR_WIDTH 1000
#define SCR_HEIGHT 800

// Tiempo para un movimiento fluido (Frames)
float deltaTime = 0.0f;
float lastFrame = 0.0f;

// Instanciar la Cámara (La posicionamos un poco alejada en Z y un poco arriba en Y)
Camera camera(glm::vec3(0.0f, 5.0f, 25.0f));

float lastX = float(SCR_WIDTH) / 2.0f;
float lastY = float(SCR_HEIGHT) / 2.0f;
bool isFirstMouse = true;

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

void cargarHelio() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();
	// Helio: 2 Protones, 2 Neutrones
	nucleusParticles = {
		{ glm::vec3(0.1f,  0.1f,  0.1f), texProton },  { glm::vec3(-0.1f, -0.1f, -0.1f), texProton },
		{ glm::vec3(0.1f, -0.1f, -0.1f), texNeutron }, { glm::vec3(-0.1f,  0.1f,  0.1f), texNeutron }
	};
	// 2 electrones en la capa interna
	currentAtomElectrons = {
		{ 3.0f, 2.5f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.5f, 90.0f, 90.0f, texElectron }
	};
}

void cargarNitrogeno() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();
	// Nitrógeno: 7 Protones, 7 Neutrones
	for (int i = 0; i < 7; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.3f, cos(i) * 0.3f, sin(i * 2) * 0.2f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.3f, sin(i) * 0.3f, -sin(i * 2) * 0.2f), texNeutron });
	}
	// 7 electrones (2 internos, 5 externos)
	currentAtomElectrons = {
		{ 3.0f, 2.0f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.0f, 90.0f, 0.0f, texElectron },
		{ 6.0f, 1.1f, 45.0f, 45.0f, texElectron }, { 6.0f, 1.1f, -45.0f, -45.0f, texElectron },
		{ 6.0f, 1.1f, 45.0f, -45.0f, texElectron }, { 6.0f, 1.1f, -45.0f, 45.0f, texElectron },
		{ 6.0f, 1.1f, 0.0f, 90.0f, texElectron }
	};
}

void cargarOxigeno() {
	nucleusParticles.clear();
	currentAtomElectrons.clear();
	// Oxígeno: 8 Protones, 8 Neutrones
	for (int i = 0; i < 8; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.35f, cos(i) * 0.35f, 0.1f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.35f, -sin(i) * 0.35f, -0.1f), texNeutron });
	}
	// 8 electrones (2 internos, 6 externos)
	currentAtomElectrons = {
		{ 3.0f, 2.2f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.2f, 90.0f, 0.0f, texElectron },
		{ 6.5f, 1.0f, 45.0f, 45.0f, texElectron }, { 6.5f, 1.0f, -45.0f, -45.0f, texElectron },
		{ 6.5f, 1.0f, 45.0f, -45.0f, texElectron }, { 6.5f, 1.0f, -45.0f, 45.0f, texElectron },
		{ 6.5f, 1.0f, 75.0f, 15.0f, texElectron }, { 6.5f, 1.0f, -75.0f, -15.0f, texElectron }
	};
}

void cargarSodio() { // Na - Número Atómico 11
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 11 Protones, 12 Neutrones
	for (int i = 0; i < 11; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.4f, cos(i) * 0.4f, sin(i * 2) * 0.3f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.4f, sin(i) * 0.4f, -sin(i * 2) * 0.3f), texNeutron });
	}
	nucleusParticles.push_back({ glm::vec3(0.0f, 0.0f, 0.0f), texNeutron }); // El neutrón extra

	// Electrones: 11 (Capa 1: 2, Capa 2: 8, Capa 3: 1)
	currentAtomElectrons = {
		// Capa 1 (Distancia 3.0f)
		{ 3.0f, 2.0f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.0f, 90.0f, 0.0f, texElectron },
		// Capa 2 (Distancia 6.0f) - 8 electrones
		{ 6.0f, 1.1f, 45.0f, 45.0f, texElectron }, { 6.0f, 1.1f, -45.0f, -45.0f, texElectron },
		{ 6.0f, 1.1f, 45.0f, -45.0f, texElectron }, { 6.0f, 1.1f, -45.0f, 45.0f, texElectron },
		{ 6.0f, 1.1f, 0.0f, 90.0f, texElectron }, { 6.0f, 1.1f, 90.0f, 90.0f, texElectron },
		{ 6.0f, 1.1f, 30.0f, 60.0f, texElectron }, { 6.0f, 1.1f, -30.0f, -60.0f, texElectron },
		// Capa 3 (Distancia 9.0f) - 1 electrón girando más lento
		{ 9.0f, 0.7f, 15.0f, 15.0f, texElectron }
	};
}

void cargarCalcio() { // Ca - Número Atómico 20
	nucleusParticles.clear();
	currentAtomElectrons.clear();

	// Núcleo: 20 Protones, 20 Neutrones (Un racimo grande)
	for (int i = 0; i < 20; i++) {
		// Multiplicamos por 0.5f para que el núcleo ocupe un poco más de espacio
		nucleusParticles.push_back({ glm::vec3(sin(i * 1.5) * 0.5f, cos(i) * 0.5f, sin(i) * 0.4f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.5f, -sin(i * 1.5) * 0.5f, -cos(i) * 0.4f), texNeutron });
	}

	// Electrones: 20 (Capa 1: 2, Capa 2: 8, Capa 3: 8, Capa 4: 2)
	currentAtomElectrons = {
		// Capa 1 (Distancia 3.0f)
		{ 3.0f, 2.0f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.0f, 90.0f, 0.0f, texElectron },
		// Capa 2 (Distancia 6.0f) - 8 electrones
		{ 6.0f, 1.2f, 45.0f, 45.0f, texElectron }, { 6.0f, 1.2f, -45.0f, -45.0f, texElectron },
		{ 6.0f, 1.2f, 45.0f, -45.0f, texElectron }, { 6.0f, 1.2f, -45.0f, 45.0f, texElectron },
		{ 6.0f, 1.2f, 0.0f, 90.0f, texElectron }, { 6.0f, 1.2f, 90.0f, 90.0f, texElectron },
		{ 6.0f, 1.2f, 30.0f, 60.0f, texElectron }, { 6.0f, 1.2f, -30.0f, -60.0f, texElectron },
		// Capa 3 (Distancia 9.0f) - 8 electrones
		{ 9.0f, 0.8f, 15.0f, 15.0f, texElectron }, { 9.0f, 0.8f, -15.0f, -15.0f, texElectron },
		{ 9.0f, 0.8f, 75.0f, 75.0f, texElectron }, { 9.0f, 0.8f, -75.0f, -75.0f, texElectron },
		{ 9.0f, 0.8f, 15.0f, -15.0f, texElectron }, { 9.0f, 0.8f, -15.0f, 15.0f, texElectron },
		{ 9.0f, 0.8f, 10.0f, 80.0f, texElectron }, { 9.0f, 0.8f, -10.0f, -80.0f, texElectron },
		// Capa 4 (Distancia 12.0f) - 2 electrones más lentos
		{ 12.0f, 0.4f, 0.0f, 45.0f, texElectron }, { 12.0f, 0.4f, 90.0f, 45.0f, texElectron }
	};
}

void cargarLitio() { // Li - Número Atómico 3
	nucleusParticles.clear(); currentAtomElectrons.clear();
	// Núcleo: 3 Protones, 4 Neutrones
	for (int i = 0; i < 3; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.2f, cos(i) * 0.2f, 0.1f), texProton });
	for (int i = 0; i < 4; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.2f, -sin(i) * 0.2f, -0.1f), texNeutron });

	// Electrones: 3 (Capa 1: 2, Capa 2: 1)
	currentAtomElectrons = {
		{ 3.0f, 2.5f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.5f, 90.0f, 90.0f, texElectron },
		{ 6.0f, 1.2f, 45.0f, 45.0f, texElectron }
	};
}

void cargarBerilio() { // Be - Número Atómico 4
	nucleusParticles.clear(); currentAtomElectrons.clear();
	// Núcleo: 4 Protones, 5 Neutrones
	for (int i = 0; i < 4; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.25f, cos(i) * 0.25f, 0.1f), texProton });
	for (int i = 0; i < 5; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.25f, -sin(i) * 0.25f, -0.1f), texNeutron });

	// Electrones: 4 (Capa 1: 2, Capa 2: 2)
	currentAtomElectrons = {
		{ 3.0f, 2.5f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.5f, 90.0f, 90.0f, texElectron },
		{ 6.0f, 1.2f, 45.0f, 45.0f, texElectron }, { 6.0f, 1.2f, -45.0f, -45.0f, texElectron }
	};
}

void cargarBoro() { // B - Número Atómico 5
	nucleusParticles.clear(); currentAtomElectrons.clear();
	// Núcleo: 5 Protones, 6 Neutrones
	for (int i = 0; i < 5; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.3f, cos(i) * 0.3f, 0.1f), texProton });
	for (int i = 0; i < 6; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.3f, -sin(i) * 0.3f, -0.1f), texNeutron });

	// Electrones: 5 (Capa 1: 2, Capa 2: 3)
	currentAtomElectrons = {
		{ 3.0f, 2.5f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.5f, 90.0f, 90.0f, texElectron },
		{ 6.0f, 1.2f, 45.0f, 45.0f, texElectron }, { 6.0f, 1.2f, -45.0f, -45.0f, texElectron },
		{ 6.0f, 1.2f, 45.0f, -45.0f, texElectron }
	};
}

void cargarFluor() { // F - Número Atómico 9
	nucleusParticles.clear(); currentAtomElectrons.clear();
	// Núcleo: 9 Protones, 10 Neutrones
	for (int i = 0; i < 9; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.35f, cos(i) * 0.35f, sin(i) * 0.2f), texProton });
	for (int i = 0; i < 10; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.35f, -sin(i) * 0.35f, -sin(i) * 0.2f), texNeutron });

	// Electrones: 9 (Capa 1: 2, Capa 2: 7)
	currentAtomElectrons = {
		{ 3.0f, 2.2f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.2f, 90.0f, 0.0f, texElectron },
		{ 6.5f, 1.0f, 45.0f, 45.0f, texElectron }, { 6.5f, 1.0f, -45.0f, -45.0f, texElectron },
		{ 6.5f, 1.0f, 45.0f, -45.0f, texElectron }, { 6.5f, 1.0f, -45.0f, 45.0f, texElectron },
		{ 6.5f, 1.0f, 75.0f, 15.0f, texElectron }, { 6.5f, 1.0f, -75.0f, -15.0f, texElectron },
		{ 6.5f, 1.0f, 0.0f, 90.0f, texElectron }
	};
}

void cargarNeon() { // Ne - Número Atómico 10
	nucleusParticles.clear(); currentAtomElectrons.clear();
	// Núcleo: 10 Protones, 10 Neutrones
	for (int i = 0; i < 10; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.4f, cos(i) * 0.4f, sin(i) * 0.2f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.4f, -sin(i) * 0.4f, -sin(i) * 0.2f), texNeutron });
	}

	// Electrones: 10 (Capa 1: 2, Capa 2: 8 - ¡Capa llena!)
	currentAtomElectrons = {
		{ 3.0f, 2.2f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.2f, 90.0f, 0.0f, texElectron },
		{ 6.5f, 1.0f, 45.0f, 45.0f, texElectron }, { 6.5f, 1.0f, -45.0f, -45.0f, texElectron },
		{ 6.5f, 1.0f, 45.0f, -45.0f, texElectron }, { 6.5f, 1.0f, -45.0f, 45.0f, texElectron },
		{ 6.5f, 1.0f, 75.0f, 15.0f, texElectron }, { 6.5f, 1.0f, -75.0f, -15.0f, texElectron },
		{ 6.5f, 1.0f, 0.0f, 90.0f, texElectron }, { 6.5f, 1.0f, 90.0f, 90.0f, texElectron }
	};
}

void cargarMagnesio() { // Mg - 12
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 12; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.4f, cos(i) * 0.4f, sin(i * 2) * 0.3f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.4f, sin(i) * 0.4f, -sin(i * 2) * 0.3f), texNeutron });
	}
	// 12 Electrones: Capa 1 (2), Capa 2 (8), Capa 3 (2)
	currentAtomElectrons = {
		{ 3.0f, 2.0f, 0.0f, 0.0f, texElectron }, { 3.0f, 2.0f, 90.0f, 0.0f, texElectron },
		{ 6.0f, 1.1f, 45.0f, 45.0f, texElectron }, { 6.0f, 1.1f, -45.0f, -45.0f, texElectron },
		{ 6.0f, 1.1f, 45.0f, -45.0f, texElectron }, { 6.0f, 1.1f, -45.0f, 45.0f, texElectron },
		{ 6.0f, 1.1f, 0.0f, 90.0f, texElectron }, { 6.0f, 1.1f, 90.0f, 90.0f, texElectron },
		{ 6.0f, 1.1f, 30.0f, 60.0f, texElectron }, { 6.0f, 1.1f, -30.0f, -60.0f, texElectron },
		{ 9.0f, 0.7f, 15.0f, 15.0f, texElectron }, { 9.0f, 0.7f, -15.0f, -15.0f, texElectron }
	};
}

void cargarAluminio() { // Al - 13
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 13; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.4f, cos(i) * 0.4f, sin(i) * 0.3f), texProton });
	for (int i = 0; i < 14; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.4f, -sin(i) * 0.4f, -cos(i) * 0.3f), texNeutron });
	// 13 Electrones: Capa 1 (2), Capa 2 (8), Capa 3 (3)
	cargarMagnesio(); // Truco: Cargamos los 12 del Magnesio para no reescribir todo
	currentAtomElectrons.push_back({ 9.0f, 0.7f, 0.0f, 45.0f, texElectron }); // Y le sumamos 1
}

void cargarSilicio() { // Si - 14
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 14; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.45f, cos(i) * 0.45f, sin(i) * 0.3f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.45f, -sin(i) * 0.45f, -cos(i) * 0.3f), texNeutron });
	}
	cargarAluminio(); currentAtomElectrons.push_back({ 9.0f, 0.7f, 90.0f, 45.0f, texElectron }); // Sumamos 1 más
}

void cargarFosforo() { // P - 15
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 15; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.45f, cos(i) * 0.45f, 0.2f), texProton });
	for (int i = 0; i < 16; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.45f, -sin(i) * 0.45f, -0.2f), texNeutron });
	cargarSilicio(); currentAtomElectrons.push_back({ 9.0f, 0.7f, 45.0f, 0.0f, texElectron }); // Sumamos 1 más
}

void cargarAzufre() { // S - 16
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 16; i++) {
		nucleusParticles.push_back({ glm::vec3(sin(i) * 0.45f, cos(i) * 0.45f, sin(i * 2) * 0.3f), texProton });
		nucleusParticles.push_back({ glm::vec3(cos(i) * 0.45f, sin(i) * 0.45f, -sin(i * 2) * 0.3f), texNeutron });
	}
	cargarFosforo(); currentAtomElectrons.push_back({ 9.0f, 0.7f, -45.0f, 0.0f, texElectron }); // Sumamos 1 más
}

void cargarCloro() { // Cl - 17
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 17; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.5f, cos(i) * 0.5f, 0.3f), texProton });
	for (int i = 0; i < 18; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.5f, -sin(i) * 0.5f, -0.3f), texNeutron });
	cargarAzufre(); currentAtomElectrons.push_back({ 9.0f, 0.7f, 0.0f, 90.0f, texElectron }); // Sumamos 1 más
}

void cargarArgon() { // Ar - 18
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 18; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.5f, cos(i) * 0.5f, sin(i) * 0.4f), texProton });
	for (int i = 0; i < 22; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.5f, -sin(i) * 0.5f, -sin(i) * 0.4f), texNeutron });
	cargarCloro(); currentAtomElectrons.push_back({ 9.0f, 0.7f, 90.0f, 90.0f, texElectron }); // Capa 3 llena
}

void cargarPotasio() { // K - 19
	nucleusParticles.clear(); currentAtomElectrons.clear();
	for (int i = 0; i < 19; i++) nucleusParticles.push_back({ glm::vec3(sin(i) * 0.5f, cos(i) * 0.5f, 0.2f), texProton });
	for (int i = 0; i < 20; i++) nucleusParticles.push_back({ glm::vec3(cos(i) * 0.5f, -sin(i) * 0.5f, -0.2f), texNeutron });
	cargarArgon(); // Cargamos los 18 anteriores
	currentAtomElectrons.push_back({ 12.0f, 0.4f, 45.0f, 45.0f, texElectron }); // Inicia Capa 4 a distancia 12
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
	//glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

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

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	ImGui::StyleColorsDark(); // Tema oscuro, queda genial con el espacio
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330 core");

	// Iniciamos el bucle de renderizado
	while (!glfwWindowShouldClose(window))
	{
		// 1. Calcular el DeltaTime
		float currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;

		// Iniciar el frame de ImGui
		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
		ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(350, 500), ImGuiCond_Always);
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoCollapse;

		// --- VENTANA DEL SIMULADOR ---
		ImGui::Begin("Panel Educativo: Modelos Atomicos", NULL, flags);

		ImGui::Text("Seleccione un elemento para simular:");

		// Usamos un Combo Box (Lista desplegable) para no depender del teclado
		const char* elementos[] = {
			"1. Hidrogeno (H)", "2. Helio (He)", "3. Litio (Li)", "4. Berilio (Be)", "5. Boro (B)",
			"6. Carbono (C)", "7. Nitrogeno (N)", "8. Oxigeno (O)", "9. Fluor (F)", "10. Neon (Ne)",
			"11. Sodio (Na)", "12. Magnesio (Mg)", "13. Aluminio (Al)", "14. Silicio (Si)", "15. Fosforo (P)",
			"16. Azufre (S)", "17. Cloro (Cl)", "18. Argon (Ar)", "19. Potasio (K)", "20. Calcio (Ca)"
		};
		static int elementoActual = 5;

		ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Seleccion de Elemento:");
		if (ImGui::Combo("##combo", &elementoActual, elementos, IM_ARRAYSIZE(elementos))) {
			if (elementoActual == 0) cargarHidrogeno();
			else if (elementoActual == 1) cargarHelio();
			else if (elementoActual == 2) cargarLitio();
			else if (elementoActual == 3) cargarBerilio();
			else if (elementoActual == 4) cargarBoro();
			else if (elementoActual == 5) cargarCarbono();
			else if (elementoActual == 6) cargarNitrogeno();
			else if (elementoActual == 7) cargarOxigeno();
			else if (elementoActual == 8) cargarFluor();
			else if (elementoActual == 9) cargarNeon();
			else if (elementoActual == 10) cargarSodio();
			else if (elementoActual == 11) cargarMagnesio();
			else if (elementoActual == 12) cargarAluminio();
			else if (elementoActual == 13) cargarSilicio();
			else if (elementoActual == 14) cargarFosforo();
			else if (elementoActual == 15) cargarAzufre();
			else if (elementoActual == 16) cargarCloro();
			else if (elementoActual == 17) cargarArgon();
			else if (elementoActual == 18) cargarPotasio();
			else if (elementoActual == 19) cargarCalcio();
		}

		ImGui::Separator(); // Una línea divisoria

		// --- ÁREA INFORMATIVA DINÁMICA ---
		if (elementoActual == 0) {
			ImGui::Text("Simbolo: H | Masa: 1 u\nNucleo: 1 Proton | 0 Neutrones");
			ImGui::TextWrapped("Aplicacion: El elemento mas ligero. Esencial como combustible estelar y en el sol.");
		}
		else if (elementoActual == 1) {
			ImGui::Text("Simbolo: He | Masa: 4 u\nNucleo: 2 Protones | 2 Neutrones");
			ImGui::TextWrapped("Aplicacion: Gas noble mas ligero. Usado comunmente para inflar globos flotantes.");
		}
		else if (elementoActual == 2) {
			ImGui::Text("Simbolo: Li | Masa: 7 u\nNucleo: 3 Protones | 4 Neutrones");
			ImGui::TextWrapped("Aplicacion: Metal alcalino super ligero. Fundamental en la creacion de baterias recargables modernas.");
		}
		else if (elementoActual == 3) {
			ImGui::Text("Simbolo: Be | Masa: 9 u\nNucleo: 4 Protones | 5 Neutrones");
			ImGui::TextWrapped("Aplicacion: Usado en espejos de telescopios espaciales y componentes aeroespaciales.");
		}
		else if (elementoActual == 4) {
			ImGui::Text("Simbolo: B | Masa: 11 u\nNucleo: 5 Protones | 6 Neutrones");
			ImGui::TextWrapped("Aplicacion: Metaloide usado como aditivo en ignicion de cohetes espaciales y vidrio resistente.");
		}
		else if (elementoActual == 5) {
			ImGui::Text("Simbolo: C | Masa: 12 u\nNucleo: 6 Protones | 6 Neutrones");
			ImGui::TextWrapped("Aplicacion: La base de la vida. Se encuentra en el ADN y forma diamantes.");
		}
		else if (elementoActual == 6) {
			ImGui::Text("Simbolo: N | Masa: 14 u\nNucleo: 7 Protones | 7 Neutrones");
			ImGui::TextWrapped("Aplicacion: Principal componente del aire. Usado en forma liquida para refrigeracion extrema.");
		}
		else if (elementoActual == 7) {
			ImGui::Text("Simbolo: O | Masa: 16 u\nNucleo: 8 Protones | 8 Neutrones");
			ImGui::TextWrapped("Aplicacion: Indispensable para la respiracion. Utilizado por buzos y en hospitales.");
		}
		else if (elementoActual == 8) {
			ImGui::Text("Simbolo: F | Masa: 19 u\nNucleo: 9 Protones | 10 Neutrones");
			ImGui::TextWrapped("Aplicacion: Gas reactivo. Agregado en forma de fluoruro a las pastas dentales.");
		}
		else if (elementoActual == 9) {
			ImGui::Text("Simbolo: Ne | Masa: 20 u\nNucleo: 10 Protones | 10 Neutrones");
			ImGui::TextWrapped("Aplicacion: Gas noble famoso por su uso en brillantes letreros luminosos de neon.");
		}
		else if (elementoActual == 10) {
			ImGui::Text("Simbolo: Na | Masa: 23 u\nNucleo: 11 Protones | 12 Neutrones");
			ImGui::TextWrapped("Aplicacion: Usado en lamparas de vapor de sodio (alumbrado publico) y en la sal de mesa.");
		}
		else if (elementoActual == 11) {
			ImGui::Text("Simbolo: Mg | Masa: 24 u\nNucleo: 12 Protones | 12 Neutrones");
			ImGui::TextWrapped("Aplicacion: Brilla con luz blanca intensa al quemarse. Muy usado en bengalas y fuegos artificiales.");
		}
		else if (elementoActual == 12) {
			ImGui::Text("Simbolo: Al | Masa: 27 u\nNucleo: 13 Protones | 14 Neutrones");
			ImGui::TextWrapped("Aplicacion: Metal ligero no magnetico. Usado masivamente en latas de refresco y papel aluminio.");
		}
		else if (elementoActual == 13) {
			ImGui::Text("Simbolo: Si | Masa: 28 u\nNucleo: 14 Protones | 14 Neutrones");
			ImGui::TextWrapped("Aplicacion: Semiconductor vital. Es la base de los paneles solares y los microchips de computadoras.");
		}
		else if (elementoActual == 14) {
			ImGui::Text("Simbolo: P | Masa: 31 u\nNucleo: 15 Protones | 16 Neutrones");
			ImGui::TextWrapped("Aplicacion: Altamente reactivo. Se utiliza en las cabezas de los fosforos y en fertilizantes agricolas.");
		}
		else if (elementoActual == 15) {
			ImGui::Text("Simbolo: S | Masa: 32 u\nNucleo: 16 Protones | 16 Neutrones");
			ImGui::TextWrapped("Aplicacion: Usado en la polvora, vulcanizacion del caucho y se extrae de formaciones rocosas amarillas.");
		}
		else if (elementoActual == 16) {
			ImGui::Text("Simbolo: Cl | Masa: 35 u\nNucleo: 17 Protones | 18 Neutrones");
			ImGui::TextWrapped("Aplicacion: Potente desinfectante. Es el quimico principal para la purificacion de agua en piscinas.");
		}
		else if (elementoActual == 17) {
			ImGui::Text("Simbolo: Ar | Masa: 39 u\nNucleo: 18 Protones | 21 Neutrones");
			ImGui::TextWrapped("Aplicacion: Gas inerte. Protege el filamento dentro de las bombillas incandescentes tradicionales.");
		}
		else if (elementoActual == 18) {
			ImGui::Text("Simbolo: K | Masa: 39 u\nNucleo: 19 Protones | 20 Neutrones");
			ImGui::TextWrapped("Aplicacion: Mineral esencial para el cuerpo humano, famoso por encontrarse en los platanos/bananas.");
		}
		else if (elementoActual == 19) {
			ImGui::Text("Simbolo: Ca | Masa: 40 u\nNucleo: 20 Protones | 20 Neutrones");
			ImGui::TextWrapped("Aplicacion: Vital para la estructura osea. Se encuentra abundantemente en la leche humana y animal.");
		}

		ImGui::Separator();
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Instrucciones de visualizacion:");
		ImGui::BulletText("W, A, S, D: Volar por el espacio");
		ImGui::BulletText("Arrastrar Clic Izq: Rotar atomo");
		ImGui::BulletText("Rueda Mouse: Zoom in/out");

		ImGui::End();

		lastFrame = currentFrame;

		// 2. Procesar la entrada del usuario
		userInput(window);
		float time = currentFrame;

		// Render Color
		glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		myShader.use();

		// 3. Proyección (Ahora usa el Zoom de la clase Camera)
		projection = glm::perspective(glm::radians(camera.Zoom), float(SCR_WIDTH) / float(SCR_HEIGHT), 0.1f, 200.0f);
		myShader.setMat4("projection", projection);

		// 4. Vista (Ahora se obtiene directamente de la clase Camera)
		view = camera.GetViewMatrix();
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

		// Renderizar ImGui
		ImGui::Render();
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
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

	// --- CONTROLES DE LA CÁMARA (Vuelo libre) ---
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_TRUE) // Adelante
		camera.ProcessKeyboard(FORWARD, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_TRUE) // Atrás
		camera.ProcessKeyboard(BACKWARD, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_TRUE) // Derecha
		camera.ProcessKeyboard(RIGHT, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_TRUE) // Izquierda
		camera.ProcessKeyboard(LEFT, deltaTime);

	// Opcional: Subir y bajar verticalmente (con Espacio y Shift)
	if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_TRUE)
		camera.ProcessKeyboard(UP, deltaTime);
	if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_TRUE)
		camera.ProcessKeyboard(DOWN, deltaTime);
}

void mouse_cursor_position(GLFWwindow* window, double xpos, double ypos)
{
	if (isFirstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		isFirstMouse = false;
	}

	float xoffset = xpos - lastX;
	float yoffset = lastY - ypos; // Invertido: Y crece hacia abajo

	// Siempre actualizamos la última posición para que no haya "saltos" bruscos al hacer clic
	lastX = xpos;
	lastY = ypos;

	// ¡LA CORRECCIÓN!: Solo enviamos el movimiento a la cámara si el botón izquierdo está presionado
	if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
		camera.ProcessMouseMovement(xoffset, yoffset);
	}
}

void mouse_scroll_position(GLFWwindow* window, double xoffset, double yoffset)
{
	// Enviamos la rueda del ratón para hacer Zoom In/Out
	camera.ProcessMouseScroll(yoffset);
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
#include "SkyBox.hpp"
#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp> //core glm functionality
#include <glm/gtc/matrix_transform.hpp> //glm extension for generating common transformation matrices
#include <glm/gtc/matrix_inverse.hpp> //glm extension for computing inverse matrices
#include <glm/gtc/type_ptr.hpp> //glm extension for accessing the internal data structure of glm types

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"

#include <iostream>

// window
gps::Window myWindow;

// matrices
glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// light parameters
glm::vec3 lightDir;
glm::vec3 lightColor;

// shader uniform locations
GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;

float lastX = 512, lastY = 384;
float yaw = 90.0f, pitch = 0.0f;
bool firstMouse = true;

// skybox
gps::SkyBox mySkyBox;
gps::Shader skyboxShader;

// camera
gps::Camera myCamera(
    glm::vec3(0.0f, 3.0f, -45.0f),
    glm::vec3(0.0f, 3.0f, 100.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

GLfloat cameraSpeed = 0.1f;

GLboolean pressedKeys[1024];
static int displayMode = 0;

// models
gps::Model3D azir;
gps::Model3D sand_soldier;
gps::Model3D ult_soldier;
gps::Model3D rathalos;
gps::Model3D pyramid;
gps::Model3D sun_disc;
gps::Model3D desert;
GLfloat angle;

// shaders
gps::Shader myBasicShader;
gps::Shader depthMapShader;
gps::Shader fireShader;

// lights
glm::vec4 lightRotation;
glm::vec3 pointLightColor = glm::vec3(0.8f, 0.6f, 0.3f);
// shadows
GLuint shadowMapFBO;
GLuint depthMapTexture;
const int SHADOW_WIDTH = 4096;
const int SHADOW_HEIGHT = 4096;

//animation
GLfloat sunRotationAngle = 0.0f;

//night toggle
bool isNight = false;
float nightAmbient =0.05f;
float dayAmbient = 0.1f;

//fog - sandstorm
bool showFog = false;
GLint fogShowLoc;

//fire animation
bool fireAnimation = false;
float fireIntensity = 0.0f;
float firePulse = 0.0f;
GLuint fireVAO, fireVBO;
const int NUM_FIRE_PARTICLES = 150;

//cinematic
bool cinematicMode = false;
bool wasCinematicMode = false;
float cinematicTime = 0.0f;
float cameraRadius = 60.0f;
float cameraHeight = 10.0f;
float cinematicAngle = 0.0f;

GLenum glCheckError_(const char *file, int line)
{
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR) {
		std::string error;
		switch (errorCode) {
            case GL_INVALID_ENUM:
                error = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error = "INVALID_VALUE";
                break;
            case GL_INVALID_OPERATION:
                error = "INVALID_OPERATION";
                break;
            case GL_OUT_OF_MEMORY:
                error = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error = "INVALID_FRAMEBUFFER_OPERATION";
                break;
        }
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);
	//TODO
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

	if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        myCamera.toggleNoClip();
    }

	if (key == GLFW_KEY_N && action == GLFW_PRESS) {
        isNight = !isNight;

        myBasicShader.useShaderProgram();
        if (isNight) {
                lightColor = glm::vec3(0.1f, 0.1f, 0.3f);
            } else {
                lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
            }
        glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));
        glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "ambientStrength"), isNight ? nightAmbient : dayAmbient);

        glClearColor(isNight ? 0.01f : 0.7f, isNight ? 0.01f : 0.7f, isNight ? 0.05f : 0.7f, 1.0f);
    }

	if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        showFog = !showFog;
    }

	if (key == GLFW_KEY_R && action == GLFW_PRESS) {
	    fireAnimation = !fireAnimation;
		if (!fireAnimation) {
            fireIntensity = 0.0f;
        }
    }

	if (key == GLFW_KEY_T && action == GLFW_PRESS) {
	    displayMode = (displayMode + 1) % 3;
	    if (displayMode == 0) {
	        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	    } else if (displayMode == 1) {
	        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	    } else if (displayMode == 2) {
	        glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
	    }
    }

	if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos; lastY = ypos;
        firstMouse = false;
    }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos; lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity; yoffset *= sensitivity;
    yaw += xoffset; pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    myCamera.rotate(pitch, yaw);
    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
}

void processMovement() {
    if (pressedKeys[GLFW_KEY_LEFT_SHIFT]) {
        cameraSpeed = 0.4f;
    } else {
        cameraSpeed = 0.1f;
    }

    if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) {
        cinematicAngle += 0.01f;
        wasCinematicMode = true;

        float radius = 50.0f;
        float x = sin(cinematicAngle) * radius;
        float z = cos(cinematicAngle) * radius;
        float y = 20.0f;

        myCamera.setPosition(glm::vec3(x, y, z));

        myCamera.lookAt(glm::vec3(0.0f, 0.0f, 0.0f));

        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

        fireShader.useShaderProgram();
        glUniformMatrix4fv(glGetUniformLocation(fireShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    }
    if (!pressedKeys[GLFW_KEY_LEFT_CONTROL] && wasCinematicMode) {
            yaw = myCamera.getYaw();
            pitch = myCamera.getPitch();

            if (pitch > 89.0f) pitch = 89.0f;
            if (pitch < -89.0f) pitch = -89.0f;

            firstMouse = true;
            wasCinematicMode = false;
        }

	if (pressedKeys[GLFW_KEY_W]) {
		myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
		//update view matrix
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        // compute normal matrix for teapot
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

	if (pressedKeys[GLFW_KEY_S]) {
		myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
        //update view matrix
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        // compute normal matrix for teapot
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

	if (pressedKeys[GLFW_KEY_A]) {
		myCamera.move(gps::MOVE_LEFT, cameraSpeed);
        //update view matrix
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        // compute normal matrix for teapot
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

	if (pressedKeys[GLFW_KEY_D]) {
		myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
        //update view matrix
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        // compute normal matrix for teapot
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

    sunRotationAngle += 0.1f;
    if(fireAnimation) {
        firePulse += 0.01f;
        fireIntensity = 0.8f + glm::sin(firePulse * 3.0f) * 0.2f;
    }

}

void initOpenGLWindow() {
    myWindow.Create(1024, 768, "OpenGL Project Core");
}

void setWindowCallbacks() {
	glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void initOpenGLState() {
    glClearColor(0.07f, 0.07f, 0.07f, 1.0f);
	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise
}

void initModels() {
    azir.LoadModel("models/azir/azir.obj");
    sand_soldier.LoadModel("models/sand_soldier/sand_soldier.obj");
    ult_soldier.LoadModel("models/ult_soldier/ult_soldier.obj");
    rathalos.LoadModel("models/rathalos/rathalos.obj");
    pyramid.LoadModel("models/pyramid/pyramid.obj");
    sun_disc.LoadModel("models/sun_disc/sun_disc.obj");
    desert.LoadModel("models/desert/desert.obj");
}

void initFireParticles() {

    std::vector<float> particleData;
    for (int i = 0; i < NUM_FIRE_PARTICLES; i++) {
        particleData.push_back(0.0f); // x
        particleData.push_back(0.0f); // y
        particleData.push_back(0.0f); // z
    }

    glGenVertexArrays(1, &fireVAO);
    glGenBuffers(1, &fireVBO);

    glBindVertexArray(fireVAO);
    glBindBuffer(GL_ARRAY_BUFFER, fireVBO);
    glBufferData(GL_ARRAY_BUFFER, particleData.size() * sizeof(float),
                 particleData.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glBindVertexArray(0);
}

void initShaders() {
	myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag");
	skyboxShader.loadShader(
        "shaders/skyboxShader.vert",
        "shaders/skyboxShader.frag");
	depthMapShader.loadShader(
        "shaders/depthMap.vert",
        "shaders/depthMap.frag");
	fireShader.loadShader(
        "shaders/fire.vert",
        "shaders/fire.frag");
}

void renderRathalosFire() {
    if (!fireAnimation) return;
    fireShader.useShaderProgram();

    glm::vec3 rathalosPos = glm::vec3(-1.6f, 30.0f, 10.0f);
    glm::vec3 mouthOffset = glm::vec3(0.0f, 1.0f, -2.5f);

    float rotRad = glm::radians(180.0f);
    glm::mat4 fireModel = glm::translate(glm::mat4(1.0f), rathalosPos);
    fireModel = glm::rotate(fireModel, rotRad, glm::vec3(0.0f, 1.0f, 0.0f));
    fireModel = glm::translate(fireModel, mouthOffset);
    fireModel = glm::scale(fireModel, glm::vec3(0.8f));

    glUniformMatrix4fv(glGetUniformLocation(fireShader.shaderProgram, "model"),
                       1, GL_FALSE, glm::value_ptr(fireModel));
    glUniformMatrix4fv(glGetUniformLocation(fireShader.shaderProgram, "view"),
                       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(fireShader.shaderProgram, "projection"),
                       1, GL_FALSE, glm::value_ptr(projection));
    glUniform1f(glGetUniformLocation(fireShader.shaderProgram, "time"), firePulse);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE);
    glEnable(GL_PROGRAM_POINT_SIZE);

    glBindVertexArray(fireVAO);

    glDrawArrays(GL_POINTS, 0, NUM_FIRE_PARTICLES);

    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_PROGRAM_POINT_SIZE);
}

void initUniforms() {
	myBasicShader.useShaderProgram();

    // create model matrix for teapot
    model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
	modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

	// get view matrix for current camera
	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
	// send view matrix to shader
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    // compute normal matrix for teapot
    normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

	// create projection matrix
	projection = glm::perspective(glm::radians(45.0f),
                               (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
                               0.1f, 500.0f);
	projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
	// send projection matrix to shader
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	//set the light direction (direction towards the light)
	lightDir = glm::vec3(2.0f, 1.0f, 1.0f);
	lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
	// send light dir to shader
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

	glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "ambientStrength"), dayAmbient);
	//set light color
	lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
	// lightColor = glm::vec3(0.1f, 0.1f, 0.3f);
	lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
	// send light color to shader
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));
	glm::vec3 pointPos = glm::vec3(0.0f, 1.0f, -43.0f);
	glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPositions[0]"), 1, glm::value_ptr(pointPos));
	glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "numPointLights"), 1);
	glm::vec3 sunColor = glm::vec3(1.0f, 0.8f, 0.5f);
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColors[0]"), 1, glm::value_ptr(sunColor));

	fogShowLoc = glGetUniformLocation(myBasicShader.shaderProgram, "showFog");
}


void renderObject(gps::Model3D& model, gps::Shader shader, glm::mat4 modelMatrix) {
    shader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    if(shader.shaderProgram == myBasicShader.shaderProgram)
    {
        normalMatrix = glm::mat3(glm::inverseTranspose(view * modelMatrix));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
    }
    model.Draw(shader);
}

void initSkyBox() {
    std::vector<const GLchar*> faces;
    faces.push_back("skybox/right.png");
    faces.push_back("skybox/left.png");
    faces.push_back("skybox/top.png");
    faces.push_back("skybox/bottom.png");
    faces.push_back("skybox/front.png");
    faces.push_back("skybox/back.png");

    mySkyBox.Load(faces);
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
}

glm::mat4 computeLightSpaceTrMatrix()
{
    glm::vec3 lightPos;
    glm::vec3 lookAt = glm::vec3(0.0f, 0.0f, -25.0f);

    if (isNight) {
        lightPos = glm::vec3(0.0f, 25.0f, -43.0f);
    } else {
        lightPos = glm::normalize(lightDir) * 35.0f;
    }

    glm::mat4 lightProjection = glm::ortho(-80.0f, 80.0f, -80.0f, 80.0f, 0.1f, 120.0f);
    glm::mat4 lightView = glm::lookAt(lightPos, lookAt, glm::vec3(0.0f, 1.0f, 0.0f));

    return lightProjection * lightView;
}

void initFBO() {
    glGenFramebuffers(1, &shadowMapFBO);
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void drawAllObjects(gps::Shader shader) {
    renderObject(azir, shader, glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.3f, -40.0f)), glm::vec3(0.01f)));
    glm::mat4 sunModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.0f, -43.0f));
    sunModel = glm::rotate(sunModel, glm::radians(sunRotationAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    renderObject(sun_disc, shader, glm::scale(sunModel, glm::vec3(0.03f)));

    renderObject(desert, shader, glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 0.0f)), glm::vec3(100.0f, 20.0f, 100.0f)));
    for (float x = -5.0f; x < 5.0f; x += 1.0f) {
	    for (float z = -33.0f; z < -17.0f; z += 3.0f) {
                glm::mat4 modelMat = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.2f, z));
                renderObject(sand_soldier, shader, glm::scale(modelMat, glm::vec3(0.01f)));
            }
        }

    for (float x = -5.0f; x < 5.0f; x += 1.0f) {
        glm::mat4 modelMat = glm::translate(glm::mat4(1.0f), glm::vec3(x, 0.2f, -14.0f));
        renderObject(ult_soldier, shader, glm::scale(modelMat, glm::vec3(0.01f)));
    }

    glm::mat4 rathalosMat = glm::translate(glm::mat4(1.0f), glm::vec3(-2.5f, 15.0f, 19.0f));
    rathalosMat = glm::rotate(rathalosMat, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    renderObject(rathalos, shader, glm::scale(rathalosMat, glm::vec3(3.0f)));

    glm::mat4 pyramidMat = glm::translate(glm::mat4(1.0f), glm::vec3(10.0f, -5.0f, 15.0f));
    renderObject(pyramid, shader, glm::scale(pyramidMat, glm::vec3(0.5f)));
}

void renderScene() {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//render the scene
	depthMapShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));
	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);

	glCullFace(GL_FRONT);
	drawAllObjects(depthMapShader);
	glCullFace(GL_BACK);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	myBasicShader.useShaderProgram();
	glm::mat4 lightSpaceMatrix = computeLightSpaceTrMatrix();
	glUniformMatrix4fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix"),
                   1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "isNight"), isNight ? 1 : 0);

	//sunDisc positional
	glm::vec3 sunDiscPos = glm::vec3(0.0f, 25.0f, -41.0f);
	glm::vec3 sunDiscColor = glm::vec3(1.0f, 0.8f, 0.5f);

    glm::vec3 firePos = glm::vec3(-2.5f, 15.0f, 19.0f) +
                        glm::vec3(0.0f, 1.0f, -2.5f);
    glm::vec3 fireColor = glm::vec3(1.0f, 0.5f, 0.1f) * fireIntensity;

    // nr of lights
    int numLights = fireAnimation ? 2 : 1;
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "numPointLights"), numLights);

    // sun disc pos
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPositions[0]"),
                 1, glm::value_ptr(sunDiscPos));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColors[0]"),
                 1, glm::value_ptr(sunDiscColor));

    // fire pos
    if (fireAnimation) {
        glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPositions[1]"),
                     1, glm::value_ptr(firePos));
        glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColors[1]"),
                     1, glm::value_ptr(fireColor));
    }


	glUniform1i(fogShowLoc, showFog ? 1 : 0);

	glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity"), 0.02f);
	glm::vec3 currentFogColor = isNight ? glm::vec3(0.15f, 0.10f, 0.05f) : glm::vec3(0.85f, 0.7f, 0.5f);
	glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "fogColor"), 1, glm::value_ptr(currentFogColor));
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap"), 3);

    drawAllObjects(myBasicShader);

    skyboxShader.useShaderProgram();
    GLint tintLoc = glGetUniformLocation(skyboxShader.shaderProgram, "tint");
    glUniform3f(tintLoc, isNight ? 0.2f : 1.0f, isNight ? 0.2f : 0.5f, isNight ? 0.3f : 0.5f);
    glUniform1i(glGetUniformLocation(skyboxShader.shaderProgram, "showFog"), showFog ? 1 : 0);
    glUniform3fv(glGetUniformLocation(skyboxShader.shaderProgram, "fogColor"),
                    1, glm::value_ptr(currentFogColor));
    glUniform1f(glGetUniformLocation(skyboxShader.shaderProgram, "fogDensity"),
                    showFog ? 0.015f : 0.0f);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    mySkyBox.Draw(skyboxShader, view, projection);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    renderRathalosFire();
}

void cleanup() {
    myWindow.Delete();
    //cleanup code for your own data
}

int main(int argc, const char * argv[]) {

    try {
        initOpenGLWindow();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
	initModels();
	initShaders();
	initUniforms();
    setWindowCallbacks();

    initFBO();
    initSkyBox();
    initFireParticles();
	glCheckError();
	// application loop
	while (!glfwWindowShouldClose(myWindow.getWindow())) {
        processMovement();
	    renderScene();

		glfwPollEvents();
		glfwSwapBuffers(myWindow.getWindow());

		glCheckError();
	}

	cleanup();

    return EXIT_SUCCESS;
}

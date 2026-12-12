#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "png++/png.hpp"

#define GLM_FORCE_RADIANS
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"

#include "GLSL.h"
#include "gl_perspective_camera.h"

std::filesystem::path findAssetPath(
    const std::string& filename,
    std::initializer_list<std::filesystem::path> extraPaths = {})
{
    const std::filesystem::path directPath(filename);
    if (std::filesystem::exists(directPath)) {
        return directPath;
    }

    for (const std::filesystem::path& path : extraPaths) {
        if (std::filesystem::exists(path)) {
            return path;
        }
    }

    throw std::runtime_error("Could not find required asset: " + filename);
}

GLuint loadTexture(const std::filesystem::path& filename)
{
    std::cout << "Reading texture map data from file: " << filename.string() << std::endl;
    png::image<png::rgb_pixel> image;
    image.read(filename.string());

    const std::size_t width = image.get_width();
    const std::size_t height = image.get_height();
    if (width == 0 || height == 0) {
        throw std::runtime_error("Texture image is empty: " + filename.string());
    }

    std::vector<unsigned char> texels(width * height * 3);
    std::size_t index = 0;
    for (std::size_t row = 0; row < height; ++row) {
        for (std::size_t column = 0; column < width; ++column) {
            const png::rgb_pixel pixel = image[height - row - 1][column];
            texels[index++] = pixel.red;
            texels[index++] = pixel.green;
            texels[index++] = pixel.blue;
        }
    }

    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8,
        static_cast<GLsizei>(width), static_cast<GLsizei>(height),
        0, GL_RGB, GL_UNSIGNED_BYTE, texels.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    return textureID;
}

int CheckGLErrors(const char *s)
{
    int errCount = 0;
    return errCount;
}

int main(void)
{
    /* Initialize the library */
    if (!glfwInit()) {
        exit (-1);
    }
    // throw std::runtime_error("Error! initialization of glfw failed!");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    /* Create a windowed mode window and its OpenGL context */
    // float aspectRatio = 1.0; // 16.0 / 9.0; // winWidth / (float)winHeight;
    // int winHeight = winWidth / aspectRatio;

    int winWidth = 1000;
    int winHeight = 1000;

    GLperspectiveCamera camera(
    glm::vec3(3.0f, 2.5f, 6.0f),
    glm::vec3(-3.0f, -1.7f, -7.0f),
    0.5,
    0.5,
    winWidth,                     // Width
    winHeight,                    // Height
    0.1f,                         // near plane
    100.0f                        // far plane
);
    
    GLFWwindow* window = glfwCreateWindow(winWidth, winHeight, "GLFW Example", NULL, NULL);
    if (!window) {
        std::cerr << "GLFW did not create a window!" << std::endl;
        
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    GLenum err=glewInit();
    if(err != GLEW_OK) {
        std::cerr <<"GLEW Error! glewInit failed, exiting."<< std::endl;
        exit(EXIT_FAILURE);
    }

    const GLubyte* renderer = glGetString (GL_RENDERER);
    const GLubyte* version = glGetString (GL_VERSION);
    std::cout << "Renderer: " << renderer << std::endl;
    std::cout << "OpenGL version supported: " << version << std::endl;

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(0.2f, 0.25f, 0.3f, 1.0f);

    int fb_width, fb_height;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    glViewport(0, 0, fb_width, fb_height);

    glm::mat4 M_ortho = camera.getProjectionMatrix();

    GLint major_version;
    glGetIntegerv(GL_MAJOR_VERSION, &major_version);
    std::cout << "GL_MAJOR_VERSION: " << major_version << std::endl;

    const std::filesystem::path texturePath = findAssetPath(
        "textureMap.png", {"OpenGL/textureMap.png", "../OpenGL/textureMap.png"});
    const GLuint textureID = loadTexture(texturePath);

    double timeDiff = 0.0, startFrameTime = 0.0, endFrameTime = 0.0;
    

    // Create a vertex buffer for the ground and atlas faces.
    GLuint m_triangleVBO[1];
    glGenBuffers(1, m_triangleVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_triangleVBO[0]);

    // Each vertex stores a position, face normal, and texture coordinate.
    std::vector<float> host_VertexBuffer{
        // ground1
        -4.0f, 0.0f,  3.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         4.0f, 0.0f,  3.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         4.0f, 0.0f, -5.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
        // ground2
        -4.0f, 0.0f,  3.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
         4.0f, 0.0f, -5.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
        -4.0f, 0.0f, -5.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
        // Front square face, mapped to the upper-left atlas quadrant.
        -0.9f, 0.0f, -3.0f, 0.0f, 0.0f, 1.0f, 0.01f, 0.51f,
         0.7f, 0.0f, -3.0f, 0.0f, 0.0f, 1.0f, 0.49f, 0.51f,
         0.7f, 1.6f, -3.0f, 0.0f, 0.0f, 1.0f, 0.49f, 0.99f,
        -0.9f, 0.0f, -3.0f, 0.0f, 0.0f, 1.0f, 0.01f, 0.51f,
         0.7f, 1.6f, -3.0f, 0.0f, 0.0f, 1.0f, 0.49f, 0.99f,
        -0.9f, 1.6f, -3.0f, 0.0f, 0.0f, 1.0f, 0.01f, 0.99f,
        // Perpendicular square face, mapped to the upper-right atlas quadrant.
         0.7f, 0.0f, -3.0f, 1.0f, 0.0f, 0.0f, 0.51f, 0.51f,
         0.7f, 0.0f, -4.6f, 1.0f, 0.0f, 0.0f, 0.99f, 0.51f,
         0.7f, 1.6f, -4.6f, 1.0f, 0.0f, 0.0f, 0.99f, 0.99f,
         0.7f, 0.0f, -3.0f, 1.0f, 0.0f, 0.0f, 0.51f, 0.51f,
         0.7f, 1.6f, -4.6f, 1.0f, 0.0f, 0.0f, 0.99f, 0.99f,
         0.7f, 1.6f, -3.0f, 1.0f, 0.0f, 0.0f, 0.51f, 0.99f
    };

    GLsizeiptr numBytes = static_cast<GLsizeiptr>(host_VertexBuffer.size() * sizeof(float));

    // copy the numBytes from host_VertexBuffer t the GPU and store in                                      
    // the currently bound VBO                                                                              
    glBufferData(GL_ARRAY_BUFFER, numBytes, host_VertexBuffer.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // once copied, we no longer need the data on the host                                                  
    host_VertexBuffer.clear();


    GLuint m_VAO;
    // create a vertex array object that will map the attributes in                                         
    // our vertex buffer to different location attributes for our                                           
    // shaders                                                                                              
    glGenVertexArrays(1, &m_VAO);
    glBindVertexArray(m_VAO);

    // The vertex buffer stores a position, normal, and texture coordinate.
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, m_triangleVBO[0]);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), reinterpret_cast<void*>(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(GLfloat), reinterpret_cast<void*>(6 * sizeof(GLfloat)));
    glBindVertexArray(0);


    GLuint fboID, fboTextureID, fboRBOID;

    // Generate FBO
    glGenFramebuffers(1, &fboID);
    glBindFramebuffer(GL_FRAMEBUFFER, fboID);

    // Create color texture attachment
    glGenTextures(1, &fboTextureID);
    glBindTexture(GL_TEXTURE_2D, fboTextureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fb_width, fb_height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTextureID, 0);

    // Create depth renderbuffer
    glGenRenderbuffers(1, &fboRBOID);
    glBindRenderbuffer(GL_RENDERBUFFER, fboRBOID);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, fb_width, fb_height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, fboRBOID);

    // Check FBO completeness
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Framebuffer is not complete!" << std::endl;
        exit(EXIT_FAILURE);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    constexpr GLsizei shadowMapSize = 2048;
    GLuint shadowFBO, shadowDepthTextureID;
    glGenFramebuffers(1, &shadowFBO);
    glGenTextures(1, &shadowDepthTextureID);
    glBindTexture(GL_TEXTURE_2D, shadowDepthTextureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24,
        shadowMapSize, shadowMapSize, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const GLfloat shadowBorderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, shadowBorderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTexture2D(
        GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepthTextureID, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Shadow framebuffer is not complete!" << std::endl;
        exit(EXIT_FAILURE);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);


    // Create a shader using my GLSLObject class                                                            
    sivelab::GLSLObject shader;
    const std::filesystem::path vertexShaderPath = findAssetPath(
        "vertexShader_withMatrixTransformation.glsl",
        {"Shader/vertexShader_withMatrixTransformation.glsl",
         "OpenGL/Shader/vertexShader_withMatrixTransformation.glsl",
         "../OpenGL/Shader/vertexShader_withMatrixTransformation.glsl"});
    const std::filesystem::path fragmentShaderPath = findAssetPath(
        "fragmentShader_BlinnPhongTexture.glsl",
        {"Shader/fragmentShader_BlinnPhongTexture.glsl",
         "OpenGL/Shader/fragmentShader_BlinnPhongTexture.glsl",
         "../OpenGL/Shader/fragmentShader_BlinnPhongTexture.glsl"});
    shader.addShader(vertexShaderPath.string(), sivelab::GLSLObject::VERTEX_SHADER);
    shader.addShader(fragmentShaderPath.string(), sivelab::GLSLObject::FRAGMENT_SHADER);

    shader.createProgram();

    GLuint projMatrixID, viewMatrixID, modelMatrixID, normalMatrixID;
    GLuint lightPosWorldID, lightPosWorld2ID, diffuseComponentID;
    GLuint specularComponentID, ambientComponentID, cameraPosWorldID, shininessID;
    GLuint diffuseTextureID, useTextureID;
    const GLint lightSpaceMatrixID = shader.createUniform("lightSpaceMatrix");
    const GLint shadowMapID = shader.createUniform("shadowMap");
    const GLint depthOnlyPassID = shader.createUniform("depthOnlyPass");
    projMatrixID = shader.createUniform("projMatrix");
    viewMatrixID = shader.createUniform( "viewMatrix" );
    modelMatrixID = shader.createUniform("modelMatrix");
    normalMatrixID = shader.createUniform("normalMatrix");
    lightPosWorldID = shader.createUniform("lightPosWorld");
    lightPosWorld2ID = shader.createUniform("lightPosWorld2");
    diffuseComponentID = shader.createUniform("diffuseComponent");
    specularComponentID = shader.createUniform("specularComponent");
    ambientComponentID = shader.createUniform("ambientComponent");
    cameraPosWorldID = shader.createUniform("cameraPosWorld");
    shininessID = shader.createUniform("shininess");
    diffuseTextureID = shader.createUniform("diffuseTexture");
    useTextureID = shader.createUniform("useTexture");
    

     // =====================================================================
    // SCREEN-FILLING QUAD: For post-processing pass
    // =====================================================================
    GLuint screenQuadVBO, screenQuadVAO;
    
    // Screen quad vertices: (position xy, texcoord xy)
    std::vector<float> screenQuadVertices = {
        // positions        // texCoords
        -1.0f,  1.0f,        0.0f, 1.0f,  // Top Left (V0)
        -1.0f, -1.0f,        0.0f, 0.0f,  // Bottom Left (V1)
        1.0f,  1.0f,        1.0f, 1.0f,  // Top Right (V2)
        1.0f, -1.0f,        1.0f, 0.0f   // Bottom Right (V3)
    };

    glGenBuffers(1, &screenQuadVBO);
    glBindBuffer(GL_ARRAY_BUFFER, screenQuadVBO);
    glBufferData(GL_ARRAY_BUFFER, screenQuadVertices.size() * sizeof(float), screenQuadVertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    glGenVertexArrays(1, &screenQuadVAO);
    glBindVertexArray(screenQuadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, screenQuadVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const GLvoid *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const GLvoid *)(2 * sizeof(float)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // =====================================================================
    // GAMMA CORRECTION POST-PROCESSING SHADER
    // =====================================================================
    sivelab::GLSLObject gammaShader;
    const std::filesystem::path screenQuadVertexShaderPath = findAssetPath(
        "vertexShader_screenQuad.glsl",
        {"Shader/vertexShader_screenQuad.glsl",
         "OpenGL/Shader/vertexShader_screenQuad.glsl",
         "../OpenGL/Shader/vertexShader_screenQuad.glsl"});
    const std::filesystem::path gammaFragmentShaderPath = findAssetPath(
        "fragmentShader_gammaCorrection.glsl",
        {"Shader/fragmentShader_gammaCorrection.glsl",
         "OpenGL/Shader/fragmentShader_gammaCorrection.glsl",
         "../OpenGL/Shader/fragmentShader_gammaCorrection.glsl"});
    gammaShader.addShader(screenQuadVertexShaderPath.string(), sivelab::GLSLObject::VERTEX_SHADER);
    gammaShader.addShader(gammaFragmentShaderPath.string(), sivelab::GLSLObject::FRAGMENT_SHADER);
    gammaShader.createProgram();

    GLuint gammaTextureID = gammaShader.createUniform("fboTexture");
    GLuint gammaGammaID = gammaShader.createUniform("gamma");

    float gammaValue = 2.2f;  // Standard gamma value
    // modelTransform = glm::translate(modelTransform, glm::vec3(0.0f, 1.0f, 0.0f));

    // const glm::mat4 M_model(1.0f);
    // const glm::mat4 M_normal(1.0f);
    const glm::vec3 lightPosition(5.0f, 8.0f, 6.0f);
    const glm::mat4 lightView = glm::lookAt(
        lightPosition, glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 lightProjection = glm::ortho(
        -10.0f, 10.0f, -10.0f, 10.0f, 1.0f, 30.0f);
    const glm::mat4 lightSpaceMatrix = lightProjection * lightView;
    const auto drawSceneGeometry = [&]() {
        glBindVertexArray(m_VAO);
        glUniform1i(useTextureID, GL_FALSE);
        glUniform3f(diffuseComponentID, 0.6f, 0.6f, 0.6f);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        glUniform1i(useTextureID, GL_TRUE);
        glUniform3f(diffuseComponentID, 1.0f, 1.0f, 1.0f);
        glDrawArrays(GL_TRIANGLES, 6, 12);
        glBindVertexArray(0);
    };

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {
        endFrameTime = glfwGetTime();
        timeDiff = endFrameTime - startFrameTime;
        startFrameTime = glfwGetTime();

        glm::mat4 M_view = camera.getViewMatrix();
        glm::mat4 M_model = glm::mat4(1.0f);
        glm::mat4 M_normal = glm::transpose(glm::inverse(M_model));

        glEnable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
        glViewport(0, 0, shadowMapSize, shadowMapSize);
        glClear(GL_DEPTH_BUFFER_BIT);

        shader.activate();
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE, glm::value_ptr(lightProjection));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, glm::value_ptr(lightView));
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, glm::value_ptr(M_model));
        glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE, glm::value_ptr(M_normal));
        glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        glUniform4f(lightPosWorldID, lightPosition.x, lightPosition.y, lightPosition.z, 1.0f);
        glUniform1i(diffuseTextureID, 0);
        glUniform1i(shadowMapID, 1);
        glUniform1i(depthOnlyPassID, GL_TRUE);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        drawSceneGeometry();
        shader.deactivate();

        glEnable(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, fboID);
        glViewport(0, 0, fb_width, fb_height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        /* Render your objects here */
        
        shader.activate();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glUniform1i(diffuseTextureID, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadowDepthTextureID);
        glUniform1i(shadowMapID, 1);
        glUniform1i(depthOnlyPassID, GL_FALSE);
        
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE, glm::value_ptr( M_ortho  ));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE, glm::value_ptr( M_view  ));
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE, glm::value_ptr(M_model));
        glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE, glm::value_ptr(M_normal));
        glUniformMatrix4fv(lightSpaceMatrixID, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        glUniform4f(lightPosWorldID, lightPosition.x, lightPosition.y, lightPosition.z, 1.0f);
        glUniform4f(lightPosWorld2ID, -6.0f, 5.0f, 2.0f, 1.0f);
        glUniform3f(specularComponentID, 1.0f, 1.0f, 1.0f);
        glUniform3f(ambientComponentID, 0.1f, 0.1f, 0.1f);
        glm::vec3 cameraPosition = camera.getPosition();
        glUniform3f(cameraPosWorldID, cameraPosition.x, cameraPosition.y, cameraPosition.z);
        glUniform1f(shininessID, 32.0f);

        drawSceneGeometry();
        
        shader.deactivate();
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        
        // Swap the front and back buffers
        glBindFramebuffer(GL_FRAMEBUFFER, 0);  // Bind default framebuffer (back buffer)
        glViewport(0, 0, fb_width, fb_height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        
        // Disable depth testing for the post-processing pass to ensure the
        // screen quad renders completely without depth conflicts with the
        // depth buffer from Pass 1 scene rendering
        glDisable(GL_DEPTH_TEST);
        
        gammaShader.activate();

        // Bind FBO color texture to texture unit 0
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, fboTextureID);
        glUniform1i(gammaTextureID, 0);

        // Set gamma value
        glUniform1f(gammaGammaID, gammaValue);

        // Draw screen-filling quad
        glBindVertexArray(screenQuadVAO);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);

        glBindTexture(GL_TEXTURE_2D, 0);

        gammaShader.deactivate();
        
        // Swap the front and back buffers
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();

        float moveRatePerFrame = 0.01;

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            camera.moveForward(moveRatePerFrame);
        }
        else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            camera.moveBackward(moveRatePerFrame);
        }
        else if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            camera.moveLeft(moveRatePerFrame);
        }
        else if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            camera.moveRight(moveRatePerFrame);
        }

        if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) {
            std::cout << "fps: " << 1.0 / timeDiff << std::endl;
        }   

        if (glfwGetKey( window, GLFW_KEY_T ) == GLFW_PRESS) {
            std::cout << "fps: " << 1.0/timeDiff << std::endl;
        }
        if (glfwGetKey( window, GLFW_KEY_ESCAPE ) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, 1);
        }
    }
    glDeleteTextures(1, &textureID);
    glfwTerminate();
    return 0;
}

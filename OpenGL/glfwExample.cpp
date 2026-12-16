#include <cstdlib>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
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
#include "model_obj.h"

struct SceneVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

struct DrawBatch {
    GLint firstVertex;
    GLsizei vertexCount;
    glm::vec3 diffuse;
    bool useTexture;
    GLuint textureID;
};

void appendVertex(
    std::vector<SceneVertex>& vertices,
    const glm::vec3& position,
    const glm::vec3& normal,
    const glm::vec2& texCoord = glm::vec2(0.0f))
{
    vertices.push_back({position, normal, texCoord});
}

void appendFlatTriangle(
    std::vector<SceneVertex>& vertices,
    glm::vec3 a,
    glm::vec3 b,
    glm::vec3 c,
    const glm::vec3& objectCenter,
    const glm::vec2& uvA = glm::vec2(0.0f),
    const glm::vec2& uvB = glm::vec2(0.0f),
    const glm::vec2& uvC = glm::vec2(0.0f))
{
    glm::vec3 normal = glm::normalize(glm::cross(b - a, c - a));
    if (glm::dot(normal, (a + b + c) / 3.0f - objectCenter) < 0.0f) {
        std::swap(b, c);
        normal = -normal;
    }

    appendVertex(vertices, a, normal, uvA);
    appendVertex(vertices, b, normal, uvB);
    appendVertex(vertices, c, normal, uvC);
}

void appendQuad(
    std::vector<SceneVertex>& vertices,
    const glm::vec3& a,
    const glm::vec3& b,
    const glm::vec3& c,
    const glm::vec3& d,
    const glm::vec3& objectCenter)
{
    appendFlatTriangle(vertices, a, b, c, objectCenter);
    appendFlatTriangle(vertices, a, c, d, objectCenter);
}

void appendBox(
    std::vector<SceneVertex>& vertices,
    const glm::vec3& minimum,
    const glm::vec3& maximum)
{
    const glm::vec3 center = (minimum + maximum) * 0.5f;
    const glm::vec3 p000(minimum.x, minimum.y, minimum.z);
    const glm::vec3 p001(minimum.x, minimum.y, maximum.z);
    const glm::vec3 p010(minimum.x, maximum.y, minimum.z);
    const glm::vec3 p011(minimum.x, maximum.y, maximum.z);
    const glm::vec3 p100(maximum.x, minimum.y, minimum.z);
    const glm::vec3 p101(maximum.x, minimum.y, maximum.z);
    const glm::vec3 p110(maximum.x, maximum.y, minimum.z);
    const glm::vec3 p111(maximum.x, maximum.y, maximum.z);

    appendQuad(vertices, p000, p001, p011, p010, center);
    appendQuad(vertices, p100, p110, p111, p101, center);
    appendQuad(vertices, p000, p010, p110, p100, center);
    appendQuad(vertices, p001, p101, p111, p011, center);
    appendQuad(vertices, p010, p011, p111, p110, center);
    appendQuad(vertices, p000, p100, p101, p001, center);
}

void appendCylinder(
    std::vector<SceneVertex>& vertices,
    float bottomY,
    float topY,
    float bottomRadius,
    float topRadius,
    int segments = 48)
{
    constexpr float pi = 3.14159265358979323846f;
    const glm::vec3 center(0.0f, (bottomY + topY) * 0.5f, 0.0f);
    const glm::vec3 bottomCenter(0.0f, bottomY, 0.0f);
    const glm::vec3 topCenter(0.0f, topY, 0.0f);

    for (int segment = 0; segment < segments; ++segment) {
        const float angle0 = 2.0f * pi * static_cast<float>(segment) / segments;
        const float angle1 = 2.0f * pi * static_cast<float>(segment + 1) / segments;
        const glm::vec3 bottom0(
            bottomRadius * std::cos(angle0), bottomY, bottomRadius * std::sin(angle0));
        const glm::vec3 bottom1(
            bottomRadius * std::cos(angle1), bottomY, bottomRadius * std::sin(angle1));
        const glm::vec3 top0(
            topRadius * std::cos(angle0), topY, topRadius * std::sin(angle0));
        const glm::vec3 top1(
            topRadius * std::cos(angle1), topY, topRadius * std::sin(angle1));

        appendQuad(vertices, bottom0, bottom1, top1, top0, center);
        appendFlatTriangle(vertices, topCenter, top0, top1, center);
        appendFlatTriangle(vertices, bottomCenter, bottom1, bottom0, center);
    }
}

void appendSphere(
    std::vector<SceneVertex>& vertices,
    const glm::vec3& center,
    float radius,
    int latitudeSegments = 24,
    int longitudeSegments = 36)
{
    constexpr float pi = 3.14159265358979323846f;
    const auto pointOnSphere = [&](int latitude, int longitude) {
        const float theta = pi * static_cast<float>(latitude) / latitudeSegments;
        const float phi = 2.0f * pi * static_cast<float>(longitude) / longitudeSegments;
        const glm::vec3 normal(
            std::sin(theta) * std::cos(phi),
            std::cos(theta),
            std::sin(theta) * std::sin(phi));
        return std::pair<glm::vec3, glm::vec3>(center + radius * normal, normal);
    };

    for (int latitude = 0; latitude < latitudeSegments; ++latitude) {
        for (int longitude = 0; longitude < longitudeSegments; ++longitude) {
            const auto v00 = pointOnSphere(latitude, longitude);
            const auto v01 = pointOnSphere(latitude, longitude + 1);
            const auto v10 = pointOnSphere(latitude + 1, longitude);
            const auto v11 = pointOnSphere(latitude + 1, longitude + 1);

            appendVertex(vertices, v00.first, v00.second);
            appendVertex(vertices, v01.first, v01.second);
            appendVertex(vertices, v10.first, v10.second);
            appendVertex(vertices, v01.first, v01.second);
            appendVertex(vertices, v11.first, v11.second);
            appendVertex(vertices, v10.first, v10.second);
        }
    }
}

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

float appendOBJModel(const std::filesystem::path &filename,
                     std::vector<SceneVertex> &vertices,
                     std::vector<DrawBatch> &batches,
                     std::vector<GLuint> &modelTextureIDs) {
    ModelOBJ model;
    const std::string modelFilename = filename.string();
    if (!model.import(modelFilename.c_str())) {
        throw std::runtime_error("Could not load OBJ model: " + modelFilename);
    }
    if (model.getNumberOfTriangles() == 0 || model.getNumberOfMeshes() == 0) {
        throw std::runtime_error("OBJ model contains no triangles: " +
                                 modelFilename);
    }
    if (model.getRadius() <= 0.0f) {
        throw std::runtime_error("OBJ model has invalid bounds: " +
                                 modelFilename);
    }

    model.normalize(4.0f, true);
    const float modelBottom = -model.getHeight() * 0.5f;
    const int *indices = model.getIndexBuffer();
    std::unordered_map<std::string, GLuint> textureCache;
    for (int meshIndex = 0; meshIndex < model.getNumberOfMeshes();
         ++meshIndex) {
        const ModelOBJ::Mesh &mesh = model.getMesh(meshIndex);
        if (mesh.pMaterial == nullptr) {
            throw std::runtime_error(
                "OBJ model has a mesh without a material: " + modelFilename);
        }
        const ModelOBJ::Material &material = *mesh.pMaterial;
        GLuint materialTexture = 0;
        if (!material.colorMapFilename.empty()) {
            const std::filesystem::path texturePath =
                std::filesystem::path(model.getPath()) /
                material.colorMapFilename;
            if (texturePath.extension() != ".png") {
                throw std::runtime_error(
                    "OBJ material textures must be PNG files: " +
                    texturePath.string());
            }
            if (!std::filesystem::exists(texturePath)) {
                throw std::runtime_error(
                    "Could not find OBJ material texture: " +
                    texturePath.string());
            }

            const std::string textureKey = texturePath.string();
            const auto cachedTexture = textureCache.find(textureKey);
            if (cachedTexture != textureCache.end()) {
                materialTexture = cachedTexture->second;
            } else {
                materialTexture = loadTexture(texturePath);
                textureCache.emplace(textureKey, materialTexture);
                modelTextureIDs.push_back(materialTexture);
            }
        }

        DrawBatch batch{static_cast<GLint>(vertices.size()), 0,
                        glm::vec3(material.diffuse[0], material.diffuse[1],
                                  material.diffuse[2]),
                        materialTexture != 0, materialTexture};

        const int firstIndex = mesh.startIndex;
        const int endIndex = firstIndex + mesh.triangleCount * 3;
        for (int index = firstIndex; index < endIndex; ++index) {
            const int vertexIndex = indices[index];
            if (vertexIndex < 0 || vertexIndex >= model.getNumberOfVertices()) {
                throw std::runtime_error(
                    "OBJ model contains an invalid vertex index: " +
                    modelFilename);
            }

            const ModelOBJ::Vertex &vertex = model.getVertex(vertexIndex);
            appendVertex(
                vertices,
                glm::vec3(vertex.position[0], vertex.position[1],
                          vertex.position[2]),
                glm::vec3(vertex.normal[0], vertex.normal[1], vertex.normal[2]),
                glm::vec2(vertex.texCoord[0], vertex.texCoord[1]));
        }

        batch.vertexCount =
            static_cast<GLsizei>(vertices.size()) - batch.firstVertex;
        batches.push_back(batch);
    }

    std::cout << "Loaded " << model.getNumberOfTriangles() << " triangles from "
              << modelFilename << std::endl;
    return modelBottom;
}

int CheckGLErrors(const char *s)
{
    int errCount = 0;
    return errCount;
}

int main(int argc, char* argv[])
{
    if (argc > 2) {
        std::cerr << "Usage: glfwExample [model.obj]" << std::endl;
        return EXIT_FAILURE;
    }

    std::filesystem::path modelPath;
    if (argc == 2) {
        modelPath = findAssetPath(argv[1]);
    } else {
        const std::initializer_list<std::filesystem::path> modelPaths = {
            "Magikarp.obj",
            "assets/Magikarp.obj",
            "OpenGL/assets/Magikarp.obj",
            "../OpenGL/assets/Magikarp.obj",
            "../../../OpenGL/assets/Magikarp.obj"};
        for (const std::filesystem::path& path : modelPaths) {
            if (std::filesystem::exists(path)) {
                modelPath = path;
                break;
            }
        }
    }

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

    const glm::vec3 cameraPosition(7.5f, 2.0f, 10.5f);
    GLperspectiveCamera camera(
        cameraPosition,
        glm::vec3(-7.5f, -3.2f, -13.5f),
        1.2,
        0.72,
        winWidth,
        winHeight,
        0.1f,
        100.0f);
    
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
    glClearColor(0.018f, 0.024f, 0.055f, 1.0f);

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
    

    // Build the gallery as material batches so every object participates in
    // both the shadow-depth pass and the lit scene pass.
    GLuint m_triangleVBO[1];
    glGenBuffers(1, m_triangleVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_triangleVBO[0]);

    std::vector<SceneVertex> vertices;
    std::vector<DrawBatch> batches;
    std::vector<GLuint> modelTextureIDs;
    const auto beginBatch = [&](const glm::vec3& diffuse, bool useTexture) {
        batches.push_back({
            static_cast<GLint>(vertices.size()),
            0,
            diffuse,
            useTexture,
            0});
    };
    const auto finishBatch = [&]() {
        batches.back().vertexCount =
            static_cast<GLsizei>(vertices.size()) - batches.back().firstVertex;
    };

    if (!modelPath.empty()) {
        const float modelBottomY =
            appendOBJModel(modelPath, vertices, batches, modelTextureIDs);
        const float deckTopY = modelBottomY + 0.025f;
        const float deckBottomY = deckTopY - 0.28f;
        const float columnBottomY = deckBottomY - 1.55f;
        const float baseBottomY = columnBottomY - 0.42f;
        const float floorY = baseBottomY - 0.025f;

        beginBatch(glm::vec3(0.018f, 0.045f, 0.09f), false);
        appendFlatTriangle(
            vertices,
            glm::vec3(-16.0f, floorY, -16.0f),
            glm::vec3(16.0f, floorY, 16.0f),
            glm::vec3(16.0f, floorY, -16.0f),
            glm::vec3(0.0f, floorY - 1.0f, 0.0f));
        appendFlatTriangle(
            vertices,
            glm::vec3(-16.0f, floorY, -16.0f),
            glm::vec3(-16.0f, floorY, 16.0f),
            glm::vec3(16.0f, floorY, 16.0f),
            glm::vec3(0.0f, floorY - 1.0f, 0.0f));
        finishBatch();

        beginBatch(glm::vec3(0.025f, 0.075f, 0.13f), false);
        const glm::vec3 backdropA(-12.0f, floorY, -7.0f);
        const glm::vec3 backdropB(12.0f, floorY, -7.0f);
        const glm::vec3 backdropC(12.0f, 9.0f, -7.0f);
        const glm::vec3 backdropD(-12.0f, 9.0f, -7.0f);
        appendQuad(
            vertices,
            backdropA,
            backdropB,
            backdropC,
            backdropD,
            glm::vec3(0.0f, 1.0f, -8.0f));
        finishBatch();

        beginBatch(glm::vec3(0.075f, 0.11f, 0.18f), false);
        appendCylinder(vertices, baseBottomY + 0.04f, columnBottomY, 2.15f, 1.55f);
        finishBatch();

        beginBatch(glm::vec3(0.09f, 0.28f, 0.34f), false);
        appendCylinder(vertices, columnBottomY, deckBottomY, 1.35f, 1.55f);
        finishBatch();

        beginBatch(glm::vec3(0.88f, 0.53f, 0.16f), false);
        appendCylinder(vertices, columnBottomY + 0.22f, columnBottomY + 0.34f, 1.48f, 1.48f);
        appendCylinder(vertices, deckBottomY - 0.20f, deckBottomY - 0.08f, 1.58f, 1.58f);
        appendCylinder(vertices, deckBottomY, deckTopY, 2.15f, 1.95f);
        finishBatch();
    } else {
        beginBatch(glm::vec3(0.31f, 0.35f, 0.45f), false);
        appendFlatTriangle(vertices, glm::vec3(-12.0f, 0.0f, 10.0f),
                           glm::vec3(12.0f, 0.0f, -12.0f),
                           glm::vec3(-12.0f, 0.0f, -12.0f),
                           glm::vec3(0.0f, -1.0f, 0.0f));
        appendFlatTriangle(vertices, glm::vec3(-12.0f, 0.0f, 10.0f),
                           glm::vec3(12.0f, 0.0f, 10.0f),
                           glm::vec3(12.0f, 0.0f, -12.0f),
                           glm::vec3(0.0f, -1.0f, 0.0f));
        finishBatch();

        beginBatch(glm::vec3(0.075f, 0.09f, 0.16f), false);
        appendFlatTriangle(vertices, glm::vec3(-12.0f, 0.0f, -9.0f),
                           glm::vec3(12.0f, 0.0f, -9.0f),
                           glm::vec3(12.0f, 8.0f, -9.0f),
                           glm::vec3(0.0f, 4.0f, -9.0f));
        appendFlatTriangle(vertices, glm::vec3(-12.0f, 0.0f, -9.0f),
                           glm::vec3(12.0f, 8.0f, -9.0f),
                           glm::vec3(-12.0f, 8.0f, -9.0f),
                           glm::vec3(0.0f, 4.0f, -9.0f));
        finishBatch();

        beginBatch(glm::vec3(0.17f, 0.20f, 0.30f), false);
        appendBox(vertices, glm::vec3(-1.65f, 0.05f, -4.8f),
                  glm::vec3(1.65f, 0.42f, -1.5f));
        finishBatch();
        beginBatch(glm::vec3(0.16f, 0.19f, 0.29f), false);
        appendBox(vertices, glm::vec3(-4.15f, 0.05f, -4.5f),
                  glm::vec3(-2.2f, 0.72f, -2.55f));
        finishBatch();
        beginBatch(glm::vec3(0.16f, 0.19f, 0.29f), false);
        appendBox(vertices, glm::vec3(2.2f, 0.05f, -4.5f),
                  glm::vec3(4.15f, 0.72f, -2.55f));
        finishBatch();

        beginBatch(glm::vec3(1.0f, 0.48f, 0.09f), false);
        appendSphere(vertices, glm::vec3(0.0f, 1.47f, -3.15f), 1.05f);
        finishBatch();
        beginBatch(glm::vec3(0.92f, 0.06f, 0.16f), false);
        appendSphere(vertices, glm::vec3(-3.15f, 1.47f, -3.55f), 0.75f);
        finishBatch();
        beginBatch(glm::vec3(0.04f, 0.68f, 0.92f), false);
        appendSphere(vertices, glm::vec3(3.15f, 1.47f, -3.55f), 0.75f);
        finishBatch();
        beginBatch(glm::vec3(0.48f, 0.16f, 0.88f), false);
        appendSphere(vertices, glm::vec3(-4.2f, 0.48f, 0.1f), 0.48f);
        finishBatch();

        beginBatch(glm::vec3(0.10f, 0.78f, 0.83f), false);
        const glm::vec3 crystalCenter(-1.55f, 0.9f, -6.05f);
        const glm::vec3 crystalBaseA(-2.25f, 0.0f, -6.7f);
        const glm::vec3 crystalBaseB(-0.85f, 0.0f, -6.7f);
        const glm::vec3 crystalBaseC(-0.85f, 0.0f, -5.4f);
        const glm::vec3 crystalBaseD(-2.25f, 0.0f, -5.4f);
        const glm::vec3 crystalTip(-1.55f, 2.15f, -6.05f);
        appendFlatTriangle(vertices, crystalBaseA, crystalBaseB, crystalTip,
                           crystalCenter);
        appendFlatTriangle(vertices, crystalBaseB, crystalBaseC, crystalTip,
                           crystalCenter);
        appendFlatTriangle(vertices, crystalBaseC, crystalBaseD, crystalTip,
                           crystalCenter);
        appendFlatTriangle(vertices, crystalBaseD, crystalBaseA, crystalTip,
                           crystalCenter);
        finishBatch();

        beginBatch(glm::vec3(0.88f, 0.30f, 0.08f), false);
        const glm::vec3 prismCenter(1.55f, 0.8f, -6.0f);
        const glm::vec3 prismA(0.85f, 0.0f, -6.7f);
        const glm::vec3 prismB(2.25f, 0.0f, -6.7f);
        const glm::vec3 prismC(2.25f, 0.0f, -5.3f);
        const glm::vec3 prismD(0.85f, 0.0f, -5.3f);
        const glm::vec3 prismTip(1.55f, 1.85f, -6.0f);
        appendFlatTriangle(vertices, prismA, prismB, prismTip, prismCenter);
        appendFlatTriangle(vertices, prismB, prismC, prismTip, prismCenter);
        appendFlatTriangle(vertices, prismC, prismD, prismTip, prismCenter);
        appendFlatTriangle(vertices, prismD, prismA, prismTip, prismCenter);
        finishBatch();

        beginBatch(glm::vec3(1.0f), true);
        const glm::vec3 panelA(-0.75f, 0.55f, -8.94f);
        const glm::vec3 panelB(0.75f, 0.55f, -8.94f);
        const glm::vec3 panelC(0.75f, 2.35f, -8.94f);
        const glm::vec3 panelD(-0.75f, 2.35f, -8.94f);
        const glm::vec3 panelCenter(0.0f, 1.45f, -8.94f);
        appendFlatTriangle(vertices, panelA, panelB, panelC, panelCenter,
                           glm::vec2(0.01f, 0.51f), glm::vec2(0.49f, 0.51f),
                           glm::vec2(0.49f, 0.99f));
        appendFlatTriangle(vertices, panelA, panelC, panelD, panelCenter,
                           glm::vec2(0.01f, 0.51f), glm::vec2(0.49f, 0.99f),
                           glm::vec2(0.01f, 0.99f));
        finishBatch();
    }

    GLsizeiptr numBytes =
        static_cast<GLsizeiptr>(vertices.size() * sizeof(SceneVertex));
    glBufferData(GL_ARRAY_BUFFER, numBytes, vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    GLuint m_VAO;
    // create a vertex array object that will map the attributes in                                         
    // our vertex buffer to different location attributes for our                                           
    // shaders                                                                                              
    glGenVertexArrays(1, &m_VAO);
    glBindVertexArray(m_VAO);

    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, m_triangleVBO[0]);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SceneVertex),
        reinterpret_cast<void*>(offsetof(SceneVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SceneVertex),
        reinterpret_cast<void*>(offsetof(SceneVertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(SceneVertex),
        reinterpret_cast<void*>(offsetof(SceneVertex, texCoord)));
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
    const glm::vec3 lightPosition(-4.5f, 8.0f, 3.5f);
    const glm::mat4 lightView = glm::lookAt(
        lightPosition, glm::vec3(0.0f, 0.0f, -2.5f), glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 lightProjection = glm::ortho(
        -11.0f, 11.0f, -11.0f, 11.0f, 0.1f, 40.0f);
    const glm::mat4 lightSpaceMatrix = lightProjection * lightView;
    const auto drawSceneGeometry = [&]() {
        glBindVertexArray(m_VAO);
        for (const DrawBatch &batch : batches) {
            if (batch.useTexture) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, batch.textureID != 0
                                                 ? batch.textureID
                                                 : textureID);
            }
            glUniform1i(useTextureID, batch.useTexture ? GL_TRUE : GL_FALSE);
            glUniform3f(diffuseComponentID, batch.diffuse.r, batch.diffuse.g,
                        batch.diffuse.b);
            glDrawArrays(GL_TRIANGLES, batch.firstVertex, batch.vertexCount);
        }
        glBindVertexArray(0);
    };

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window)) {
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
        glUniform4f(lightPosWorld2ID, 6.0f, 5.0f, -1.5f, 1.0f);
        glUniform3f(specularComponentID, 0.9f, 0.88f, 0.8f);
        glUniform3f(ambientComponentID, 0.12f, 0.12f, 0.16f);
        glm::vec3 cameraPosition = camera.getPosition();
        glUniform3f(cameraPosWorldID, cameraPosition.x, cameraPosition.y, cameraPosition.z);
        glUniform1f(shininessID, 72.0f);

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
    for (GLuint modelTextureID : modelTextureIDs) {
        glDeleteTextures(1, &modelTextureID);
    }
    glDeleteTextures(1, &textureID);
    glfwTerminate();
    return 0;
}

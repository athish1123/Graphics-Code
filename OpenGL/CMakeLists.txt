add_executable (glfwExample
  glfwExample.cpp 
  Icosphere.cpp Icosphere.h
  GLSL.cpp GLSL.h
  Camera/gl_perspective_camera.cpp
  Camera/gl_perspective_camera.h
  Camera/gl_camera.h
)

target_include_directories(glfwExample PRIVATE
  "${CMAKE_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/Camera"
)

target_link_libraries (glfwExample PRIVATE GLEW::GLEW)
target_link_libraries (glfwExample PRIVATE glfw)
target_link_libraries (glfwExample PRIVATE cs4212-util)

if(APPLE)
    target_link_libraries(glfwExample PRIVATE
        "-framework OpenGL"
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
    )
else()
    target_link_libraries(glfwExample PRIVATE OpenGL::GL)
endif()

target_link_libraries (glfwExample PRIVATE PNG::PNG)
target_link_libraries (glfwExample PRIVATE ZLIB::ZLIB)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/textureMap.png")
    message(FATAL_ERROR "Required texture not found: ${CMAKE_CURRENT_SOURCE_DIR}/textureMap.png")
endif()

add_custom_command(TARGET glfwExample POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:glfwExample>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/vertexShader_passthrough.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/vertexShader_passthrough.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/fragmentShader_Lambertion.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/fragmentShader_Lambertion.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/fragmentShader_BlinnPhong.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/fragmentShader_BlinnPhong.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/fragmentShader_Normal.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/fragmentShader_Normal.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/vertexShader_withMatrixTransformation.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/vertexShader_withMatrixTransformation.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/fragmentShader_BlinnPhongTexture.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/fragmentShader_BlinnPhongTexture.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/fragmentShader_gammaCorrection.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/fragmentShader_gammaCorrection.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/Shader/vertexShader_screenQuad.glsl"
        "$<TARGET_FILE_DIR:glfwExample>/vertexShader_screenQuad.glsl"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/textureMap.png"
        "$<TARGET_FILE_DIR:glfwExample>/textureMap.png"
)

set_property(TARGET glfwExample PROPERTY
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:glfwExample>"
)

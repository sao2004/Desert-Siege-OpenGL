cmake_minimum_required(VERSION 3.16)
project(desert_siege)

set(CMAKE_CXX_STANDARD 20)

add_executable(desert_siege main.cpp Mesh.cpp Model3D.cpp Shader.cpp stb_image.cpp tiny_obj_loader.cpp Camera.cpp
        Window.cpp SkyBox.cpp)

set_target_properties(desert_siege PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

target_compile_definitions(desert_siege PRIVATE GLM_ENABLE_EXPERIMENTAL)

target_link_libraries(desert_siege glfw GL GLEW)

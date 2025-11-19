#minimum required version of CMake
cmake_minimum_required(VERSION 3.30)

#Project name and version
project(Lidar_graphics_final VERSION 1.0)

#C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include_directories("C:/Users/emiln/Documents/programming/Include")

#source files
set(SOURCES
    src/main.cpp          # Main application file
    src/Shader.cpp        # Shader class implementation
    src/Camera.cpp	  # Camera class implementation
    src/stb_image.cpp     # file allowing me to work with textures

    "C:/Users/emiln/Documents/programming/src/glad.c"
)

# Find the OpenGL package
find_package(OpenGL REQUIRED)

# Add the executable for the project
add_executable(${PROJECT_NAME} ${SOURCES})

# Link GLFW library manually, program couldn't find it on its own
set(GLFW_LIB_PATH "C:/Users/emiln/Documents/programming/Libs")
target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL "${GLFW_LIB_PATH}/glfw3.lib")

# Copy shaders to the build directory (optional step)
if(EXISTS "${CMAKE_SOURCE_DIR}/shaders")
    file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR})
else()
    message(WARNING "Shaders directory not found. Skipping shader copy.")
endif()

# Show additional information during compilation
set(CMAKE_VERBOSE_MAKEFILE ON)


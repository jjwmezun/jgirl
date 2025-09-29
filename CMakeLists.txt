cmake_minimum_required(VERSION 3.2)

project(JGirl)
set(OpenGL_GL_PREFERENCE "GLVND")
add_executable(JGirl
    src/engine.c
    src/main.c
    src/matrix.c
)
set_property(TARGET JGirl PROPERTY C_STANDARD 23)
target_link_libraries(JGirl m)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(SDL2 REQUIRED)
include_directories(${OPENGL_INCLUDE_DIRS})
find_path(GLEW_INCLUDE_DIR GL/glew.h)
find_path(GLU_INCLUDE_DIR GL/glu.h)
include_directories(${SDL2_INCLUDE_DIRS})
include_directories(include)
target_link_libraries(JGirl ${OPENGL_LIBRARIES})
target_link_libraries(JGirl ${GLEW_LIBRARIES})
target_link_libraries(JGirl SDL2)
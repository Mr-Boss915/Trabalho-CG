cmake_minimum_required(VERSION 3.16)
project(TrabalhoCG CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Tarefas CG")

# Alvo principal: viewer interativo (SDL3). Archive/src/main.cpp e Display.cpp
# sao a versao antiga em GLFW e ficam de fora, como no projeto do Visual Studio.
file(GLOB ARCHIVE_SOURCES "${SRC_DIR}/Archive/src/*.cpp")
list(FILTER ARCHIVE_SOURCES EXCLUDE REGEX "/(main|Display)\\.cpp$")
file(GLOB ROOT_SOURCES "${SRC_DIR}/*.cpp")

add_executable(viewer ${ARCHIVE_SOURCES} ${ROOT_SOURCES})
target_include_directories(viewer PRIVATE "${SRC_DIR}" "${SRC_DIR}/Archive/header")

# SDL3: usa a instalada no sistema; senao baixa e compila junto.
find_package(SDL3 QUIET CONFIG)
if(NOT SDL3_FOUND)
  include(FetchContent)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.20
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(SDL3)
endif()
target_link_libraries(viewer PRIVATE SDL3::SDL3)

# O viewer procura a cena padrao em __FILE__/Archive/scenes e as texturas/.obj
# no diretorio de trabalho: rodar a partir da pasta "Tarefas CG".
set_target_properties(viewer PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  VS_DEBUGGER_WORKING_DIRECTORY "${SRC_DIR}")

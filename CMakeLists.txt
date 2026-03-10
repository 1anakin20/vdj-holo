cmake_minimum_required(VERSION 3.24)
project(virtual_dj_holo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES
        src/main.cpp
        src/VDJHoloPlugin.cpp
        src/NetworkClient.cpp)

if(WIN32)
    list(APPEND SOURCES src/vdj_hololens.def)
endif()

add_library(${PROJECT_NAME} MODULE ${SOURCES})

# For now only compile on windows
if(WIN32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
            _CRT_SECURE_NO_WARNINGS)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out")
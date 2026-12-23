cmake_minimum_required(VERSION 3.24)
project(dtmf LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

include(CTest)

set(DTMF_WARNINGS -Wall -Wextra -Wshadow)

add_library(dtmf STATIC src/decoder.cpp src/encoder.cpp src/wav.cpp)
target_include_directories(dtmf PUBLIC include)
target_compile_options(dtmf PRIVATE ${DTMF_WARNINGS})

add_executable(dtmf-gen src/dtmf-gen.cpp)
target_link_libraries(dtmf-gen PRIVATE dtmf)
target_compile_options(dtmf-gen PRIVATE ${DTMF_WARNINGS})

add_executable(dtmf-decode src/dtmf-decode.cpp)
target_link_libraries(dtmf-decode PRIVATE dtmf)
target_compile_options(dtmf-decode PRIVATE ${DTMF_WARNINGS})

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

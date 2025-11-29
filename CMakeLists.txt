cmake_minimum_required(VERSION 3.20)
project(OFDMTx VERSION 0.1.0 LANGUAGES CXX)

# 1. Enforce Modern C++
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Export compile commands for clangd (helps the language server pick up flags from CMake)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 2. Find Dependencies (FFTW3)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFTW3 REQUIRED fftw3)


# Define Executable
add_executable(OFDM_Tx
    main.cpp
    OFDMTransmitter.cpp
)

# Link Libraries
target_link_libraries(OFDM_Tx PRIVATE ${FFTW3_LIBRARIES})
target_include_directories(OFDM_Tx PRIVATE 
    ${CMAKE_SOURCE_DIR} 
    ${FFTW3_INCLUDE_DIRS}
)

# Compiler Flags (High warnings for safety)
if(MSVC)
    target_compile_options(OFDM_Tx PRIVATE /W4 /EHsc)
else()
    target_compile_options(OFDM_Tx PRIVATE -Wall -Wextra -pedantic)
endif()
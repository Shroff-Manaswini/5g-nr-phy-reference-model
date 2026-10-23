cmake_minimum_required(VERSION 3.16)
project(nr_phy_model VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler flags
if(MSVC)
    add_compile_options(/W4 /O2 /D_USE_MATH_DEFINES)
else()
    add_compile_options(-Wall -Wextra -O2)
endif()

# Core library
add_library(nr_phy_core STATIC
    src/fft.cpp
    src/modulator.cpp
    src/resource_mapper.cpp
    src/ofdm_modulator.cpp
    src/ldpc_encoder.cpp
    src/crc.cpp
)
target_include_directories(nr_phy_core PUBLIC src)
if(MSVC)
    target_compile_definitions(nr_phy_core PUBLIC _USE_MATH_DEFINES)
endif()

# Main executable
add_executable(nr_phy_sim src/main.cpp)
target_link_libraries(nr_phy_sim PRIVATE nr_phy_core)

# DPI-C shared library
add_library(nr_dpi SHARED sv_dpi/dpi_bridge.cpp)
target_link_libraries(nr_dpi PRIVATE nr_phy_core)
target_include_directories(nr_dpi PRIVATE src sv_dpi)

# Unit tests
add_executable(test_fft test/test_fft.cpp)
target_link_libraries(test_fft PRIVATE nr_phy_core)

add_executable(test_modulator test/test_modulator.cpp)
target_link_libraries(test_modulator PRIVATE nr_phy_core)

add_executable(test_ofdm test/test_ofdm.cpp)
target_link_libraries(test_ofdm PRIVATE nr_phy_core)

add_executable(test_ldpc test/test_ldpc.cpp)
target_link_libraries(test_ldpc PRIVATE nr_phy_core)

# CTest
enable_testing()
add_test(NAME FFT_Tests COMMAND test_fft)
add_test(NAME Modulator_Tests COMMAND test_modulator)
add_test(NAME OFDM_Tests COMMAND test_ofdm)
add_test(NAME LDPC_Tests COMMAND test_ldpc)

# SystemC (optional)
find_package(SystemCLanguage QUIET)
if(SystemCLanguage_FOUND)
    add_executable(sc_sim systemc/sc_main.cpp systemc/ofdm_sc_wrapper.cpp)
    target_link_libraries(sc_sim PRIVATE nr_phy_core SystemC::systemc)
    message(STATUS "SystemC found - building sc_sim")
else()
    message(STATUS "SystemC not found - skipping sc_sim")
endif()

# Install
install(TARGETS nr_phy_sim nr_dpi DESTINATION bin)

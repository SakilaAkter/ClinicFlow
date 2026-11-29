cmake_minimum_required(VERSION 3.16)
project(ClinicFlow VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Enable gcov coverage flags" OFF)
if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(--coverage -O0 -g)
    add_link_options(--coverage)
endif()

add_library(clinic_core src/ClinicSystem.cpp)
target_include_directories(clinic_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(clinic_app src/main.cpp)
target_link_libraries(clinic_app PRIVATE clinic_core)

# --- Unit Testing & Mocking (GoogleTest + GoogleMock) ---
include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(clinic_tests tests/test_clinic.cpp)
target_link_libraries(clinic_tests PRIVATE clinic_core GTest::gtest_main GTest::gmock)

include(GoogleTest)
gtest_discover_tests(clinic_tests)
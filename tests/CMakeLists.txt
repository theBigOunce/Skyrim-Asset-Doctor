cmake_minimum_required(VERSION 3.21)
project(AssetDoctorMathTests LANGUAGES CXX)

enable_testing()

add_executable(ray_math_tests ray_math_tests.cpp)
target_compile_features(ray_math_tests PRIVATE cxx_std_20)
add_test(NAME ray_math_tests COMMAND ray_math_tests)

add_executable(terrain_math_tests terrain_math_tests.cpp)
target_compile_features(terrain_math_tests PRIVATE cxx_std_20)
add_test(NAME terrain_math_tests COMMAND terrain_math_tests)

add_executable(terrain_state_tests terrain_state_tests.cpp)
target_compile_features(terrain_state_tests PRIVATE cxx_std_20)
add_test(NAME terrain_state_tests COMMAND terrain_state_tests)

add_executable(terrain_blend_tests terrain_blend_tests.cpp)
target_compile_features(terrain_blend_tests PRIVATE cxx_std_20)
add_test(NAME terrain_blend_tests COMMAND terrain_blend_tests)

if(MSVC)
    target_compile_options(ray_math_tests PRIVATE /UNDEBUG)
    target_compile_options(terrain_math_tests PRIVATE /UNDEBUG)
    target_compile_options(terrain_state_tests PRIVATE /UNDEBUG)
    target_compile_options(terrain_blend_tests PRIVATE /UNDEBUG)
else()
    target_compile_options(ray_math_tests PRIVATE -UNDEBUG)
    target_compile_options(terrain_math_tests PRIVATE -UNDEBUG)
    target_compile_options(terrain_state_tests PRIVATE -UNDEBUG)
    target_compile_options(terrain_blend_tests PRIVATE -UNDEBUG)
endif()

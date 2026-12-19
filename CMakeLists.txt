cmake_minimum_required(VERSION 3.23)
project(gorilla-animation LANGUAGES CXX)

include(FetchContent)
option(GORILLA_ANIMATION_TOOLS "Build the GLB to ozz host tool" "${PROJECT_IS_TOP_LEVEL}")
set(ozz_build_tools ${GORILLA_ANIMATION_TOOLS} CACHE BOOL "" FORCE)
set(ozz_build_gltf ${GORILLA_ANIMATION_TOOLS} CACHE BOOL "" FORCE)
set(ozz_build_fbx OFF CACHE BOOL "" FORCE)
set(ozz_build_samples OFF CACHE BOOL "" FORCE)
set(ozz_build_howtos OFF CACHE BOOL "" FORCE)
set(ozz_build_tests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(ozz
    URL https://codeload.github.com/guillaumeblanc/ozz-animation/tar.gz/6cbdc790123aa4731d82e255df187b3a8a808256
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(ozz)

add_library(gorilla-animation src/animation_player.cpp)
target_compile_features(gorilla-animation PUBLIC cxx_std_20)
target_include_directories(gorilla-animation PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(gorilla-animation PRIVATE ozz_animation)

if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
    set(TEST_TARGET unit-tests)
else()
    set(TEST_TARGET gorilla-animation-unit-tests)
endif()
add_executable(${TEST_TARGET} EXCLUDE_FROM_ALL tests/unit_tests.cpp)
target_link_libraries(${TEST_TARGET} PRIVATE gorilla-animation)

if(TARGET gltf2ozz)
    set(animation_fixture "${CMAKE_CURRENT_BINARY_DIR}/tests/data")
    file(MAKE_DIRECTORY "${animation_fixture}")
    add_custom_command(
        OUTPUT "${animation_fixture}/skeleton.ozz" "${animation_fixture}/idle.ozz" "${animation_fixture}/walk.ozz"
        COMMAND gltf2ozz --file=${CMAKE_CURRENT_SOURCE_DIR}/tests/data/rig.glb
        WORKING_DIRECTORY "${animation_fixture}"
        DEPENDS gltf2ozz tests/data/rig.glb
        VERBATIM
    )
    add_custom_target(cook-animation-fixture DEPENDS
        "${animation_fixture}/skeleton.ozz" "${animation_fixture}/idle.ozz" "${animation_fixture}/walk.ozz")
    add_dependencies(${TEST_TARGET} cook-animation-fixture)
    add_test(NAME animation.blend COMMAND ${TEST_TARGET} blend "${animation_fixture}")
endif()

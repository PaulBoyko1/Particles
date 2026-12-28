cmake_minimum_required(VERSION 3.16)
project(Particles LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.6 CONFIG REQUIRED COMPONENTS graphics window system)

add_library(matrix_core STATIC Matrices.cpp)
target_include_directories(matrix_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_library(particle_core STATIC Particle.cpp)
target_link_libraries(particle_core PUBLIC matrix_core sfml-graphics sfml-window sfml-system)

function(copy_sfml_runtime target)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:sfml-graphics> $<TARGET_FILE:sfml-window> $<TARGET_FILE:sfml-system>
            $<TARGET_FILE_DIR:${target}> VERBATIM)
    endif()
endfunction()

add_executable(program main.cpp Engine.cpp)
target_link_libraries(program PRIVATE particle_core)
copy_sfml_runtime(program)

include(CTest)
if(BUILD_TESTING)
    add_executable(matrix_tests tests/matrix_tests.cpp)
    target_link_libraries(matrix_tests PRIVATE matrix_core)
    add_test(NAME matrix COMMAND matrix_tests)

    add_executable(particle_timestep_tests tests/particle_timestep.cpp)
    target_link_libraries(particle_timestep_tests PRIVATE particle_core)
    copy_sfml_runtime(particle_timestep_tests)
    add_test(NAME particle_timestep COMMAND particle_timestep_tests)

    add_executable(particle_allocation_tests tests/particle_allocation.cpp tests/allocation_counter.cpp)
    target_link_libraries(particle_allocation_tests PRIVATE particle_core)
    copy_sfml_runtime(particle_allocation_tests)
    add_test(NAME particle_allocation COMMAND particle_allocation_tests)

    add_executable(particle_render_tests tests/particle_render.cpp)
    target_link_libraries(particle_render_tests PRIVATE particle_core)
    copy_sfml_runtime(particle_render_tests)
    add_test(NAME particle_render COMMAND particle_render_tests)
    add_test(NAME frame_pacing COMMAND ${CMAKE_COMMAND} -DPROGRAM=$<TARGET_FILE:program>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/frame_pacing.cmake)
    set_tests_properties(particle_render frame_pacing PROPERTIES LABELS graphical)
endif()

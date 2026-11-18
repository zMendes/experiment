cmake_minimum_required(VERSION 3.16)

project(FovDots LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Beam's Windows SDK is MSVC-oriented, so use /MD by default on Windows.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
endif()


# Backend selection: none / pupil / beam
set(EYE_TRACKER "none" CACHE STRING "none;pupil;beam;tobii")
set_property(CACHE EYE_TRACKER PROPERTY STRINGS none pupil beam tobii)

if(EYE_TRACKER STREQUAL "beam" AND NOT WIN32)
    message(FATAL_ERROR "Beam backend requires Windows + MSVC/Visual Studio.")
endif()

# Core sources
set(FOVDOTS_SOURCES
    src/constants.cpp
    src/engine.cpp
    src/fovdots_scene.cpp
    src/foveaflex.cpp
    src/gaze_predictor.cpp
    src/gaze_pipeline.cpp
    src/particle_filter.cpp
    src/main.cpp
    src/model.cpp
    src/saccade_experiment.cpp
    src/pilot_experiment.cpp
    src/freestyle_experiment.cpp
    src/target.cpp
    src/tracking_error_experiment.cpp
    src/text.cpp
    src/utils.cpp
    src/debug_monitor.cpp
    src/replay.cpp
    external/glad.c
    external/stb_image.cpp
)

if(EYE_TRACKER STREQUAL "pupil")
    list(APPEND FOVDOTS_SOURCES src/pupil.cpp)
elseif(EYE_TRACKER STREQUAL "beam")
    list(APPEND FOVDOTS_SOURCES src/beam.cpp)
elseif(EYE_TRACKER STREQUAL "tobii")
    list(APPEND FOVDOTS_SOURCES src/tobii.cpp)
elseif(EYE_TRACKER STREQUAL "gazepoint")
    list(APPEND FOVDOTS_SOURCES src/gazepoint.cpp)
endif()

add_executable(experiment ${FOVDOTS_SOURCES})

target_include_directories(experiment PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/external/include
)

if(MSVC)
    target_compile_definitions(experiment PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _USE_MATH_DEFINES
        _CRT_SECURE_NO_WARNINGS
    )
endif()
# OpenGL and threads are always needed
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

# Helper for bundled/system libraries
function(fovdots_add_imported_library target lib_path include_dir)
    add_library(${target} UNKNOWN IMPORTED)
    set_target_properties(${target} PROPERTIES
        IMPORTED_LOCATION "${lib_path}"
        INTERFACE_INCLUDE_DIRECTORIES "${include_dir}"
    )
endfunction()

# Platform-specific dependency setup
if(WIN32)
    set(THIRD_PARTY_ROOT "${CMAKE_SOURCE_DIR}/external")

    # Bundled Windows libs
    fovdots_add_imported_library(
        glfw::glfw
        "${THIRD_PARTY_ROOT}/lib/glfw3.lib"
        "${THIRD_PARTY_ROOT}/include"
    )

    fovdots_add_imported_library(
        assimp::assimp
        "${THIRD_PARTY_ROOT}/lib/assimp-vc145-mt.lib"
        "${THIRD_PARTY_ROOT}/include"
    )

    fovdots_add_imported_library(
        Freetype::Freetype
        "${THIRD_PARTY_ROOT}/lib/freetype.lib"
        "${THIRD_PARTY_ROOT}/include"
    )

    fovdots_add_imported_library(
        onnxruntime::onnxruntime
        "${THIRD_PARTY_ROOT}/lib/onnxruntime.lib"
        "${THIRD_PARTY_ROOT}/include"
    )

    if(EYE_TRACKER STREQUAL "beam")
        fovdots_add_imported_library(
            beam::client
            "${THIRD_PARTY_ROOT}/lib/beam/beam_eye_tracker_client_MT.lib"
            "${THIRD_PARTY_ROOT}/include"
        )
    endif()

    if(EYE_TRACKER STREQUAL "tobii")
        fovdots_add_imported_library(
            tobii::client
            "${THIRD_PARTY_ROOT}/lib/tobii_gameintegration_x64.lib"
            "${THIRD_PARTY_ROOT}/include"
        )
    endif()

    # Copy DLLs next to the executable after build
    set(FOVDOTS_RUNTIME_DLLS
        "${THIRD_PARTY_ROOT}/bin/glfw3.dll"
        "${THIRD_PARTY_ROOT}/bin/assimp-vc145-mt.dll"
        "${THIRD_PARTY_ROOT}/bin/freetype.dll"
        "${THIRD_PARTY_ROOT}/bin/onnxruntime.dll"

    )

    if(EYE_TRACKER STREQUAL "beam")
        list(APPEND FOVDOTS_RUNTIME_DLLS
            "${THIRD_PARTY_ROOT}/bin/beam_eye_tracker_client_MT.dll"
        )
    endif()

    if(EYE_TRACKER STREQUAL "tobii")
        list(APPEND FOVDOTS_RUNTIME_DLLS
            "${THIRD_PARTY_ROOT}/bin/tobii_gameintegration_x64.dll"

        )
    endif()


else()
    # Linux/system install path: search for regular libs
    find_library(GLFW_LIBRARY NAMES glfw3 glfw REQUIRED)
    find_path(GLFW_INCLUDE_DIR NAMES GLFW/glfw3.h REQUIRED)

    find_library(ASSIMP_LIBRARY NAMES assimp REQUIRED)
    find_path(ASSIMP_INCLUDE_DIR NAMES assimp/Importer.hpp REQUIRED)

    find_library(FREETYPE_LIBRARY NAMES freetype REQUIRED)
    find_path(FREETYPE_INCLUDE_DIR NAMES freetype/freetype.h
        HINTS /usr/include/freetype2 /usr/include /usr/local/include
        REQUIRED
    )

    find_library(ONNXRUNTIME_LIBRARY NAMES onnxruntime REQUIRED)

    fovdots_add_imported_library(glfw::glfw "${GLFW_LIBRARY}" "${GLFW_INCLUDE_DIR}")
    fovdots_add_imported_library(assimp::assimp "${ASSIMP_LIBRARY}" "${ASSIMP_INCLUDE_DIR}")
    fovdots_add_imported_library(Freetype::Freetype "${FREETYPE_LIBRARY}" "${FREETYPE_INCLUDE_DIR}")
    fovdots_add_imported_library(onnxruntime::onnxruntime "${ONNXRUNTIME_LIBRARY}" "${CMAKE_SOURCE_DIR}/external/include")

endif()

target_link_libraries(experiment PRIVATE
    OpenGL::GL
    glfw::glfw
    assimp::assimp
    Freetype::Freetype
    onnxruntime::onnxruntime
    Threads::Threads
)

if(UNIX AND NOT APPLE)
    target_link_libraries(experiment PRIVATE dl pthread)
endif()

# Optional Pupil backend
if(EYE_TRACKER STREQUAL "pupil")
    target_compile_definitions(experiment PRIVATE USE_PUPIL)

    find_path(ZMQ_INCLUDE_DIR
        NAMES zmq.hpp
        HINTS
            /usr/include
            /usr/local/include
            ${CMAKE_SOURCE_DIR}/external/include
        REQUIRED
    )

    find_library(ZMQ_LIBRARY
        NAMES zmq libzmq
        HINTS
            /usr/lib
            /usr/local/lib
        REQUIRED
    )

    find_path(MSGPACK_INCLUDE_DIR
        NAMES msgpack.hpp
        HINTS
            /usr/include
            /usr/local/include
        REQUIRED
    )

    fovdots_add_imported_library(libzmq::libzmq "${ZMQ_LIBRARY}" "${ZMQ_INCLUDE_DIR}")
    target_include_directories(experiment PRIVATE ${MSGPACK_INCLUDE_DIR})
    target_link_libraries(experiment PRIVATE libzmq::libzmq)
endif()

# Optional Beam backend
if(EYE_TRACKER STREQUAL "beam")
    target_compile_definitions(experiment PRIVATE USE_BEAM)

    if(WIN32)
        target_link_libraries(experiment PRIVATE beam::client)
    else()
        find_library(BEAM_LIBRARY
            NAMES beam_eye_tracker_client_MT beam_eye_tracker_client
            HINTS ${CMAKE_SOURCE_DIR}/external/lib/beam
            REQUIRED
        )

        find_path(BEAM_INCLUDE_DIR
            NAMES eyeware/beam_eye_tracker.h
            HINTS ${CMAKE_SOURCE_DIR}/external/include
            REQUIRED
        )

        fovdots_add_imported_library(beam::client "${BEAM_LIBRARY}" "${BEAM_INCLUDE_DIR}")
        target_link_libraries(experiment PRIVATE beam::client)
    endif()
endif()

if(EYE_TRACKER STREQUAL "tobii")
    target_compile_definitions(experiment PRIVATE USE_TOBII)

 if(WIN32)
        target_link_libraries(experiment PRIVATE tobii::client)
    else()
        find_library(TOBII_LIBRARY
            NAMES tobii_eye_tracker_client_MT tobii_eye_tracker_client
            HINTS ${CMAKE_SOURCE_DIR}/external/lib/tobii
            REQUIRED
        )

        find_path(TOBII_INCLUDE_DIR
            NAMES tobii/tobii_gameintegration.h
            HINTS ${CMAKE_SOURCE_DIR}/external/include
            REQUIRED
        )

        fovdots_add_imported_library(tobii::client "${TOBII_LIBRARY}" "${TOBII_INCLUDE_DIR}")
        target_link_libraries(experiment PRIVATE tobii::client)
    endif()
endif()

if(EYE_TRACKER STREQUAL "gazepoint")
    target_compile_definitions(experiment PRIVATE USE_GAZEPOINT)
endif()

add_custom_command(TARGET experiment POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/shaders"
            "$<TARGET_FILE_DIR:experiment>/shaders"
)
add_custom_command(TARGET experiment POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/gaze_models"
            "$<TARGET_FILE_DIR:experiment>/gaze_models"
)
# Copy runtime DLLs on Windows
if(WIN32)
    foreach(dll IN LISTS FOVDOTS_RUNTIME_DLLS)
        add_custom_command(TARGET experiment POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${dll}"
                $<TARGET_FILE_DIR:experiment>
        )
    endforeach()
endif()
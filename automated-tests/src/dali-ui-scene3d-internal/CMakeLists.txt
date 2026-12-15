SET(PKG_NAME "dali-ui-scene3d-internal")

SET(EXEC_NAME "tct-${PKG_NAME}-core")
SET(RPM_NAME "core-${PKG_NAME}-tests")

# Keep the test source declarations at the top so the Windows runner can
# include this file in source-list-only mode without configuring Unix targets.
SET(TC_SOURCES
    utc-Dali-Camera3D-internal.cpp
    utc-Dali-SceneView-internal.cpp
    utc-Dali-ModelComponents-internal.cpp
    utc-Dali-JsonReader-internal.cpp
    utc-Dali-ModelLoader-internal.cpp
    utc-Dali-ModelCacheManager-internal.cpp
)

SET(TC_SOURCE_LIST ${TC_SOURCES})

LIST(APPEND TC_SOURCES
    ../dali-test-suite-utils/mesh-builder.cpp
    ../dali-test-suite-utils/dali-test-suite-utils.cpp
    ../dali-test-suite-utils/test-actor-utils.cpp
    ../dali-test-suite-utils/test-custom-actor.cpp
    ../dali-test-suite-utils/test-harness.cpp
    ../dali-test-suite-utils/test-application.cpp
    ../dali-test-suite-utils/test-gesture-generator.cpp
    ../dali-test-suite-utils/test-gl-abstraction.cpp
    ../dali-test-suite-utils/test-graphics-buffer.cpp
    ../dali-test-suite-utils/test-graphics-command-buffer.cpp
    ../dali-test-suite-utils/test-graphics-controller.cpp
    ../dali-test-suite-utils/test-graphics-framebuffer.cpp
    ../dali-test-suite-utils/test-graphics-pipeline.cpp
    ../dali-test-suite-utils/test-graphics-program.cpp
    ../dali-test-suite-utils/test-graphics-reflection.cpp
    ../dali-test-suite-utils/test-graphics-shader.cpp
    ../dali-test-suite-utils/test-graphics-texture.cpp
    ../dali-test-suite-utils/test-graphics-sampler.cpp
    ../dali-test-suite-utils/test-graphics-sync-impl.cpp
    ../dali-test-suite-utils/test-graphics-sync-object.cpp
    ../dali-test-suite-utils/test-native-image.cpp
    ../dali-test-suite-utils/test-platform-abstraction.cpp
    ../dali-test-suite-utils/test-render-controller.cpp
    ../dali-test-suite-utils/test-render-surface.cpp
    ../dali-test-suite-utils/test-trace-call-stack.cpp
    ../dali-test-suite-utils/test-addon-manager.cpp
    ../dali-test-suite-utils/test-render-surface-if.cpp
    ../dali-test-suite-utils/dali-ui/ui-adaptor.cpp
    ../dali-test-suite-utils/dali-ui/ui-async-task-manager.cpp
    ../dali-test-suite-utils/dali-ui/ui-web-engine.cpp
    ../dali-test-suite-utils/dali-ui/ui-canvas-renderer.cpp
    ../dali-test-suite-utils/dali-ui/ui-clipboard.cpp
    ../dali-test-suite-utils/dali-ui/ui-environment-variable.cpp
    ../dali-test-suite-utils/dali-ui/ui-event-thread-callback.cpp
    ../dali-test-suite-utils/dali-ui/ui-icu.cpp
    ../dali-test-suite-utils/dali-ui/ui-lifecycle-controller.cpp
    ../dali-test-suite-utils/dali-ui/ui-native-image.cpp
    ../dali-test-suite-utils/dali-ui/ui-native-image-queue.cpp
    ../dali-test-suite-utils/dali-ui/ui-native-image-surface.cpp
    ../dali-test-suite-utils/dali-ui/ui-scene-holder.cpp
    ../dali-test-suite-utils/dali-ui/ui-test-application.cpp
    ../dali-test-suite-utils/dali-ui/ui-text-abstraction.cpp
    ../dali-test-suite-utils/dali-ui/ui-texture-upload-manager.cpp
    ../dali-test-suite-utils/dali-ui/ui-timer.cpp
    ../dali-test-suite-utils/dali-ui/ui-trigger-event-factory.cpp
    ../dali-test-suite-utils/dali-ui/ui-vector-animation-renderer.cpp
    ../dali-test-suite-utils/dali-ui/ui-vector-image-renderer.cpp
    ../dali-test-suite-utils/dali-ui/ui-window.cpp
)

IF(DALI_TEST_SOURCE_LIST_ONLY)
    RETURN()
ENDIF()

# This internal UTC target compiles dali-ui-scene3d sources directly so that
# internal classes and functions hidden in the production shared library can be
# tested without conditional symbol-visibility macros.
SET(SCENE3D_ROOT_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../dali-ui-scene3d)
SET(FOUNDATION_ROOT_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../dali-ui-foundation)

# ---------------------------------------------------------
# Shader Generator Configuration
# ---------------------------------------------------------
SET(SHADER_GENERATOR_NAME dali-scene3d-shader-generator-internal)
SET(SHADER_GENERATOR_SOURCES ${FOUNDATION_ROOT_SRC_DIR}/shader-generator/shader-generator.cpp)

ADD_EXECUTABLE(${SHADER_GENERATOR_NAME} ${SHADER_GENERATOR_SOURCES})

SET(SHADER_SOURCE_DIR "${SCENE3D_ROOT_SRC_DIR}/internal/graphics/shaders")
SET(SHADER_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/dali-ui-scene3d/internal/graphics/generated")
SET(BUILT_IN_SHADER_GEN_CPP "${SHADER_GENERATED_DIR}/builtin-shader-gen.cpp")
SET(BUILT_IN_SHADER_EXTERN_H "${CMAKE_CURRENT_BINARY_DIR}/dali-ui-scene3d/internal/graphics/builtin-shader-extern-gen.h")

FILE(MAKE_DIRECTORY ${SHADER_GENERATED_DIR})

FILE(GLOB SHADERS_SRC
    "${SHADER_SOURCE_DIR}/*.vert"
    "${SHADER_SOURCE_DIR}/*.frag"
)

ADD_CUSTOM_COMMAND(
    OUTPUT ${BUILT_IN_SHADER_GEN_CPP} ${BUILT_IN_SHADER_EXTERN_H}
    DEPENDS ${SHADER_GENERATOR_NAME} ${SHADERS_SRC}
    COMMAND ${SHADER_GENERATOR_NAME} ${SHADER_SOURCE_DIR} ${SHADER_GENERATED_DIR}
    COMMENT "Generating built-in shader source for scene3d internal UTC"
)

ADD_CUSTOM_TARGET(generate_scene3d_builtin_shaders_internal
    DEPENDS ${BUILT_IN_SHADER_GEN_CPP} ${BUILT_IN_SHADER_EXTERN_H}
)

FILE(GLOB_RECURSE ALL_LIBRARY_SOURCES "${SCENE3D_ROOT_SRC_DIR}/*.cpp")
SET(LIBRARY_SOURCES "")
FOREACH(SRC ${ALL_LIBRARY_SOURCES})
    IF(NOT SRC MATCHES "/generated/")
        LIST(APPEND LIBRARY_SOURCES ${SRC})
    ENDIF()
ENDFOREACH()

LIST(APPEND LIBRARY_SOURCES ${BUILT_IN_SHADER_GEN_CPP})

PKG_CHECK_MODULES(DALICORE REQUIRED dali3-core)
PKG_CHECK_MODULES(DALIADAPTOR REQUIRED dali3-adaptor)
PKG_CHECK_MODULES(DALIFOUNDATION REQUIRED dali3-ui-foundation)

ADD_COMPILE_OPTIONS(-rdynamic)
ADD_COMPILE_OPTIONS(-O0 -ggdb --coverage -Wall -Werror)
ADD_COMPILE_OPTIONS(${DALICORE_CFLAGS_OTHER})
ADD_COMPILE_OPTIONS(${DALIADAPTOR_CFLAGS_OTHER})
ADD_COMPILE_OPTIONS(${DALIFOUNDATION_CFLAGS_OTHER})

SET(SCENE3D_BUILD_CACHE "${SCENE3D_ROOT_SRC_DIR}/../build/tizen/CMakeCache.txt")
IF(NOT EXISTS "${SCENE3D_BUILD_CACHE}")
    MESSAGE(FATAL_ERROR "dali-ui build cache not found: ${SCENE3D_BUILD_CACHE}")
ENDIF()

FILE(STRINGS "${SCENE3D_BUILD_CACHE}" SCENE3D_BUILD_TYPE_LINE REGEX "^CMAKE_BUILD_TYPE:STRING=")
IF(NOT SCENE3D_BUILD_TYPE_LINE MATCHES "^CMAKE_BUILD_TYPE:STRING=(Debug|Release)$")
    MESSAGE(FATAL_ERROR "Expected Debug or Release CMAKE_BUILD_TYPE in ${SCENE3D_BUILD_CACHE}; found '${SCENE3D_BUILD_TYPE_LINE}'")
ENDIF()

IF(SCENE3D_BUILD_TYPE_LINE STREQUAL "CMAKE_BUILD_TYPE:STRING=Debug")
    ADD_COMPILE_OPTIONS(-DDEBUG_ENABLED)
    MESSAGE(STATUS "dali-ui-scene3d internal UTC: -DDEBUG_ENABLED enabled")
ELSE()
    MESSAGE(STATUS "dali-ui-scene3d internal UTC: -DDEBUG_ENABLED disabled")
ENDIF()

FOREACH(directory ${DALICORE_LIBRARY_DIRS} ${DALIADAPTOR_LIBRARY_DIRS} ${DALIFOUNDATION_LIBRARY_DIRS})
    SET(CMAKE_CXX_LINK_FLAGS "${CMAKE_CXX_LINK_FLAGS} -L${directory}")
ENDFOREACH()
STRING(STRIP "${CMAKE_CXX_LINK_FLAGS}" CMAKE_CXX_LINK_FLAGS)

INCLUDE_DIRECTORIES(
    ${CMAKE_CURRENT_BINARY_DIR}
    ../../../
    .
    ${SCENE3D_ROOT_SRC_DIR}
    ${DALICORE_INCLUDE_DIRS}
    ${DALIADAPTOR_INCLUDE_DIRS}
    ${DALIFOUNDATION_INCLUDE_DIRS}
    ../dali-test-suite-utils
    ../dali-test-suite-utils/dali-ui
)

IF(DEFINED ENV{DALI_DATA_RO_DIR})
    SET(dataReadOnlyDir $ENV{DALI_DATA_RO_DIR})
ELSE()
    SET(dataReadOnlyDir ${CMAKE_INSTALL_PREFIX}/share/dali3)
ENDIF()

ADD_COMPILE_DEFINITIONS(
    DALI_SCENE3D_IMAGE_DIR="${dataReadOnlyDir}/ui/images/scene3d/"
    DALI_UI_SCENE3D_TEST_RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../dali-ui-scene3d/resources"
)

ADD_CUSTOM_COMMAND(
    COMMAND ../../scripts/tcheadgen.sh ${EXEC_NAME}.h ${TC_SOURCE_LIST}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT ${EXEC_NAME}.h
    COMMENT "Generating test tables for ${EXEC_NAME}"
)

ADD_EXECUTABLE(${EXEC_NAME}
    ${EXEC_NAME}.h
    ${EXEC_NAME}.cpp
    ${LIBRARY_SOURCES}
    ${TC_SOURCES}
)

ADD_DEPENDENCIES(${EXEC_NAME} generate_scene3d_builtin_shaders_internal)

TARGET_LINK_LIBRARIES(${EXEC_NAME}
    ${DALIFOUNDATION_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    ${DALICORE_LIBRARIES}
    -lpthread
    -ldl
    --coverage
    -rdynamic
)

INSTALL(PROGRAMS ${EXEC_NAME}
    DESTINATION ${BIN_DIR}/${EXEC_NAME}
)

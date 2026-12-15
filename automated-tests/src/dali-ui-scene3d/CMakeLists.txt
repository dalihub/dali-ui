SET(PKG_NAME "dali-ui-scene3d")
SET(EXEC_NAME "tct-${PKG_NAME}-core")
SET(CAPI_LIB "dali-ui-scene3d")

SET(TC_SOURCES
    utc-Dali-View3D.cpp
    utc-Dali-Camera3D.cpp
    utc-Dali-SceneView.cpp
    utc-Dali-Material3D.cpp
    utc-Dali-ModelPrimitive3D.cpp
    utc-Dali-ModelNode3D.cpp
    utc-Dali-Model3D.cpp
    utc-Dali-EnvironmentMapLoader.cpp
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

ADD_CUSTOM_COMMAND(
    COMMAND ../../scripts/tcheadgen.sh ${EXEC_NAME}.h
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT ${EXEC_NAME}.h
    DEPENDS ${TC_SOURCE_LIST} CMakeLists.txt ../../scripts/tcheadgen.sh ../../scripts/retriever.sh
    COMMENT "Generating test tables for ${EXEC_NAME}"
)

PKG_CHECK_MODULES(${CAPI_LIB} REQUIRED
     dali3-core
     dali3-adaptor
     dali3-ui-scene3d
)

ADD_COMPILE_OPTIONS( -rdynamic )
ADD_COMPILE_OPTIONS( -O0 -ggdb --coverage -Wall -Werror )
ADD_COMPILE_OPTIONS( ${${CAPI_LIB}_CFLAGS_OTHER} )
ADD_DEFINITIONS(-DDALI_UI_SCENE3D_TEST_RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources")

INCLUDE_DIRECTORIES(
  ../../../
  .
  ${${CAPI_LIB}_INCLUDE_DIRS}
  ../dali-test-suite-utils
  ../dali-test-suite-utils/dali-ui
)

ADD_EXECUTABLE(${EXEC_NAME} ${EXEC_NAME}.h ${EXEC_NAME}.cpp ${TC_SOURCES})
TARGET_LINK_LIBRARIES(${EXEC_NAME}
    ${${CAPI_LIB}_LDFLAGS}
    -lpthread -ldl --coverage -rdynamic
)

INSTALL(PROGRAMS ${EXEC_NAME}
    DESTINATION ${BIN_DIR}/${EXEC_NAME}
)

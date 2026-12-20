SET(PKG_NAME "dali-ui-foundation-internal")

SET(EXEC_NAME "tct-${PKG_NAME}-core")
SET(RPM_NAME "core-${PKG_NAME}-tests")

# Keep the test source declarations at the top so the Windows runner can
# include this file in source-list-only mode without configuring Unix targets.
SET(TC_SOURCES
    utc-Dali-TextureManager-internal.cpp
    utc-Dali-TextRenderScaleFallback-internal.cpp
    utc-Dali-AsyncTextLoaderOwnership-internal.cpp
    utc-Dali-ActorTextLanguage-internal.cpp
    utc-Dali-AsyncTextLanguage-internal.cpp
    utc-Dali-BidirectionalSupport-internal.cpp
    utc-Dali-AsyncMarqueeCoordinates-internal.cpp
    utc-Dali-AsyncTextSpanScale-internal.cpp
    utc-Dali-TextFitOverflow-internal.cpp
    utc-Dali-MarqueeLifecycle-internal.cpp
    utc-Dali-InternalCoverage-internal.cpp
    utc-Dali-AnimatedImageReleasePolicy-internal.cpp
    utc-Dali-AnimatedImageView-internal.cpp
    utc-Dali-FocusManager-internal.cpp
    utc-Dali-AsyncImageLoader-internal.cpp
    utc-Dali-ImageCache-internal.cpp
    utc-Dali-FastTrackLoadingTask-internal.cpp
    utc-Dali-ImageUrl-internal.cpp
    utc-Dali-WidgetImageVisual-internal.cpp
    utc-Dali-WidgetView-internal.cpp
    utc-Dali-InteractiveTrait-internal.cpp
    utc-Dali-InteractiveView-internal.cpp
    utc-Dali-SelectableTrait-internal.cpp
    utc-Dali-LayoutDependencyScope-internal.cpp
    utc-Dali-GpuMemoryProfile-internal.cpp
    utc-Dali-GradientTextureCache-internal.cpp
    utc-Dali-GradientFactory-internal.cpp
    utc-Dali-ShaderFactory-internal.cpp
    utc-Dali-VisualFactory-internal.cpp
    utc-Dali-StreamedImageVisual-internal.cpp
    utc-Dali-GradientVisualSemantics-internal.cpp
    utc-Dali-TextAbstractionOwnership-internal.cpp
    utc-Dali-TextGradientBaseline-internal.cpp
    utc-Dali-TextGradientGlyphClassification-internal.cpp
    utc-Dali-MarkupToStyledText-internal.cpp
    utc-Dali-StyledTextApplier-internal.cpp
    utc-Dali-StyledTextController-internal.cpp
    utc-Dali-TextAlignment-internal.cpp
    utc-Dali-TextLayoutDirection-internal.cpp
    utc-Dali-TextEllipsis-internal.cpp
    utc-Dali-TextPlaceholder-internal.cpp
    utc-Dali-TextInputInternals-internal.cpp
    utc-Dali-ReplacementProjection-internal.cpp
    utc-Dali-ImageSpanFontScale-internal.cpp
    utc-Dali-ReplacementEditNormalizer-internal.cpp
    utc-Dali-TextGradientStyle-internal.cpp
    utc-Dali-TextEffectsStyle-internal.cpp
    utc-Dali-TextDecorationScale-internal.cpp
    utc-Dali-TextFontStyle-internal.cpp
    utc-Dali-TextLogicalModel-internal.cpp
    utc-Dali-TextShapingFailure-internal.cpp
    utc-Dali-TextUtilities-internal.cpp
    utc-Dali-TextCursorGeometry-internal.cpp
    utc-Dali-TextDecorator-internal.cpp
    utc-Dali-TextAtlasGradientState-internal.cpp
    utc-Dali-TextGradientShaderComposition-internal.cpp
    utc-Dali-TextGradientTypesetterMask-internal.cpp
    utc-Dali-TextReveal-internal.cpp
    utc-Dali-TextRevealRuntimeBlur-internal.cpp
    utc-Dali-TextGradientPropertyData-internal.cpp
    utc-Dali-TextGradientVisualMaskPlumbing-internal.cpp
    utc-Dali-TextVisualAsyncPublication-internal.cpp
    utc-Dali-WindowsWarningCoverage-internal.cpp
    utc-Dali-ViewAccessibility-internal.cpp
    utc-Dali-ViewBorderlineGradientBinding-internal.cpp
    utc-Dali-ViewDebug-internal.cpp
    utc-Dali-PageScrollView-internal.cpp
    utc-Dali-PropertyBridge-internal.cpp
    utc-Dali-Accessibility-Text-internal.cpp
    utc-Dali-AnchorInteractionData-internal.cpp
    utc-Dali-ImageView-internal.cpp
    utc-Dali-LottieAnimationView-internal.cpp
    utc-Dali-VectorAnimationData-internal.cpp
    utc-Dali-ObjLoader-internal.cpp
    utc-Dali-MeshVisual-internal.cpp
    utc-Dali-TransitionData-internal.cpp
    utc-Dali-NPatchUtilities-internal.cpp
    utc-Dali-ArcWireframeVisual-internal.cpp
    utc-Dali-PrimitiveVisual-internal.cpp
    utc-Dali-BuilderReplacement-internal.cpp
    utc-Dali-JsonParser-internal.cpp
    utc-Dali-ViewFittingMode-internal.cpp
    utc-Dali-ViewNaturalSize-internal.cpp
    utc-Dali-View-order-internal.cpp
    utc-Dali-UiScaleEffectiveScale-internal.cpp
    utc-Dali-LayoutDirectionArrangeCache-internal.cpp
    utc-Dali-ArrangeCacheHit-internal.cpp
    utc-Dali-LayoutInvalidationGeneration-internal.cpp
    utc-Dali-RefObjectOwnership-internal.cpp
)

# These tests load a Unix shared plugin through the real adaptor engine proxy.
IF(WIN32)
    LIST(REMOVE_ITEM TC_SOURCES utc-Dali-WidgetView-internal.cpp)
ENDIF()

SET(TC_SOURCE_LIST ${TC_SOURCES})

LIST(APPEND TC_SOURCES
    replacement-layout-test-adapter.cpp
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
    ../dali-test-suite-utils/dali-ui/ui-environment-variable.cpp
    ../dali-test-suite-utils/dali-ui/ui-event-thread-callback.cpp
    ../dali-test-suite-utils/dali-ui/ui-icu.cpp
    ../dali-test-suite-utils/dali-ui/ui-lifecycle-controller.cpp
    ../dali-test-suite-utils/dali-ui/ui-native-image-queue.cpp
    ../dali-test-suite-utils/dali-ui/ui-native-image-surface.cpp
    ../dali-test-suite-utils/dali-ui/ui-scene-holder.cpp
    ../dali-test-suite-utils/dali-ui/ui-test-application.cpp
    ../dali-test-suite-utils/dali-ui/ui-text-abstraction.cpp
    ../dali-test-suite-utils/dali-ui/ui-texture-upload-manager.cpp
    ../dali-test-suite-utils/dali-ui/ui-timer.cpp
    ../dali-test-suite-utils/dali-ui/ui-vector-animation-renderer.cpp
    ../dali-test-suite-utils/dali-ui/ui-window.cpp
)

IF(DALI_TEST_SOURCE_LIST_ONLY)
    RETURN()
ENDIF()

# This internal UTC target builds dali-ui-foundation sources directly.
# It does not link against libdali3-ui-foundation, because many internal
# symbols are hidden in the production shared library.
SET(FOUNDATION_ROOT_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../dali-ui-foundation)

# ---------------------------------------------------------
# 1. Shader Generator Configuration
# ---------------------------------------------------------
SET(SHADER_GENERATOR_NAME dali-shader-generator-internal)
SET(SHADER_GENERATOR_SOURCES ${FOUNDATION_ROOT_SRC_DIR}/shader-generator/shader-generator.cpp)

ADD_EXECUTABLE(${SHADER_GENERATOR_NAME} ${SHADER_GENERATOR_SOURCES})

SET(SHADER_SOURCE_DIR "${FOUNDATION_ROOT_SRC_DIR}/internal/graphics/shaders")
SET(SHADER_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
SET(BUILT_IN_SHADER_GEN_CPP "${SHADER_GENERATED_DIR}/builtin-shader-gen.cpp")

FILE(MAKE_DIRECTORY ${SHADER_GENERATED_DIR})

FILE(GLOB SHADERS_SRC
    "${SHADER_SOURCE_DIR}/*.vert"
    "${SHADER_SOURCE_DIR}/*.frag"
)

ADD_CUSTOM_COMMAND(
    OUTPUT ${BUILT_IN_SHADER_GEN_CPP}
    DEPENDS ${SHADER_GENERATOR_NAME} ${SHADERS_SRC}
    COMMAND ${SHADER_GENERATOR_NAME} ${SHADER_SOURCE_DIR} ${SHADER_GENERATED_DIR}
    COMMENT "Generating built-in shader source for foundation internal UTC"
)

ADD_CUSTOM_TARGET(generate_builtin_shaders_internal
    DEPENDS ${BUILT_IN_SHADER_GEN_CPP}
)

# ---------------------------------------------------------
# 2. Collect Foundation Library Source Files
# ---------------------------------------------------------
FILE(GLOB_RECURSE ALL_LIBRARY_SOURCES "${FOUNDATION_ROOT_SRC_DIR}/*.cpp")

SET(LIBRARY_SOURCES "")

FOREACH(SRC ${ALL_LIBRARY_SOURCES})
    # Exclude the shader generator itself and any generated shader cpp from
    # the source tree. This internal UTC target uses its own generated shader
    # cpp under the build directory.
    IF(NOT SRC MATCHES "shader-generator.cpp" AND NOT SRC MATCHES "builtin-shader-gen.cpp")
        LIST(APPEND LIBRARY_SOURCES ${SRC})
    ENDIF()
ENDFOREACH()

# Add shader source generated for this internal UTC target.
LIST(APPEND LIBRARY_SOURCES ${BUILT_IN_SHADER_GEN_CPP})

# ---------------------------------------------------------
# 5. Package Dependencies
# ---------------------------------------------------------
PKG_CHECK_MODULES(DALICORE REQUIRED dali3-core)
PKG_CHECK_MODULES(DALIADAPTOR REQUIRED dali3-adaptor)

# ---------------------------------------------------------
# 6. Compiler Options
# ---------------------------------------------------------
ADD_COMPILE_OPTIONS(-rdynamic)
ADD_COMPILE_OPTIONS(-O0 -ggdb --coverage -Wall -Werror)
ADD_COMPILE_OPTIONS(${DALICORE_CFLAGS_OTHER})
ADD_COMPILE_OPTIONS(${DALIADAPTOR_CFLAGS_OTHER})

# This UTC target compiles dali-ui-foundation sources directly, but build.sh does
# not pass CMAKE_BUILD_TYPE to the separate UTC CMake build. Its own build type
# therefore cannot tell us whether the installed dali-ui-foundation (and its
# dali-core dependency) was built with DEBUG_ENABLED. A Release dali-core does
# not provide the Debug::Filter symbols referenced by Debug-enabled sources.
# Read the build type from the dali-ui-foundation build in build/tizen, which is
# the library build used by this workspace, and compile these sources with the
# same DEBUG_ENABLED setting.
SET(FOUNDATION_BUILD_CACHE "${FOUNDATION_ROOT_SRC_DIR}/../build/tizen/CMakeCache.txt")
IF(NOT EXISTS "${FOUNDATION_BUILD_CACHE}")
    MESSAGE(FATAL_ERROR "dali-ui-foundation build cache not found: ${FOUNDATION_BUILD_CACHE}")
ENDIF()

FILE(STRINGS "${FOUNDATION_BUILD_CACHE}" FOUNDATION_BUILD_TYPE_LINE REGEX "^CMAKE_BUILD_TYPE:STRING=")
IF(NOT FOUNDATION_BUILD_TYPE_LINE MATCHES "^CMAKE_BUILD_TYPE:STRING=(Debug|Release)$")
    MESSAGE(FATAL_ERROR "Expected Debug or Release CMAKE_BUILD_TYPE in ${FOUNDATION_BUILD_CACHE}; found '${FOUNDATION_BUILD_TYPE_LINE}'")
ENDIF()

IF(FOUNDATION_BUILD_TYPE_LINE STREQUAL "CMAKE_BUILD_TYPE:STRING=Debug")
    ADD_COMPILE_OPTIONS(-DDEBUG_ENABLED)
    MESSAGE(STATUS "dali-ui-foundation internal UTC: -DDEBUG_ENABLED enabled")
ELSE()
    MESSAGE(STATUS "dali-ui-foundation internal UTC: -DDEBUG_ENABLED disabled")
ENDIF()

# This target compiles the dali-ui-foundation sources itself (see section 2), which
# the production library build does NOT compile with -Werror. Four pre-existing
# name-hiding overloads in the foundation headers therefore turn into errors here and
# nowhere else:
#   internal/visuals/text/text-visual.h      TextVisual::GetVisualObject(Visual::Base)
#                                            hides Visual::Base::GetVisualObject()
#   integration-api/scroll-view-impl.h       ScrollViewImpl::OnWheelEvent(Actor, WheelEvent)
#   integration-api/recycler/recycler-view-impl.h     RecyclerViewImpl::OnWheelEvent(Actor, WheelEvent)
#                                            both hide CustomActorImpl::OnWheelEvent(const WheelEvent&)
#   integration-api/web-view-impl.h          WebViewImpl::OnTouchEvent(Actor, TouchEvent)
#                                            hides CustomActorImpl::OnTouchEvent(const TouchEvent&)
# They are library-header issues, not test-code issues, so the relaxation is scoped to
# the vendored library sources plus the three test cases that pull one of those headers
# in (text-visual.h directly, or label-impl.h which includes it). Every other test case,
# and the whole of the shared test-suite utils, keeps the full -Werror set including
# -Werror=overloaded-virtual.
SET_SOURCE_FILES_PROPERTIES(
    ${LIBRARY_SOURCES}
    utc-Dali-TextVisualAsyncPublication-internal.cpp
    utc-Dali-TextGradientVisualMaskPlumbing-internal.cpp
    utc-Dali-ArrangeCacheHit-internal.cpp
    utc-Dali-LayoutInvalidationGeneration-internal.cpp
    PROPERTIES COMPILE_OPTIONS "-Wno-error=overloaded-virtual")

FOREACH(directory ${DALICORE_LIBRARY_DIRS})
    SET(CMAKE_CXX_LINK_FLAGS "${CMAKE_CXX_LINK_FLAGS} -L${directory}")
ENDFOREACH(directory ${DALICORE_LIBRARY_DIRS})

FOREACH(directory ${DALIADAPTOR_LIBRARY_DIRS})
    SET(CMAKE_CXX_LINK_FLAGS "${CMAKE_CXX_LINK_FLAGS} -L${directory}")
ENDFOREACH(directory ${DALIADAPTOR_LIBRARY_DIRS})

STRING(STRIP "${CMAKE_CXX_LINK_FLAGS}" CMAKE_CXX_LINK_FLAGS)

# ---------------------------------------------------------
# 7. Include Directories
# ---------------------------------------------------------
INCLUDE_DIRECTORIES(
    ../../../
    ${FOUNDATION_ROOT_SRC_DIR}
    ${FOUNDATION_ROOT_SRC_DIR}/third-party
    ${FOUNDATION_ROOT_SRC_DIR}/internal
    ${FOUNDATION_ROOT_SRC_DIR}/integration-api
    ${DALICORE_INCLUDE_DIRS}
    ${DALIADAPTOR_INCLUDE_DIRS}
    ../dali-test-suite-utils
    ../dali-test-suite-utils/dali-ui
)

# ---------------------------------------------------------
# 8. Resource Directory Definitions
#    These definitions are normally provided by the main dali-ui build.
#    This internal UTC target compiles foundation sources directly, so it
#    defines the same resource path macros here.
# ---------------------------------------------------------
IF(DEFINED ENV{DALI_DATA_RO_DIR})
    SET(dataReadOnlyDir $ENV{DALI_DATA_RO_DIR})
ELSE()
    SET(dataReadOnlyDir ${CMAKE_INSTALL_PREFIX}/share/dali3)
ENDIF()

ADD_COMPILE_DEFINITIONS(
    DALI_IMAGE_DIR="${dataReadOnlyDir}/ui/images/"
    DALI_DATA_READ_ONLY_DIR="${dataReadOnlyDir}"
    DALI_SOUND_DIR="${dataReadOnlyDir}/toolkit/sounds/"
    DALI_STYLE_DIR="${dataReadOnlyDir}/toolkit/styles/"
    DALI_STYLE_IMAGE_DIR="${dataReadOnlyDir}/toolkit/styles/images/"
    DALI_UI_FOUNDATION_INTERNAL_TEST_RESOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/resources"
)

ADD_DEFINITIONS(-DADDON_LIBS_PATH=\"${CMAKE_CURRENT_BINARY_DIR}\")

# The test harness may try to read addons.txt. This internal UTC target does
# not build addons, so provide an empty addon list.
FILE(WRITE ${CMAKE_CURRENT_BINARY_DIR}/addons.txt "")

# ---------------------------------------------------------
# 9. Generate Test Table Header
# ---------------------------------------------------------
ADD_CUSTOM_COMMAND(
    COMMAND ../../scripts/tcheadgen.sh ${EXEC_NAME}.h ${TC_SOURCE_LIST}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    OUTPUT ${EXEC_NAME}.h
    COMMENT "Generating test tables for ${EXEC_NAME}"
)

# ---------------------------------------------------------
# 10. Build Internal UTC Executable
# ---------------------------------------------------------
SET(ALL_SOURCES
    ${LIBRARY_SOURCES}
    ${TC_SOURCES}
)

ADD_EXECUTABLE(${EXEC_NAME}
    ${EXEC_NAME}.h
    ${EXEC_NAME}.cpp
    ${ALL_SOURCES}
)

IF(NOT WIN32)
    TARGET_SOURCES(${EXEC_NAME} PRIVATE test-widget-native-image.cpp)
ENDIF()

ADD_DEPENDENCIES(${EXEC_NAME} generate_builtin_shaders_internal)

# Platform-independent provider for WidgetView creation and ownership tests.
ADD_LIBRARY(widget-view-test-plugin SHARED test-widget-engine-plugin.cpp)
TARGET_LINK_LIBRARIES(widget-view-test-plugin ${DALICORE_LDFLAGS} --coverage)
ADD_DEPENDENCIES(${EXEC_NAME} widget-view-test-plugin)
INSTALL(TARGETS widget-view-test-plugin DESTINATION ${BIN_DIR})

TARGET_LINK_LIBRARIES(${EXEC_NAME}
    ${DALICORE_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    -lpthread
    -ldl
    --coverage
    -rdynamic
)

INSTALL(PROGRAMS ${EXEC_NAME}
    DESTINATION ${BIN_DIR}/${EXEC_NAME}
)

# ---------------------------------------------------------
# 11. Manual Unicode Emoji Sweep Tool
#     This is intentionally excluded from the default build/test path.
#     Build explicitly with:
#       cmake --build <build-dir> --target dali-emoji-sequence-sweep
# ---------------------------------------------------------
SET(EMOJI_SEQUENCE_SWEEP_NAME dali-emoji-sequence-sweep)
SET(EMOJI_SEQUENCE_SWEEP_SOURCES
    ${LIBRARY_SOURCES}
    emoji-sequence-sweep-manual.cpp
)

ADD_EXECUTABLE(${EMOJI_SEQUENCE_SWEEP_NAME} EXCLUDE_FROM_ALL
    ${EMOJI_SEQUENCE_SWEEP_SOURCES}
)

ADD_DEPENDENCIES(${EMOJI_SEQUENCE_SWEEP_NAME} generate_builtin_shaders_internal)

TARGET_LINK_LIBRARIES(${EMOJI_SEQUENCE_SWEEP_NAME}
    ${DALICORE_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    -lpthread
    -ldl
    --coverage
    -rdynamic
)

# ---------------------------------------------------------
# 12. Manual Unicode Emoji Visual Viewer
#     This is intentionally excluded from the default build/test path.
#     Build explicitly with:
#       cmake --build <build-dir> --target dali-emoji-sequence-visual
# ---------------------------------------------------------
SET(EMOJI_SEQUENCE_VISUAL_NAME dali-emoji-sequence-visual)
SET(EMOJI_SEQUENCE_VISUAL_SOURCES
    ${LIBRARY_SOURCES}
    emoji-sequence-visual-manual.cpp
)

ADD_EXECUTABLE(${EMOJI_SEQUENCE_VISUAL_NAME} EXCLUDE_FROM_ALL
    ${EMOJI_SEQUENCE_VISUAL_SOURCES}
)

ADD_DEPENDENCIES(${EMOJI_SEQUENCE_VISUAL_NAME} generate_builtin_shaders_internal)

TARGET_LINK_LIBRARIES(${EMOJI_SEQUENCE_VISUAL_NAME}
    ${DALICORE_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    -lpthread
    -ldl
    --coverage
    -rdynamic
)

# ---------------------------------------------------------
# 13. Manual Unicode Emoji Label Performance Tool
#     This is intentionally excluded from the default build/test path.
#     Build explicitly with:
#       cmake --build <build-dir> --target dali-emoji-label-perf
# ---------------------------------------------------------
SET(EMOJI_LABEL_PERF_NAME dali-emoji-label-perf)
SET(EMOJI_LABEL_PERF_SOURCES
    ${LIBRARY_SOURCES}
    emoji-label-perf-manual.cpp
)

ADD_EXECUTABLE(${EMOJI_LABEL_PERF_NAME} EXCLUDE_FROM_ALL
    ${EMOJI_LABEL_PERF_SOURCES}
)

ADD_DEPENDENCIES(${EMOJI_LABEL_PERF_NAME} generate_builtin_shaders_internal)

TARGET_LINK_LIBRARIES(${EMOJI_LABEL_PERF_NAME}
    ${DALICORE_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    -lpthread
    -ldl
    --coverage
    -rdynamic
)

# ---------------------------------------------------------
# 14. Replacement real text-abstraction diagnostic
#     The normal UTC executable intentionally interposes lightweight text
#     abstraction fakes. This separate target omits that harness so Hebrew,
#     bidi reorder and END ellipsis exercise the production Adaptor services.
#     Build with the regular UTC targets so these production paths are measured
#     by both CI and local combined coverage.
# ---------------------------------------------------------
SET(REPLACEMENT_REAL_LAYOUT_NAME dali-replacement-real-layout-diagnostic)

ADD_EXECUTABLE(${REPLACEMENT_REAL_LAYOUT_NAME}
    ${LIBRARY_SOURCES}
    replacement-layout-test-adapter.cpp
    replacement-real-layout-diagnostic.cpp
)

ADD_DEPENDENCIES(${REPLACEMENT_REAL_LAYOUT_NAME} generate_builtin_shaders_internal)

TARGET_LINK_LIBRARIES(${REPLACEMENT_REAL_LAYOUT_NAME}
    ${DALICORE_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    -lpthread
    -ldl
    --coverage
    -rdynamic
)

# ---------------------------------------------------------
# 15. Ordinary ellipsis performance tool
#     This target links the installed production library and is intentionally
#     excluded from the normal UTC build.
# ---------------------------------------------------------
SET(ORDINARY_ELLIPSIS_PERF_NAME dali-ordinary-ellipsis-perf)

ADD_EXECUTABLE(${ORDINARY_ELLIPSIS_PERF_NAME} EXCLUDE_FROM_ALL
    ordinary-ellipsis-perf-manual.cpp
)

TARGET_LINK_LIBRARIES(${ORDINARY_ELLIPSIS_PERF_NAME}
    dali3-ui-foundation
    ${DALICORE_LIBRARIES}
    ${DALIADAPTOR_LIBRARIES}
    -lpthread
    -ldl
    --coverage
)

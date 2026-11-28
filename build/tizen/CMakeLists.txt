CMAKE_MINIMUM_REQUIRED(VERSION 3.8.2)
CMAKE_POLICY(SET CMP0012 NEW) # Prevent dereferencing of OFF/ON as variables
IF(POLICY CMP0177)
  CMAKE_POLICY(SET CMP0177 NEW) # install() DESTINATION paths are normalized.
ENDIF()

# API major version (Not DALi release version). It names the libraries, the
# pkg-config files and the CMake packages (dali<major>-ui-foundation,
# dali<major>-ui-components), selects dali<major>-core and dali<major>-adaptor,
# and fixes the install layout (same rule as dali-core): include/dali<major>,
# share/dali<major>, dali<major>-<tool>, the gettext catalog, and the widget
# viewer's data directory. The 2.x names are available as links through
# DALI_LEGACY_ALIASES (see dali-legacy-aliases.cmake).
SET(DALI_API_MAJOR 3)
SET(name "dali${DALI_API_MAJOR}-ui")
SET(core_name "dali${DALI_API_MAJOR}-core")
SET(adaptor_name "dali${DALI_API_MAJOR}-adaptor")
PROJECT(${name})
SET(DALI_INCLUDE_SUBDIR "dali${DALI_API_MAJOR}")
SET(DALI_EXPORT_INCLUDE_DIR "include/${DALI_INCLUDE_SUBDIR}")
SET(DALI_TOOL_PREFIX "dali${DALI_API_MAJOR}-")
SET(DALI_DATA_DIR_NAME "dali${DALI_API_MAJOR}")
SET(DALI_WIDGET_VIEWER_NAME "dali${DALI_API_MAJOR}-widget-viewer")
INCLUDE(${CMAKE_CURRENT_SOURCE_DIR}/dali-legacy-aliases.cmake)

SET(CMAKE_C_STANDARD 99)
SET(CMAKE_CXX_STANDARD 17)
SET(GCC_COMPILER_VERSION_REQUIRED "6")

# API VERSION (Not DALi release version)
SET(DALI_UI_VERSION_MAJOR ${DALI_API_MAJOR})
SET(DALI_UI_VERSION_MINOR 0)
SET(DALI_UI_VERSION_PATCH 0)
SET(DALI_UI_VERSION ${DALI_UI_VERSION_MAJOR}.${DALI_UI_VERSION_MINOR}.${DALI_UI_VERSION_PATCH})

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS GCC_COMPILER_VERSION_REQUIRED)
    message(FATAL_ERROR "The GCC required compiler version is " ${GCC_COMPILER_VERSION_REQUIRED})
  endif()
endif()

# From root/build/tizen, get back to root
SET(ROOT_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../)

# Make sure the path is absolute
GET_FILENAME_COMPONENT(ROOT_SRC_DIR ${ROOT_SRC_DIR} ABSOLUTE)

# Register clang hook
if(NOT GBS_BUILD AND UNIX)
    set(HOOK_SOURCE "${ROOT_SRC_DIR}/scripts/pre-commit")
    set(HOOK_DEST "${ROOT_SRC_DIR}/.git/hooks/pre-commit")

    if(EXISTS "${ROOT_SRC_DIR}/.git" AND EXISTS "${HOOK_SOURCE}")
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy ${HOOK_SOURCE} ${HOOK_DEST})
        execute_process(COMMAND chmod +x ${HOOK_DEST})
        message(STATUS "Git pre-commit hook registered automatically.")
    endif()
endif()

# Define options to CMake
IF(WIN32)
  SET(ENABLE_PKG_CONFIGURE_DEFAULT OFF)
  SET(INSTALL_CMAKE_MODULES_DEFAULT ON)
  SET(ENABLE_VECTOR_BASED_TEXT_RENDERING_DEFAULT OFF)
ELSE()
  SET(ENABLE_PKG_CONFIGURE_DEFAULT ON)
  SET(INSTALL_CMAKE_MODULES_DEFAULT OFF)
  SET(ENABLE_VECTOR_BASED_TEXT_RENDERING_DEFAULT ON)
ENDIF()

OPTION(USE_DEFAULT_RESOURCE_DIR  "Whether to use the default resource folders." ON)
OPTION(ENABLE_EXPORTALL          "Enable Export all symbols" OFF)
OPTION(ENABLE_DEBUG              "Enable Debug" OFF)
OPTION(ENABLE_TRACE              "Enable Trace" OFF)
OPTION(ENABLE_COVERAGE           "Coverage" OFF)
OPTION(ENABLE_PKG_CONFIGURE      "Use pkgconfig" ${ENABLE_PKG_CONFIGURE_DEFAULT})
OPTION(ENABLE_VECTOR_BASED_TEXT_RENDERING "Enable vector based text rendering" ${ENABLE_VECTOR_BASED_TEXT_RENDERING_DEFAULT})
OPTION(ENABLE_SCENE3D            "Build UI Scene3D" ON)
OPTION(INSTALL_CMAKE_MODULES     "Install CMake package configuration files" ${INSTALL_CMAKE_MODULES_DEFAULT})
OPTION(GBS_BUILD                 "Whether it is for GBS build" OFF)

IF(WIN32)
  IF(ENABLE_PKG_CONFIGURE)
    MESSAGE(FATAL_ERROR "pkg-config is not supported by the Windows build; use the installed CMake packages")
  ENDIF()
  IF(ENABLE_VECTOR_BASED_TEXT_RENDERING)
    MESSAGE(FATAL_ERROR "ENABLE_VECTOR_BASED_TEXT_RENDERING is not supported by the Windows backend")
  ENDIF()

  FIND_PACKAGE(${core_name} CONFIG REQUIRED)
  FIND_PACKAGE(${adaptor_name} CONFIG REQUIRED)

  SET(DALI_UI_PLATFORM_LIBRARIES
    ${core_name}::${core_name}
    ${adaptor_name}::${adaptor_name}
  )
ELSEIF(ENABLE_PKG_CONFIGURE)
  FIND_PACKAGE( PkgConfig REQUIRED )
  PKG_CHECK_MODULES(DALICORE REQUIRED ${core_name})
  PKG_CHECK_MODULES(DALIADAPTOR REQUIRED ${adaptor_name})
  SET(DALI_UI_PLATFORM_LIBRARIES
    ${DALICORE_LDFLAGS}
    ${DALIADAPTOR_LDFLAGS}
  )
ELSE()
  FIND_PACKAGE(${core_name} CONFIG REQUIRED)
  FIND_PACKAGE(${adaptor_name} CONFIG REQUIRED)
  SET(DALI_UI_PLATFORM_LIBRARIES
    ${core_name}::${core_name}
    ${adaptor_name}::${adaptor_name}
  )
ENDIF()

# The Windows backend uses the native libintl supplied by
# windows-dependencies. Keep it mandatory so configuration fails clearly
# instead of silently disabling localization at runtime.
IF(WIN32)
  FIND_PACKAGE(Intl REQUIRED)
  IF(NOT Intl_LIBRARY)
    MESSAGE(FATAL_ERROR
      "Windows localization requires the libintl import library. "
      "Run the windows-dependencies vcpkg setup before building dali-ui."
    )
  ENDIF()
  ADD_COMPILE_DEFINITIONS(DALI_UI_HAS_GETTEXT)
  SET(DALI_UI_GETTEXT_INCLUDE_DIRS ${Intl_INCLUDE_DIRS})
  SET(DALI_UI_GETTEXT_LIBRARIES ${Intl_LIBRARIES})
ENDIF()

SET( VCPKG_INCLUDE_DIR "${_VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include")

# Deployment folder should come from spec file or command line:
SET( PREFIX ${CMAKE_INSTALL_PREFIX})
SET( EXEC_PREFIX ${CMAKE_INSTALL_PREFIX})

# The data directories come from -D (cached, so a re-run of cmake inside the
# build directory keeps them even if the environment changed since) or,
# failing that, from the environment.
IF( NOT DALI_DATA_RW_DIR AND DEFINED ENV{DALI_DATA_RW_DIR} )
  SET( DALI_DATA_RW_DIR $ENV{DALI_DATA_RW_DIR} )
ENDIF()
IF( DALI_DATA_RW_DIR )
  SET( dataReadWriteDir ${DALI_DATA_RW_DIR} )
ELSE()
  SET( dataReadWriteDir ${CMAKE_INSTALL_PREFIX}/share/${DALI_DATA_DIR_NAME}/ )
ENDIF()

IF( NOT DALI_DATA_RO_DIR AND DEFINED ENV{DALI_DATA_RO_DIR} )
  SET( DALI_DATA_RO_DIR $ENV{DALI_DATA_RO_DIR} )
ENDIF()
IF( DALI_DATA_RO_DIR )
  SET( dataReadOnlyDir ${DALI_DATA_RO_DIR} )
ELSE()
  SET( dataReadOnlyDir ${CMAKE_INSTALL_PREFIX}/share/${DALI_DATA_DIR_NAME}/ )
ENDIF()

IF( DEFINED ENV{DALI_DATA_RO_INSTALL_DIR} )
  SET( dataReadOnlyInstallDir $ENV{DALI_DATA_RO_INSTALL_DIR} )
ELSE()
  SET( dataReadOnlyInstallDir ${dataReadOnlyDir} )
ENDIF()

# On Windows the resource dir (e.g. from DALI_DATA_RO_DIR) may contain backslashes.
# Baked into the string literals below, the compiler would interpret them as escape
# sequences (e.g. "\d", "\s") and strip them, corrupting the path. Normalize to '/'.
# Also prevents CMake CMP0010 warnings in generated cmake_install.cmake scripts.
# No-op on Linux/Tizen paths, which contain no backslashes.
STRING( REPLACE "\\" "/" dataReadOnlyDir "${dataReadOnlyDir}" )
STRING( REPLACE "\\" "/" dataReadOnlyInstallDir "${dataReadOnlyInstallDir}" )

# Default widget catalogs belong to the widget viewer's resources package,
# whose data directory carries the API major as well (see widget-viewer-dali).
SET(WIDGET_VIEWER_LOCALE_DIR "${CMAKE_INSTALL_PREFIX}/share/${DALI_WIDGET_VIEWER_NAME}/locale" CACHE PATH "Widget viewer translation catalog directory")
FILE(TO_CMAKE_PATH "${WIDGET_VIEWER_LOCALE_DIR}" WIDGET_VIEWER_LOCALE_DIR_NORMALIZED)

IF( USE_DEFAULT_RESOURCE_DIR )
  ADD_COMPILE_DEFINITIONS( DALI_IMAGE_DIR="${dataReadOnlyDir}/ui/images/" )
  ADD_COMPILE_DEFINITIONS( DALI_DATA_READ_ONLY_DIR="${dataReadOnlyDir}" )
  # Share resources with toolkit
  ADD_COMPILE_DEFINITIONS( DALI_SOUND_DIR="${dataReadOnlyDir}/toolkit/sounds/" )
  ADD_COMPILE_DEFINITIONS( DALI_STYLE_DIR="${dataReadOnlyDir}/toolkit/styles/" )
  ADD_COMPILE_DEFINITIONS( DALI_STYLE_IMAGE_DIR="${dataReadOnlyDir}/toolkit/styles/images/" )
ELSE()
  ADD_COMPILE_DEFINITIONS( DALI_IMAGE_DIR=0 DALI_SOUND_DIR=0 DALI_STYLE_DIR=0 DALI_STYLE_IMAGE_DIR=0 DALI_DATA_READ_ONLY_DIR=0 )
ENDIF()

IF(ENABLE_VECTOR_BASED_TEXT_RENDERING)
  ADD_COMPILE_DEFINITIONS(ENABLE_VECTOR_BASED_TEXT_RENDERING)
ENDIF()

# Set up compiler definitions
IF(CMAKE_BUILD_TYPE MATCHES Debug)
  SET( ENABLE_DEBUG ON )
ENDIF()

IF( ENABLE_DEBUG )
  MESSAGE( STATUS "CMAKE_BUILD_TYPE: " Debug )
  ADD_COMPILE_DEFINITIONS(DEBUG_ENABLED)
  SET( ENABLE_EXPORTALL ON )
ELSE()
  MESSAGE( STATUS "CMAKE_BUILD_TYPE: " Release )
ENDIF()

IF(WIN32)
  ADD_COMPILE_DEFINITIONS(WIN32_LEAN_AND_MEAN NOMINMAX)
ELSE()
  ADD_COMPILE_DEFINITIONS(PIC STDC_HEADERS)
ENDIF()

IF("${ARCH}" STREQUAL "arm")
  ADD_COMPILE_DEFINITIONS(TARGET)
ENDIF("${ARCH}" STREQUAL "arm")

IF(NOT WIN32 AND NOT ENABLE_EXPORTALL)
  ADD_COMPILE_DEFINITIONS(HIDE_DALI_INTERNALS)
ENDIF()

IF( ENABLE_TRACE )
  ADD_COMPILE_DEFINITIONS(TRACE_ENABLED)
ENDIF()

# Remove below when thorvg is ready
ADD_COMPILE_DEFINITIONS(NO_THORVG)


# Set up the include dir
SET( INCLUDE_DIR $ENV{includedir} )
IF( NOT INCLUDE_DIR )
  SET( INCLUDE_DIR ${CMAKE_INSTALL_INCLUDEDIR} )
ENDIF()
IF( NOT INCLUDE_DIR )
  SET( INCLUDE_DIR ${PREFIX}/include )
ENDIF()
SET( INCLUDE_DIR ${INCLUDE_DIR}/${DALI_INCLUDE_SUBDIR} )

# Set up the lib dir
SET( LIB_DIR $ENV{libdir} )
IF( NOT LIB_DIR )
  SET( LIB_DIR ${CMAKE_INSTALL_LIBDIR} )
ENDIF()
IF( NOT LIB_DIR )
  SET( LIB_DIR ${PREFIX}/lib )
ENDIF()

# Set up the bin dir
SET( BIN_DIR $ENV{bindir} )
IF( NOT BIN_DIR )
  SET( BIN_DIR ${CMAKE_INSTALL_BINDIR} )
ENDIF()
IF( NOT BIN_DIR )
  SET( BIN_DIR ${PREFIX}/bin )
ENDIF()

INCLUDE(CheckCXXCompilerFlag)

# Set up compiler flags and warnings
IF(MSVC)
  # Use /Z7 (debug info embedded in .obj) instead of /Zi (shared .pdb) to avoid
  # fatal error C1090: PDB API call failed during parallel compilation.
  # Replace /Zi in CMake's default debug flags to avoid D9025 warning.
  STRING(REPLACE "/Zi" "/Z7" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
  STRING(REPLACE "/Zi" "/Z7" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
  ADD_COMPILE_OPTIONS(/W3 /WX /vmg /wd4251 /wd4275 /utf-8)
  ADD_COMPILE_DEFINITIONS(__restrict__=__restrict)
ELSE()
  ADD_COMPILE_OPTIONS(-Wno-ignored-qualifiers)
  ADD_COMPILE_OPTIONS(-Wall -Wno-unused-parameter -Wno-float-equal)

  CHECK_CXX_COMPILER_FLAG(-Wno-dangling-reference HAVE_NO_DANGLING_REFERENCE)
  IF(HAVE_NO_DANGLING_REFERENCE)
    ADD_COMPILE_OPTIONS($<$<COMPILE_LANGUAGE:CXX>:-Wno-dangling-reference>)
  ENDIF()

  CHECK_CXX_COMPILER_FLAG(-Wno-class-memaccess HAVE_NO_CLASS_MEMACCESS)
  IF(HAVE_NO_CLASS_MEMACCESS)
    ADD_COMPILE_OPTIONS($<$<COMPILE_LANGUAGE:CXX>:-Wno-class-memaccess>)
  ENDIF()

  CHECK_CXX_COMPILER_FLAG(-Wno-enum-compare-switch HAVE_NO_ENUM_COMPARE_SWITCH)
  IF(HAVE_NO_ENUM_COMPARE_SWITCH)
    ADD_COMPILE_OPTIONS($<$<COMPILE_LANGUAGE:CXX>:-Wno-enum-compare-switch>)
  ENDIF()

  # Apply the warning policy used by the packaging build to local builds.
  ADD_COMPILE_OPTIONS(
    -Werror
    -Wcast-align
    -Wshadow
    -Wcast-function-type
    -Wmissing-field-initializers
    -Wshift-negative-value
    $<$<COMPILE_LANGUAGE:C>:-Woverride-init>
    $<$<COMPILE_LANGUAGE:C>:-Wsign-compare>
    $<$<COMPILE_LANGUAGE:CXX>:-Wnon-virtual-dtor>
    $<$<COMPILE_LANGUAGE:CXX>:-Wdeprecated-copy>
    $<$<COMPILE_LANGUAGE:CXX>:-Wno-narrowing>
  )
  IF(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    ADD_COMPILE_OPTIONS($<$<COMPILE_LANGUAGE:C>:-Wclobbered> $<$<COMPILE_LANGUAGE:C>:-Wold-style-declaration>)
  ENDIF()
  IF(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    ADD_COMPILE_OPTIONS($<$<COMPILE_LANGUAGE:CXX>:-Wclobbered>)
  ENDIF()
ENDIF()

IF( ENABLE_COVERAGE OR "$ENV{CXXFLAGS}" MATCHES --coverage OR "${CMAKE_CXX_FLAGS}" MATCHES --coverage )
  ADD_COMPILE_OPTIONS( --coverage )
  SET(ENABLE_COVERAGE ON)
  SET(COVERAGE --coverage)
ENDIF()
IF(NOT WIN32 AND NOT ENABLE_EXPORTALL)
  ADD_COMPILE_OPTIONS( "-fvisibility=hidden" )
ENDIF()

SET(DALI_UI_INSTALL_BIN_DIR ${BIN_DIR})
SET(DALI_UI_INSTALL_LIB_DIR ${LIB_DIR})

# Include animation autogen script
IF (NOT GBS_BUILD)
  INCLUDE(${ROOT_SRC_DIR}/scripts/autogen/autogen_anim.cmake)
ENDIF()

# Add libraries
ADD_SUBDIRECTORY(dali-ui-foundation)
ADD_SUBDIRECTORY(dali-ui-components)

IF( ENABLE_SCENE3D )
  ADD_SUBDIRECTORY(dali-ui-scene3d)
ENDIF()

SET(CUSTOM_COMPILE_OPTIONS "")


# From the top-level CMake script using ADD_SUBDIRECTORY() to avoid
# target names duplication with other DALi modules.
IF( ENABLE_COVERAGE )
  SET(FASTCOV_BIN "${PREFIX}/bin/fastcov.py")
  FIND_PROGRAM(GCOV_BIN "gcov")
  SET(GCOV_EXPECTED_VERSION_MAJOR "")

  IF( CMAKE_CXX_COMPILER_ID STREQUAL "GNU" )
    STRING(REGEX MATCH "^[0-9]+" GCOV_EXPECTED_VERSION_MAJOR "${CMAKE_CXX_COMPILER_VERSION}")
    UNSET(GCOV_VERSIONED_BIN CACHE)
    FIND_PROGRAM(GCOV_VERSIONED_BIN "gcov-${GCOV_EXPECTED_VERSION_MAJOR}")

    IF( GCOV_VERSIONED_BIN )
      SET(GCOV_BIN "${GCOV_VERSIONED_BIN}")
    ENDIF()
  ENDIF()

  IF( EXISTS ${FASTCOV_BIN} )
    IF( NOT GCOV_BIN )
      MESSAGE( FATAL_ERROR "gcov not found; coverage targets cannot be generated" )
    ENDIF()
    IF( GCOV_EXPECTED_VERSION_MAJOR )
      EXECUTE_PROCESS(
        COMMAND ${GCOV_BIN} --version
        OUTPUT_VARIABLE GCOV_VERSION_OUTPUT
        OUTPUT_STRIP_TRAILING_WHITESPACE )
      STRING(REGEX MATCH "[0-9]+\\." GCOV_VERSION_MAJOR_MATCH "${GCOV_VERSION_OUTPUT}")
      STRING(REGEX REPLACE "\\.$" "" GCOV_VERSION_MAJOR "${GCOV_VERSION_MAJOR_MATCH}")

      IF( GCOV_VERSION_MAJOR AND NOT GCOV_VERSION_MAJOR STREQUAL GCOV_EXPECTED_VERSION_MAJOR )
        MESSAGE( FATAL_ERROR "${GCOV_BIN} does not match ${CMAKE_CXX_COMPILER}. Compiler major version: ${GCOV_EXPECTED_VERSION_MAJOR}, gcov major version: ${GCOV_VERSION_MAJOR}" )
      ENDIF()
    ENDIF()

    # Define custom rules for coverage
    SET(COVERAGE_DIR .cov)
    SET(COVERAGE_OUTPUT_DIR doc/coverage)

    # fastcov.py doesn't need version detection or complex rc options
    SET(FASTCOV_OPTS "--branch-coverage" "--lcov" "--gcov" "${GCOV_BIN}")

    ADD_CUSTOM_TARGET( ${DALI_UI_PREFIX}rename_cov_data ./rename-cov-data )

    # Include generated animation sources in line coverage. Generated invoke
    # wrappers remain excluded through their generated/ directory.
    ADD_CUSTOM_TARGET( ${DALI_UI_PREFIX}cov_data
      COMMAND ${FASTCOV_BIN} ${FASTCOV_OPTS}
        -d .
        --exclude dali-env /usr/include /usr/local/include third-party generated/
        -o dali.info )

    # genhtml works with fastcov.py output (lcov-compatible format)
    ADD_CUSTOM_TARGET( ${DALI_UI_PREFIX}coverage
      COMMAND genhtml --branch-coverage -o ${COVERAGE_OUTPUT_DIR} dali.info
      DEPENDS cov_data )

    # Reset coverage using fastcov.py's zerocounters option
    ADD_CUSTOM_TARGET( ${DALI_UI_PREFIX}reset_coverage
      COMMAND ${FASTCOV_BIN} -z -d . )

    # Define custom rule for distclean
    ADD_CUSTOM_TARGET( ${DALI_UI_PREFIX}distclean @echo cleaning for source distribution )
    ADD_CUSTOM_COMMAND(
          DEPENDS ${DALI_UI_PREFIX}clean
          COMMENT "distribution clean"
          COMMAND find
          ARGS    .
          -not -name config.cmake -and \(
          -name tester.c -or
          -name Testing -or
          -name CMakeFiles -or
          -name doc -or
          -name cmake.depends -or
          -name cmake.check_depends -or
          -name CMakeCache.txt -or
          -name cmake.check_cache -or
          -name *.cmake -or
          -name Makefile -or
          -name core -or
          -name core.* -or
          -name gmon.out -or
          -name install_manifest.txt -or
          -name *.pc -or
          -name *.gcov -or
          -name *.gcno -or
          -name *.gcda -or
          -name *~ -or
          -name libdali*.so* \)
          | grep -v TC | xargs rm -rf
          TARGET  ${DALI_UI_PREFIX}distclean
          VERBATIM
          )

  ELSE()
    MESSAGE( FATAL_ERROR "fastcov.py not found at ${FASTCOV_BIN}; coverage targets cannot be generated" )
  ENDIF()
ENDIF()

# Configuration Messages
MESSAGE( STATUS "Configuration:\n" )
MESSAGE( STATUS "Prefix:                        " ${PREFIX} )
MESSAGE( STATUS "Lib Dir:                       " ${LIB_DIR} )
MESSAGE( STATUS "Include Dir:                   " ${INCLUDE_DIR} )
MESSAGE( STATUS "Debug build:                   " ${ENABLE_DEBUG} )
MESSAGE( STATUS "Export all symbols:            " ${ENABLE_EXPORTALL} )
MESSAGE( STATUS "Coverage:                      " ${ENABLE_COVERAGE} )
MESSAGE( STATUS "Trace:                         " ${ENABLE_TRACE} )
MESSAGE( STATUS "Data Dir (Read/Write):         " ${dataReadWriteDir} )
MESSAGE( STATUS "Data Dir (Read Only):          " ${dataReadOnlyDir} )
MESSAGE( STATUS "Use pkg configure:             " ${ENABLE_PKG_CONFIGURE} )
MESSAGE( STATUS "Legacy (dali2) aliases:        " ${DALI_LEGACY_ALIASES} )
MESSAGE( STATUS "CXXFLAGS:                      " ${CMAKE_CXX_FLAGS} )
MESSAGE( STATUS "LDFLAGS:                       " ${CMAKE_SHARED_LINKER_FLAGS_INIT}${CMAKE_SHARED_LINKER_FLAGS} )

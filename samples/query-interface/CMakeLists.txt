CMAKE_MINIMUM_REQUIRED(VERSION 3.8.2)
PROJECT(query-interface.example LANGUAGES CXX)

SET(CMAKE_CXX_STANDARD 17)
IF(NOT COMMAND DALI_ADD_SAMPLE)
  INCLUDE("${CMAKE_CURRENT_LIST_DIR}/../common.cmake")
ENDIF()

IF(WIN32)
  SET(QUERY_INTERFACE_CMAKE "${dali${DALI_API_MAJOR}-core_QUERY_INTERFACE_CMAKE}")
ELSE()
  PKG_GET_VARIABLE(QUERY_INTERFACE_CMAKE dali${DALI_API_MAJOR}-core query_interface_cmake)
ENDIF()

SET(QUERY_INTERFACE_AVAILABLE FALSE)
IF(EXISTS "${QUERY_INTERFACE_CMAKE}")
  INCLUDE("${QUERY_INTERFACE_CMAKE}")
  IF(COMMAND DALI_QUERY_INTERFACE_TOOLS_AVAILABLE)
    DALI_QUERY_INTERFACE_TOOLS_AVAILABLE(QUERY_INTERFACE_AVAILABLE)
  ELSE()
    # Older helpers perform their own mandatory scanner check.
    SET(QUERY_INTERFACE_AVAILABLE TRUE)
  ENDIF()
ENDIF()

SET(QUERY_INTERFACE_REQUIREMENT "the core SDK generator, Python Clang bindings and libclang")
SET(QUERY_DEPENDENCY_MANIFESTS)
IF(QUERY_INTERFACE_AVAILABLE)
  # Use the target SDK selected by common.cmake, including for cross builds.
  FOREACH(module IN ITEMS dali${DALI_API_MAJOR}-core dali${DALI_API_MAJOR}-adaptor dali${DALI_API_MAJOR}-ui-foundation)
    IF(WIN32)
      SET(manifest "${${module}_QUERY_INTERFACE_MANIFEST}")
    ELSE()
      PKG_GET_VARIABLE(manifest ${module} query_interface_manifest)
    ENDIF()
    IF(NOT EXISTS "${manifest}")
      SET(QUERY_INTERFACE_AVAILABLE FALSE)
      SET(QUERY_INTERFACE_REQUIREMENT "the QueryInterface manifest from ${module}")
      BREAK()
    ENDIF()
    LIST(APPEND QUERY_DEPENDENCY_MANIFESTS "${manifest}")
  ENDFOREACH()
ENDIF()

IF(NOT QUERY_INTERFACE_AVAILABLE)
  IF(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR OR DALI_UI_SAMPLE_LIST OR DALI_QUERY_INTERFACE_REQUIRED)
    MESSAGE(FATAL_ERROR "query-interface.example requires ${QUERY_INTERFACE_REQUIREMENT}")
  ENDIF()
  MESSAGE(STATUS "Skipping query-interface.example: requires ${QUERY_INTERFACE_REQUIREMENT}")
  RETURN()
ENDIF()

DALI_ADD_SAMPLE(query-interface.example query-interface-example.cpp cards.cpp component-checks.cpp)

# Both the contract and its implementations belong to this executable.
DALI_GENERATE_QUERY_INTERFACES(
  TARGET query-interface.example
  SOURCE_ROOT "${CMAKE_CURRENT_SOURCE_DIR}"
  INTERFACE_DIRS interfaces
  HEADER_LIST query-interface-headers.list
  DEPENDENCY_MANIFESTS ${QUERY_DEPENDENCY_MANIFESTS}
)

IF(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  ENABLE_TESTING()
  ADD_TEST(NAME query-interface-self-test COMMAND query-interface.example --self-test)
  SET_TESTS_PROPERTIES(query-interface-self-test PROPERTIES TIMEOUT 30)
ENDIF()

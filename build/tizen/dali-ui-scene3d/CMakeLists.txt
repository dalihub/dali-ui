cmake_minimum_required(VERSION 3.14)
project(dali-ui-scene3d LANGUAGES CXX)
set(PROJECT_LIB_NAME dali${DALI_API_MAJOR}-ui-scene3d)

get_filename_component(SCENE3D_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(CMAKE_CXX_STANDARD 17)
include(GNUInstallDirs)
# ---------------------------------------------------------
# 1. Find and configure dependencies
# ---------------------------------------------------------
find_package(PkgConfig REQUIRED)
pkg_check_modules(SCENE3D_PLATFORM REQUIRED IMPORTED_TARGET ${core_name} ${adaptor_name})
if(TARGET dali${DALI_API_MAJOR}-ui-foundation)
  set(SCENE3D_FOUNDATION_TARGET dali${DALI_API_MAJOR}-ui-foundation)
else()
  pkg_check_modules(SCENE3D_FOUNDATION REQUIRED IMPORTED_TARGET dali${DALI_API_MAJOR}-ui-foundation)
  set(SCENE3D_FOUNDATION_TARGET PkgConfig::SCENE3D_FOUNDATION)
endif()
set(foundation_name "dali${DALI_API_MAJOR}-ui-foundation")
set(scene3d_dir "${SCENE3D_REPO_ROOT}/dali-ui-scene3d")

# ---------------------------------------------------------
# 2. Collect and filter source files
# ---------------------------------------------------------
file(GLOB_RECURSE SCENE3D_SOURCES CONFIGURE_DEPENDS "${scene3d_dir}/*.cpp")
list(FILTER SCENE3D_SOURCES EXCLUDE REGEX "/generated/")

# ---------------------------------------------------------
# 3. Create shared library
# ---------------------------------------------------------
add_library(${PROJECT_LIB_NAME} SHARED ${SCENE3D_SOURCES})

# ---------------------------------------------------------
# 4. Include directory and compile options configuration
# ---------------------------------------------------------
target_include_directories(${PROJECT_LIB_NAME}
  PUBLIC
    $<BUILD_INTERFACE:${ROOT_SRC_DIR}>
    $<INSTALL_INTERFACE:${DALI_EXPORT_INCLUDE_DIR}>
  PRIVATE
    ${DALICORE_INCLUDE_DIRS}
    ${DALIADAPTOR_INCLUDE_DIRS}
    ${DALIUI_INCLUDE_DIRS}
    ${VCPKG_INCLUDE_DIR}
    ${INCLUDE_DIR}
)
target_compile_definitions(${PROJECT_LIB_NAME} PRIVATE
  DALI_SCENE3D_IMAGE_DIR="${dataReadOnlyDir}/ui/images/"
  BUILDING_DALI_UI_SCENE3D
  $<$<CONFIG:Debug>:DEBUG_ENABLED>
)

# ---------------------------------------------------------
# 5. Link dependencies and target properties
# ---------------------------------------------------------
target_link_libraries(${PROJECT_LIB_NAME}
  PUBLIC ${SCENE3D_FOUNDATION_TARGET} PkgConfig::SCENE3D_PLATFORM
  PRIVATE ${CMAKE_DL_LIBS}
)
set_target_properties(${PROJECT_LIB_NAME} PROPERTIES VERSION ${DALI_UI_VERSION} SOVERSION ${DALI_UI_VERSION_MAJOR} CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN YES)
target_link_options(${PROJECT_LIB_NAME} PRIVATE -Wl,--no-undefined)

# ---------------------------------------------------------
# 6. Install configuration and pkg-config generation
# ---------------------------------------------------------
install(TARGETS ${PROJECT_LIB_NAME}
  LIBRARY DESTINATION ${DALI_UI_INSTALL_LIB_DIR}
  ARCHIVE DESTINATION ${DALI_UI_INSTALL_LIB_DIR}
  RUNTIME DESTINATION ${DALI_UI_INSTALL_BIN_DIR}
)

set(PROJECT_INCLUDE_DIR ${INCLUDE_DIR}/${PROJECT_NAME})
install(DIRECTORY "${scene3d_dir}/public-api/"
  DESTINATION ${PROJECT_INCLUDE_DIR}/public-api
  FILES_MATCHING PATTERN "*.h"
)
install(FILES "${scene3d_dir}/dali-ui-scene3d.h"
  DESTINATION ${PROJECT_INCLUDE_DIR}
)

if(ENABLE_PKG_CONFIGURE)
  set(PKG_CFG_FILE "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_LIB_NAME}.pc")
  configure_file("${CMAKE_CURRENT_LIST_DIR}/dali-ui-scene3d.pc.in" "${PKG_CFG_FILE}" @ONLY)
  install(FILES "${PKG_CFG_FILE}" DESTINATION ${LIB_DIR}/pkgconfig)
endif()

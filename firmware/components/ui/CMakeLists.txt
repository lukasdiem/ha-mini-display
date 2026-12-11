# ui: theme, fonts, translations and the app manager. Depends on LVGL and core,
# never on ESP-IDF, so it builds for the device and for the host simulator.
set(HAMD_REPO_ROOT ${CMAKE_CURRENT_LIST_DIR}/../../..)
set(HAMD_I18N_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/i18n)
# CONFIGURE_DEPENDS is not allowed in ESP-IDF's script-mode requirement scan.
if(ESP_PLATFORM)
  file(GLOB HAMD_I18N_FILES ${HAMD_REPO_ROOT}/i18n/*.yml)
  file(GLOB HAMD_FONT_SRCS ${CMAKE_CURRENT_LIST_DIR}/fonts/*.c)
else()
  file(GLOB HAMD_I18N_FILES CONFIGURE_DEPENDS ${HAMD_REPO_ROOT}/i18n/*.yml)
  file(GLOB HAMD_FONT_SRCS CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/fonts/*.c)
endif()

set(HAMD_UI_SRCS
    src/app_manager.cpp
    src/i18n.cpp
    src/theme.cpp
    src/widgets.cpp
    ${HAMD_FONT_SRCS}
    ${HAMD_I18N_GEN_DIR}/i18n_strings.cpp)

if(ESP_PLATFORM)
  idf_component_register(
    SRCS ${HAMD_UI_SRCS}
    INCLUDE_DIRS include
    REQUIRES core lvgl__lvgl)
  if(CMAKE_BUILD_EARLY_EXPANSION)
    return()  # requirement scan only; nothing below applies
  endif()
  set(HAMD_UI_TARGET ${COMPONENT_LIB})
  # Added here, not in INCLUDE_DIRS: ESP-IDF requires those to exist at configure time.
  target_include_directories(${COMPONENT_LIB} PUBLIC ${HAMD_I18N_GEN_DIR})
  idf_build_get_property(HAMD_PYTHON PYTHON)
else()
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(HAMD_PYTHON ${Python3_EXECUTABLE})
  add_library(hamd_ui STATIC ${HAMD_UI_SRCS})
  target_include_directories(hamd_ui PUBLIC include ${HAMD_I18N_GEN_DIR})
  target_link_libraries(hamd_ui PUBLIC hamd_core lvgl PRIVATE hamd_warnings)
  set(HAMD_UI_TARGET hamd_ui)
endif()

# Translations are compiled from i18n/*.yml at build time.
add_custom_command(
  OUTPUT ${HAMD_I18N_GEN_DIR}/i18n_strings.cpp ${HAMD_I18N_GEN_DIR}/i18n_strings.hpp
  COMMAND ${HAMD_PYTHON} ${HAMD_REPO_ROOT}/tools/i18n_gen.py generate --out ${HAMD_I18N_GEN_DIR} ${HAMD_I18N_FILES}
  DEPENDS ${HAMD_I18N_FILES} ${HAMD_REPO_ROOT}/tools/i18n_gen.py
  COMMENT "Compiling translations"
  VERBATIM)
# Generated header must exist before any dependent component compiles.
add_custom_target(hamd_i18n DEPENDS ${HAMD_I18N_GEN_DIR}/i18n_strings.hpp)
add_dependencies(${HAMD_UI_TARGET} hamd_i18n)

# Generated font files are C from lv_font_conv; they include "lvgl.h".
target_compile_definitions(${HAMD_UI_TARGET} PRIVATE LV_LVGL_H_INCLUDE_SIMPLE)

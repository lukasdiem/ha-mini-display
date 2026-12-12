add_executable(hamd-tests
  main.cpp
  test_state_store.cpp
  test_focus.cpp
  test_i18n.cpp
  test_app_manager.cpp
  test_fit_check.cpp
  test_net.cpp
  test_apps.cpp
  test_zigbee.cpp)
target_link_libraries(hamd-tests PRIVATE hamd_simlib hamd_apps hamd_ui hamd_core hamd_net hamd_zigbee doctest::doctest hamd_warnings)
add_test(NAME hamd-tests COMMAND hamd-tests)
target_compile_definitions(hamd-tests PRIVATE DOCTEST_CONFIG_NO_EXCEPTIONS_BUT_WITH_ALL_ASSERTS)
# App internals (src/) are tested directly.
target_include_directories(hamd-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/components/apps/src)

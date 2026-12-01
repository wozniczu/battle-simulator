FetchContent_Declare(googletest
  URL https://github.com/google/googletest/releases/download/v1.15.2/googletest-1.15.2.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP ON
  EXCLUDE_FROM_ALL
  SYSTEM)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # match MSVC's default /MD runtime
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(engine_tests
  test_battle.cpp
  test_combat.cpp
  test_movement.cpp
  test_random.cpp
  test_spatial_grid.cpp
  test_vec2.cpp
)
target_link_libraries(engine_tests PRIVATE battlesim::engine GTest::gtest_main battlesim_warnings)

include(GoogleTest)
gtest_discover_tests(engine_tests DISCOVERY_TIMEOUT 60)

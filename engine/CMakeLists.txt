# Headless simulation library. Pure C++17: it must never link SFML or any other
# graphics/windowing library.
add_library(engine
  src/Battle.cpp
  src/SpatialGrid.cpp
  src/Unit.cpp
  src/Units.cpp
)
add_library(battlesim::engine ALIAS engine)

target_include_directories(engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(engine PUBLIC cxx_std_17)
target_link_libraries(engine PRIVATE battlesim_warnings)

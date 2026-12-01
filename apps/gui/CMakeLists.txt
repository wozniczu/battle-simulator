# SFML front-end. SFML is downloaded and built as static libraries, so the
# executable needs no DLLs next to it.
set(SFML_BUILD_AUDIO   OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_DOC     OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS  OFF CACHE BOOL "" FORCE)

FetchContent_Declare(SFML
  GIT_REPOSITORY https://github.com/SFML/SFML.git
  GIT_TAG        3.0.1
  GIT_SHALLOW    ON
  EXCLUDE_FROM_ALL
  SYSTEM)
FetchContent_MakeAvailable(SFML)

add_executable(battle_simulator
  src/main.cpp
  src/BattleRenderer.cpp
  src/Button.cpp
  src/MainWindow.cpp
  src/ResourceManager.cpp
  src/SetupScreen.cpp
  src/Slider.cpp
  src/Theme.cpp
)
if(WIN32)
  # GUI subsystem: no console window. SFML::Main provides WinMain -> main().
  # app.rc embeds the icon shown by Explorer and the taskbar.
  set_target_properties(battle_simulator PROPERTIES WIN32_EXECUTABLE TRUE)
  target_sources(battle_simulator PRIVATE resources/app.rc)
  target_link_libraries(battle_simulator PRIVATE SFML::Main)
endif()
target_link_libraries(battle_simulator PRIVATE battlesim::engine SFML::Graphics battlesim_warnings)
# Fallback location of textures/fonts when the program is started from elsewhere.
target_compile_definitions(battle_simulator PRIVATE BATTLESIM_ASSETS_DIR="${PROJECT_SOURCE_DIR}/assets")

# Copy assets next to the executable so the build output is self-contained.
add_custom_command(TARGET battle_simulator POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_SOURCE_DIR}/assets"
          "$<TARGET_FILE_DIR:battle_simulator>/assets"
  COMMENT "Copying assets next to battle_simulator"
  VERBATIM)

set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT battle_simulator)

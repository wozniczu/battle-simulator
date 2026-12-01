add_executable(battle_cli main.cpp)
target_link_libraries(battle_cli PRIVATE battlesim::engine battlesim_warnings)

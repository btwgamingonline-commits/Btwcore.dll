if(NOT BTW052_ONLINE_ROOT OR NOT BUILD_OPENMW)
    return()
endif()

get_filename_component(BTW052_ONLINE_ROOT "${BTW052_ONLINE_ROOT}" ABSOLUTE)
set(BTW_OPENMW_SOURCE "${OpenMW_SOURCE_DIR}")
set(BTW_OSG_HEADERS "${OSG_INCLUDE_DIR}")
set(BTW_CORE_SOURCE "${BTW052_ONLINE_ROOT}/../../source" CACHE PATH "Directory containing the BTWCore native headers")
if(WIN32 AND NOT EXISTS "${BTW_CORE_SOURCE}/skills/btwcore142.h")
    message(FATAL_ERROR "Set BTW_CORE_SOURCE to the BTWCore source directory")
endif()
add_subdirectory("${BTW052_ONLINE_ROOT}" "${OpenMW_BINARY_DIR}/btw052-online")

target_compile_definitions(openmw PRIVATE BTW052_ONLINE)
target_compile_definitions(openmw-lib PRIVATE BTW052_ONLINE)
target_include_directories(openmw PRIVATE "${BTW052_ONLINE_ROOT}/host")
target_include_directories(openmw-lib PRIVATE "${BTW052_ONLINE_ROOT}/host" "${BTW_CORE_SOURCE}")
target_sources(openmw-lib PRIVATE
    "${BTW052_ONLINE_ROOT}/host/animation_playback.cpp"
    "${BTW052_ONLINE_ROOT}/host/game.cpp"
    "${BTW052_ONLINE_ROOT}/host/core_module.cpp"
    "${BTW052_ONLINE_ROOT}/host/inventory_sync.cpp"
    "${BTW052_ONLINE_ROOT}/host/player_sync.cpp"
    "${BTW052_ONLINE_ROOT}/host/remote_players.cpp"
    "${BTW052_ONLINE_ROOT}/host/skills_menu.cpp")
target_link_libraries(openmw-lib btw052_combat_wire)
if(WIN32)
    set_target_properties(openmw PROPERTIES OUTPUT_NAME "BTWmp-ClassicGrid")
endif()

cmake_minimum_required(VERSION 3.21)
project(BTWOpenMW052CombatWire LANGUAGES CXX)

set(BTW_OPENMW_SOURCE "" CACHE PATH "OpenMW 0.52 source tree")
set(BTW_LEGACY_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../tes3mp" CACHE PATH "BTW's TES3MP 0.8.1 source tree")
set(BTW_CRABNET_ROOT "" CACHE PATH "Installed TES3MP CrabNet SDK")
set(BTW_OSG_HEADERS "" CACHE PATH "Directory containing osg/Vec3f, if not on the system include path")

find_package(Threads REQUIRED)
find_path(BTW_CRABNET_HEADERS BitStream.h HINTS "${BTW_CRABNET_ROOT}/include/raknet" REQUIRED)
find_library(BTW_CRABNET_LIBRARY NAMES RakNetLibStatic RakNetLibStaticd
    HINTS "${BTW_CRABNET_ROOT}/lib" "${BTW_CRABNET_ROOT}/lib64" REQUIRED)

if(NOT EXISTS "${BTW_OPENMW_SOURCE}/components/esm/stringrefid.hpp")
    message(FATAL_ERROR "Set BTW_OPENMW_SOURCE to the OpenMW 0.52 source tree")
endif()

set(legacy_packets "${BTW_LEGACY_SOURCE}/components/openmw-mp/Packets")
add_library(btw052_legacy_packets STATIC
    combat_wire.cpp
    legacy_packet_state.cpp
    legacy_session.cpp
    "${BTW_LEGACY_SOURCE}/components/openmw-mp/TimedLog.cpp"
    "${legacy_packets}/BasePacket.cpp"
    "${legacy_packets}/PacketPreInit.cpp"
    "${legacy_packets}/Player/PlayerPacket.cpp"
    "${legacy_packets}/Player/PacketChatMessage.cpp"
    "${legacy_packets}/Player/PacketGUIBoxes.cpp"
    "${legacy_packets}/Player/PacketPlayerAnimFlags.cpp"
    "${legacy_packets}/Player/PacketPlayerAnimPlay.cpp"
    "${legacy_packets}/Player/PacketPlayerBaseInfo.cpp"
    "${legacy_packets}/Player/PacketPlayerAttack.cpp"
    "${legacy_packets}/Player/PacketPlayerCast.cpp"
    "${legacy_packets}/Player/PacketPlayerCellChange.cpp"
    "${legacy_packets}/Player/PacketPlayerCellState.cpp"
    "${legacy_packets}/Player/PacketPlayerEquipment.cpp"
    "${legacy_packets}/Player/PacketPlayerMiscellaneous.cpp"
    "${legacy_packets}/Player/PacketPlayerPosition.cpp"
    "${legacy_packets}/Player/PacketPlayerStatsDynamic.cpp"
    "${legacy_packets}/System/SystemPacket.cpp"
    "${legacy_packets}/System/PacketSystemHandshake.cpp"
)
target_compile_features(btw052_legacy_packets PUBLIC cxx_std_20)
target_include_directories(btw052_legacy_packets PRIVATE "${BTW_LEGACY_SOURCE}" "${BTW_CRABNET_HEADERS}" "${BTW_OSG_HEADERS}")
# ESM 0.47 types live only in these translation units. OpenMW 0.52 has
# different record classes with several of the same original symbol names.
target_compile_definitions(btw052_legacy_packets PRIVATE ESM=BTWLegacyESM BTW_TES3MP_PROFILE)
target_link_libraries(btw052_legacy_packets PUBLIC "${BTW_CRABNET_LIBRARY}" Threads::Threads)
if(WIN32)
    target_link_libraries(btw052_legacy_packets PUBLIC ws2_32)
endif()

add_library(btw052_combat_wire STATIC openmw_fields.cpp)
target_compile_features(btw052_combat_wire PUBLIC cxx_std_20)
target_include_directories(btw052_combat_wire PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(btw052_combat_wire PRIVATE "${BTW_OPENMW_SOURCE}" "${BTW_OSG_HEADERS}")
target_link_libraries(btw052_combat_wire PUBLIC btw052_legacy_packets)

include(CTest)
if(BUILD_TESTING)
    add_executable(btw052_morrowind_data_probe tests/morrowind_data_probe.cpp)
    target_compile_features(btw052_morrowind_data_probe PRIVATE cxx_std_20)
    target_include_directories(btw052_morrowind_data_probe PRIVATE "${BTW_OPENMW_SOURCE}")
    add_test(NAME btw052_morrowind_data_probe
        COMMAND btw052_morrowind_data_probe "${CMAKE_CURRENT_BINARY_DIR}/morrowind-resource-fixture")

    add_executable(btw052_portable_config_probe tests/portable_config_probe.cpp)
    target_compile_features(btw052_portable_config_probe PRIVATE cxx_std_20)
    add_test(NAME btw052_portable_config_probe
        COMMAND btw052_portable_config_probe "${CMAKE_CURRENT_BINARY_DIR}/portable profile fixture")

    add_executable(btw052_remote_motion_probe tests/remote_motion_probe.cpp)
    target_compile_features(btw052_remote_motion_probe PRIVATE cxx_std_20)
    add_test(NAME btw052_remote_motion_probe COMMAND btw052_remote_motion_probe)

    add_executable(btw052_session_probe
        tests/session_probe.cpp
        "${legacy_packets}/Player/PacketPlayerInventory.cpp"
        "${legacy_packets}/Player/PacketPlayerSpellbook.cpp"
        "${legacy_packets}/Worldstate/WorldstatePacket.cpp"
        "${legacy_packets}/Worldstate/PacketClientScriptGlobal.cpp")
    target_compile_features(btw052_session_probe PRIVATE cxx_std_20)
    target_include_directories(btw052_session_probe PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" "${BTW_LEGACY_SOURCE}" "${BTW_CRABNET_HEADERS}" "${BTW_OSG_HEADERS}")
    target_compile_definitions(btw052_session_probe PRIVATE ESM=BTWLegacyESM BTW_TES3MP_PROFILE)
    target_link_libraries(btw052_session_probe PRIVATE btw052_legacy_packets)
    add_test(NAME btw052_session_probe COMMAND btw052_session_probe)

    add_library(btw052_legacy_reader_probe STATIC tests/legacy_reader_probe.cpp)
    target_compile_features(btw052_legacy_reader_probe PRIVATE cxx_std_20)
    target_include_directories(btw052_legacy_reader_probe PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}" "${BTW_LEGACY_SOURCE}" "${BTW_CRABNET_HEADERS}" "${BTW_OSG_HEADERS}")
    target_compile_definitions(btw052_legacy_reader_probe PRIVATE ESM=BTWLegacyESM)

    add_executable(btw052_wire_probe tests/wire_probe.cpp "${BTW_OPENMW_SOURCE}/components/esm/stringrefid.cpp")
    target_include_directories(btw052_wire_probe PRIVATE "${BTW_OPENMW_SOURCE}" "${BTW_OSG_HEADERS}")
    target_link_libraries(btw052_wire_probe PRIVATE btw052_legacy_reader_probe btw052_combat_wire)
    add_test(NAME btw052_wire_probe COMMAND btw052_wire_probe)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../tests/native_pairs231.cpp")
        add_executable(btw052_native_pairs231 "${CMAKE_CURRENT_SOURCE_DIR}/../tests/native_pairs231.cpp")
        target_compile_features(btw052_native_pairs231 PRIVATE cxx_std_20)
        target_include_directories(btw052_native_pairs231 PRIVATE "${BTW_LEGACY_SOURCE}/apps/openmw/mwmechanics")
        if(MSVC)
            target_compile_options(btw052_native_pairs231 PRIVATE /UNDEBUG)
        else()
            target_compile_options(btw052_native_pairs231 PRIVATE -UNDEBUG)
        endif()
        add_test(NAME btw052_native_pairs231 COMMAND btw052_native_pairs231)
    endif()
endif()

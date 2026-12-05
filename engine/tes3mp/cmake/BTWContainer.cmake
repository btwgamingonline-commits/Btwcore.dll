# Build the POSIX reader from the Android SDK's C API and vendor/core snapshot.
# The publisher's src/container.hpp is a different implementation.
function(add_btw_container_reader sdk)
    if(NOT EXISTS "${sdk}/include/btw_container.h")
        message(FATAL_ERROR "BTW_CONTAINER_SDK_DIR must point to work/container-sdk")
    endif()
    if(BTW_PREBUILT_CONTAINER_LIBRARY)
        if(NOT EXISTS "${BTW_PREBUILT_CONTAINER_LIBRARY}")
            message(FATAL_ERROR "BTW container reader library was not found")
        endif()
        add_library(btw_content_reader UNKNOWN IMPORTED)
        set_target_properties(btw_content_reader PROPERTIES
            IMPORTED_LOCATION "${BTW_PREBUILT_CONTAINER_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${sdk}/include")
        return()
    endif()

    find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
    find_package(Threads REQUIRED)

    set(stage "${CMAKE_CURRENT_BINARY_DIR}/btw-reader")
    file(MAKE_DIRECTORY "${stage}")
    foreach(file btw_container.cpp sdk_internal.hpp container_storage.cpp core_settings.cpp core_settings.hpp)
        configure_file("${sdk}/src/${file}" "${stage}/${file}" COPYONLY)
    endforeach()

    set(core "${sdk}/vendor/core")
    set(third_party "${sdk}/vendor/third_party")
    add_library(btw_content_reader STATIC
        "${stage}/btw_container.cpp" "${stage}/container_storage.cpp" "${stage}/core_settings.cpp"
        "${core}/binding.cpp" "${core}/container.cpp" "${core}/crypto.cpp"
        "${core}/crypto_extra.cpp" "${core}/key_protection.cpp" "${core}/legacy_channel.cpp"
        "${core}/model.cpp" "${core}/plain_zip.cpp" "${core}/resource_overlay.cpp"
        "${core}/session_secrets.cpp" "${core}/zip.cpp" "${third_party}/miniz/miniz_tinfl.c")
    target_include_directories(btw_content_reader BEFORE PRIVATE
        "${sdk}/vendor/include" "${core}" "${third_party}" "${sdk}/src")
    target_include_directories(btw_content_reader PUBLIC "${sdk}/include")
    target_compile_definitions(btw_content_reader PRIVATE _FILE_OFFSET_BITS=64)
    target_link_libraries(btw_content_reader PRIVATE OpenSSL::Crypto Threads::Threads)
endfunction()

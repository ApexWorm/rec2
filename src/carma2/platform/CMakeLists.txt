# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.
#
# Copyright 2022-2026 rec2 developers

if(REC2_PLATFORM_SDL3)
    find_package(SDL3 REQUIRED CONFIG)
    find_package(SDL3_net 3.2.0 CONFIG REQUIRED)
    if(REC2_VENDORED)
        add_subdirectory(../../../external/physfs physfs EXCLUDE_FROM_ALL)
        set(REC2_PHYSFS_TARGET PhysFS::PhysFS-static)
    else()
        find_package(PhysFS 3.2 CONFIG QUIET)
        if(TARGET PhysFS::PhysFS)
            set(REC2_PHYSFS_TARGET PhysFS::PhysFS)
        elseif(TARGET PhysFS::PhysFS-static)
            set(REC2_PHYSFS_TARGET PhysFS::PhysFS-static)
        else()
            find_package(PkgConfig REQUIRED)
            pkg_check_modules(PHYSFS REQUIRED IMPORTED_TARGET physfs>=3.2)
            set(REC2_PHYSFS_TARGET PkgConfig::PHYSFS)
        endif()
    endif()
endif()

foreach(edition ${REC2_EDITIONS})
    add_library(c2_platform${edition} STATIC
        platform.h
        platform_matching.h
        platform_net.h
        rec2_logging.c
    )

    add_library(c2_platform_brender${edition} STATIC
        platform.h
    )

    if(REC2_PLATFORM_WIN32)
        target_sources(c2_platform_brender${edition} PRIVATE
            win32/win32_br_platform.c
        )
        target_sources(c2_platform${edition} PRIVATE
            win32/win32_ssdx.c
            win32/win32_ssdx.h
            win32/win32_sound.c
            win32/win32_sound.h
            win32/win32_dinput.c
            win32/win32_dinput.h
            win32/win32_windows.c
            win32/win32_windows.h
            win32/win32.c
            win32/win32.h
            win32/win32net.c
            win32/win32net.h
            win32/winmain.c
        )
        if(NOT REC2_MATCHING)
            target_sources(c2_platform${edition} PRIVATE
                win32/win32_windowed.c
                win32/win32_windowed.h
            )
        endif()
        target_compile_definitions(c2_platform${edition}
            PUBLIC
                DIRECTINPUT_VERSION=0x0500
                DIRECTSOUND_VERSION=0x0500
        )
        find_library(DSOUND_LIBRARY NAMES dsound)
        find_library(WINMM_LIBRARY NAMES winmm)
        option(SOUND_ENABLED "Enable sound with DirectSound" ON)
        target_link_libraries(c2_platform${edition}
            PRIVATE
                DirectX::dinput
                DirectX::dxguid
                winmm
                "$<$<BOOL:${WIN32}>:ws2_32>"
                IForce2::IForce2
        )
        if(SOUND_ENABLED)
            target_link_libraries(c2_platform${edition} PRIVATE dsound)
            target_compile_definitions(c2_platform${edition} PRIVATE DSOUND_ENABLED)
        endif()
        if(edition STREQUAL "_sw")
            target_link_libraries(c2_platform${edition} PRIVATE ddraw)
        endif()
    elseif(REC2_PLATFORM_SDL3)
        target_sources(c2_platform_brender${edition} PRIVATE
            platform_file.h
            sdl3/path.c
            sdl3/files.c
            sdl3/files.h
            sdl3/sdl3_br_platform.c
            sdl3/sdl3_br_platform.h
        )
        target_link_libraries(c2_platform_brender${edition} PRIVATE SDL3::SDL3 ${REC2_PHYSFS_TARGET})
        target_sources(c2_platform${edition} PRIVATE
            sdl3/crash.c
            sdl3/crash.h
            sdl3/main.c
            sdl3/sdl3.c
            sdl3/sdl3.h
            sdl3/sdl3_input.c
            sdl3/sdl3_input.h
            sdl3/sdl3_net.c
            sdl3/sdl3_ssdx.c
            sdl3/sdl3_ssdx.h
            sdl3/tiff_stream.c
        )
        target_link_libraries(c2_platform${edition} PRIVATE SDL3::SDL3 SDL3_net::SDL3_net TIFF::TIFF)
    else()
        message(FATAL_ERROR "Unsupported platform")
    endif()

    target_include_directories(c2_platform${edition}
        PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    )
    target_link_libraries(c2_platform${edition}
        PUBLIC
            BRender::Headers
            c2_newcommon${edition}
            c2_hooks
    )
    target_include_directories(c2_platform_brender${edition}
        PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../src/include>"
    )
    target_link_libraries(c2_platform_brender${edition}
        PUBLIC
            BRender::Headers
            c2_hooks
    )

    add_executable(rec2${edition} WIN32
        $<TARGET_OBJECTS:c2_newcommon${edition}>
        $<TARGET_OBJECTS:c2_platform${edition}>
    )
    target_link_libraries(rec2${edition} PRIVATE
        BRender::BRender${edition}
        c2_newcommon${edition}
        c2_platform${edition}
    )
    if(REC2_PLATFORM_SDL3)
        target_link_libraries(rec2${edition} PRIVATE ${REC2_PHYSFS_TARGET})
    endif()
    if(MSVC)
        target_link_options(rec2${edition} PRIVATE "-MAP:$<TARGET_FILE_DIR:rec2${edition}>/$<TARGET_FILE_BASE_NAME:rec2${edition}>.map")
    endif()

    if(REC2_MATCHING)
        add_dependencies(rec2_hw brender_driver_d3d)

        set(CMAKE_C_FLAGS "/W3 /GX /DWIN32 /D_WINDOWS")
        set(CMAKE_C_FLAGS_DEBUG "/Gm /Od /D_DEBUG /MLd")
        set(CMAKE_C_FLAGS_RELEASE "/O0 /DNDEBUG /ML")
        set(CMAKE_C_FLAGS_RELWITHDEBINFO "/DNDEBUG /ML")
        set(CMAKE_C_FLAGS_MINSIZEREL "/DNDEBUG /ML")

        # No optimizations for win32/win32_sound.c
        set_property(SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32_dinput.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32_ssdx.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32net.c"
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/winmain.c"
            APPEND PROPERTY COMPILE_OPTIONS "-O2;-Ob2")
        set_property(SOURCE
            "${CMAKE_CURRENT_SOURCE_DIR}/win32/win32_sound.c"
            APPEND PROPERTY COMPILE_OPTIONS "-Gf")
    endif()
endforeach()

register_hw_sw_target(c2_platform)
register_hw_sw_target(c2_platform_brender)
register_hw_sw_target(rec2)

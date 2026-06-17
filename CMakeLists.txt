cmake_minimum_required(VERSION 3.20)

project(dbd_ely_overlay LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================
# Paths
# ============================================================

set(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

set(APP_DIR "${PROJECT_ROOT}/dbd-ely-overlay")
set(SRC_DIR "${APP_DIR}/src")
set(INC_DIR "${APP_DIR}/include")
set(THIRDPARTY_DIR "${PROJECT_ROOT}/thirdparty")
set(IMGUI_DIR "${THIRDPARTY_DIR}/imgui")

# ============================================================
# Source files
# ============================================================

set(APP_SOURCES
    "${SRC_DIR}/main.cpp"

    "${SRC_DIR}/common/config.cpp"
    "${SRC_DIR}/common/image.cpp"
    "${SRC_DIR}/common/input.cpp"
    "${SRC_DIR}/common/key_bind.cpp"
    "${SRC_DIR}/common/platform.cpp"
    "${SRC_DIR}/common/text.cpp"
    "${SRC_DIR}/common/timer.cpp"

    "${SRC_DIR}/common/log/log.cpp"
    "${SRC_DIR}/common/log/log_console.cpp"
    "${SRC_DIR}/common/log/log_file.cpp"

    "${SRC_DIR}/common/status/status.cpp"

    "${SRC_DIR}/math/angle.cpp"
    "${SRC_DIR}/math/vector.cpp"
    "${SRC_DIR}/math/vector2d.cpp"

    "${SRC_DIR}/render/dx11.cpp"
    "${SRC_DIR}/render/dx11_texture.cpp"
    "${SRC_DIR}/render/dx11_texture_manager.cpp"
)

set(IMGUI_SOURCES
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"

    "${IMGUI_DIR}/backends/imgui_impl_win32.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_dx11.cpp"

    "${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp"
)

set(RESOURCE_FILES
    "${INC_DIR}/app/resource.rc"
)

# ============================================================
# Target
# ============================================================

add_executable(dbd-ely-overlay
    ${APP_SOURCES}
    ${IMGUI_SOURCES}
    ${RESOURCE_FILES}
)

# ============================================================
# Include directories
# ============================================================

target_include_directories(dbd-ely-overlay PRIVATE
    "${APP_DIR}"
    "${INC_DIR}"
    "${SRC_DIR}"

    "${THIRDPARTY_DIR}"
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
)

# ============================================================
# Defines
# ============================================================

target_compile_definitions(dbd-ely-overlay PRIVATE
    WIN32
    _WINDOWS
    NOMINMAX
    UNICODE
    _UNICODE
    _CRT_SECURE_NO_WARNINGS
)

# ============================================================
# Compiler options
# ============================================================

if(MSVC)
    target_compile_options(dbd-ely-overlay PRIVATE
        /utf-8
        /W3
        /MP
        /permissive-
    )

    target_compile_options(dbd-ely-overlay PRIVATE
        $<$<CONFIG:Debug>:/Od /Zi>
        $<$<CONFIG:Release>:/O2>
    )
	
	target_link_options(dbd-ely-overlay PRIVATE
        /SUBSYSTEM:WINDOWS
        /ENTRY:mainCRTStartup
    )
endif()

# ============================================================
# Libraries
# ============================================================

target_link_libraries(dbd-ely-overlay PRIVATE
    kernel32
    user32
    gdi32
    shell32
    advapi32
    ole32
    oleaut32
    uuid

    d3d11
    dxgi
    d3dcompiler
)

# ============================================================
# Output directories
# ============================================================

set_target_properties(dbd-ely-overlay PROPERTIES
    OUTPUT_NAME "dbd-ely-overlay"
	
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_ROOT}/bin"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${PROJECT_ROOT}/bin/debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PROJECT_ROOT}/bin/release"
)

add_custom_command(TARGET dbd-ely-overlay POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets/icons"
        "$<TARGET_FILE_DIR:dbd-ely-overlay>/icons"
)
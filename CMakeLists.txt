# Project
cmake_minimum_required(VERSION 3.10.0)
project(TowerDefencer VERSION 0.1.0 LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Elemental Monster TD currently supports Windows only.")
endif()

# C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_EXTENSIONS OFF)

# Target name
set(TARGET ${PROJECT_NAME}-${CMAKE_SYSTEM_NAME})

# ============================================
# Project options
# ============================================

# Default dependency link type: ON = shared, OFF = static.
# Each dependency can still override this through find_or_fetch_dependency.
option(BUILD_SHARED_LIBS "Build dependencies as shared libraries by default" OFF)

# Dependency resolution order:
#   1. Use a system-installed package through find_package.
#   2. Build from local source under external/.
#   3. Fetch from GitHub with FetchContent.

# FetchContent support
include(FetchContent)

# Prefer quiet, repeatable FetchContent updates.
set(FETCHCONTENT_QUIET OFF)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

# ============================================
# Helper macro: find or fetch a dependency.
#
# Parameters:
#   DEP_NAME      - internal dependency name for FetchContent/add_subdirectory
#   PACKAGE_NAME  - package name used by find_package
#   GIT_REPO      - repository used by FetchContent
#   GIT_TAG       - branch, tag, or commit hash
#   LOCAL_PATH    - local source path such as external/SDL
#   LINK_TYPE     - STATIC, SHARED, or AUTO
# ============================================
macro(find_or_fetch_dependency DEP_NAME PACKAGE_NAME GIT_REPO GIT_TAG LOCAL_PATH LINK_TYPE)
    message(STATUS "Processing dependency: ${DEP_NAME}")
    
    # Resolve the requested link type for this dependency.
    if("${LINK_TYPE}" STREQUAL "STATIC")
        set(_LIB_IS_SHARED OFF)
        set(_LINK_TYPE_STR "static")
    elseif("${LINK_TYPE}" STREQUAL "SHARED")
        set(_LIB_IS_SHARED ON)
        set(_LINK_TYPE_STR "shared")
    else() # AUTO or any other value uses the global setting.
        set(_LIB_IS_SHARED ${BUILD_SHARED_LIBS})
        if(BUILD_SHARED_LIBS)
            set(_LINK_TYPE_STR "shared(global)")
        else()
            set(_LINK_TYPE_STR "static(global)")
        endif()
    endif()
    
    # Try a system-installed package first.
    find_package(${PACKAGE_NAME} QUIET)
    
    if(${PACKAGE_NAME}_FOUND OR ${DEP_NAME}_FOUND)
        message(STATUS "  Found system package: ${PACKAGE_NAME}")
        
        # Print whichever package location variable is available.
        if(DEFINED ${PACKAGE_NAME}_DIR)
            message(STATUS "     path: ${${PACKAGE_NAME}_DIR}")
        elseif(DEFINED ${DEP_NAME}_DIR)
            message(STATUS "     path: ${${DEP_NAME}_DIR}")
        elseif(DEFINED ${PACKAGE_NAME}_ROOT)
            message(STATUS "     root: ${${PACKAGE_NAME}_ROOT}")
        elseif(DEFINED ${DEP_NAME}_ROOT)
            message(STATUS "     root: ${${DEP_NAME}_ROOT}")
        elseif(DEFINED ${PACKAGE_NAME}_INCLUDE_DIRS)
            message(STATUS "     includes: ${${PACKAGE_NAME}_INCLUDE_DIRS}")
        elseif(DEFINED ${DEP_NAME}_INCLUDE_DIRS)
            message(STATUS "     includes: ${${DEP_NAME}_INCLUDE_DIRS}")
        endif()
    else()
        message(STATUS "  System package not found; building from source [${_LINK_TYPE_STR}]")
        
        # Configure dependency-specific options before add_subdirectory/FetchContent.
        # SDL-specific options.
        if("${DEP_NAME}" MATCHES "^SDL" OR "${PACKAGE_NAME}" MATCHES "^SDL")
            if(_LIB_IS_SHARED)
                set(SDL_SHARED ON CACHE BOOL "" FORCE)
                set(SDL_STATIC OFF CACHE BOOL "" FORCE)
            else()
                set(SDL_SHARED OFF CACHE BOOL "" FORCE)
                set(SDL_STATIC ON CACHE BOOL "" FORCE)
            endif()
            # Disable SDL test targets.
            set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
            set(SDL_TESTS OFF CACHE BOOL "" FORCE)
            set(SDL_INSTALL_TESTS OFF CACHE BOOL "" FORCE)
        endif()
        
        # Common dependency options.
        set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(BUILD_DOCS OFF CACHE BOOL "" FORCE)
        
        # Prefer local source; fetch online only when it is missing.
        set(LOCAL_SOURCE_DIR ${CMAKE_SOURCE_DIR}/${LOCAL_PATH})
        if(EXISTS ${LOCAL_SOURCE_DIR})
            # Build from local source.
            message(STATUS "  Using local source: ${LOCAL_SOURCE_DIR}")
            
            # Temporarily apply the dependency-specific link mode.
            set(_SAVED_BUILD_SHARED_LIBS ${BUILD_SHARED_LIBS})
            set(BUILD_SHARED_LIBS ${_LIB_IS_SHARED} CACHE BOOL "" FORCE)

            # Keep dependency build outputs under build/_deps.
            add_subdirectory(${LOCAL_SOURCE_DIR} ${CMAKE_BINARY_DIR}/_deps/${DEP_NAME}-build)
            
            # Restore the global setting after adding the dependency.
            set(BUILD_SHARED_LIBS ${_SAVED_BUILD_SHARED_LIBS} CACHE BOOL "" FORCE)
            
            # Ensure PACKAGE_NAME::PACKAGE_NAME aliases exist for local builds.
            if(TARGET ${DEP_NAME} AND NOT TARGET ${PACKAGE_NAME}::${PACKAGE_NAME})
                message(STATUS "     creating alias: ${PACKAGE_NAME}::${PACKAGE_NAME} -> ${DEP_NAME}")
                add_library(${PACKAGE_NAME}::${PACKAGE_NAME} ALIAS ${DEP_NAME})
            elseif(TARGET ${PACKAGE_NAME} AND NOT TARGET ${PACKAGE_NAME}::${PACKAGE_NAME})
                message(STATUS "     creating alias: ${PACKAGE_NAME}::${PACKAGE_NAME} -> ${PACKAGE_NAME}")
                add_library(${PACKAGE_NAME}::${PACKAGE_NAME} ALIAS ${PACKAGE_NAME})
            endif()
        else()
            # Fetch online when the local source is absent.
            message(STATUS "  Local source missing; fetching: ${GIT_REPO}")
            
            # Commit hashes cannot use shallow clone reliably.
            string(LENGTH "${GIT_TAG}" TAG_LENGTH)
            string(REGEX MATCH "^[0-9a-f]+$" IS_HEX "${GIT_TAG}")
            
            # Detect a 40-character commit hash.
            if(TAG_LENGTH EQUAL 40 AND IS_HEX)
                message(STATUS "     version: commit hash [${GIT_TAG}], full clone")
                set(USE_SHALLOW FALSE)
            else()
                message(STATUS "     version: ${GIT_TAG}, shallow clone")
                set(USE_SHALLOW TRUE)
            endif()
            
            # FetchContent_Declare downloads dependency source when needed.
            
            # Temporarily apply the dependency-specific link mode.
            set(_SAVED_BUILD_SHARED_LIBS ${BUILD_SHARED_LIBS})
            set(BUILD_SHARED_LIBS ${_LIB_IS_SHARED} CACHE BOOL "" FORCE)
            
            FetchContent_Declare(
                ${DEP_NAME}
                GIT_REPOSITORY ${GIT_REPO}
                GIT_TAG ${GIT_TAG}
                GIT_SHALLOW ${USE_SHALLOW}
                GIT_PROGRESS TRUE
            )
            FetchContent_MakeAvailable(${DEP_NAME})
            
            # Restore the global setting after adding the dependency.
            set(BUILD_SHARED_LIBS ${_SAVED_BUILD_SHARED_LIBS} CACHE BOOL "" FORCE)
        endif()
    endif()
endmacro()

# ============================================
# Dependencies
# ============================================
# SDL3
find_or_fetch_dependency(
    SDL3
    SDL3
    "https://github.com/libsdl-org/SDL.git"
    "release-3.4.2"
    "external/SDL-release-3.4.2"
    AUTO  # Use the global BUILD_SHARED_LIBS setting.
)

# nlohmann-json (header-only library)
# FetchContent uses json internally, while find_package uses nlohmann_json.
find_or_fetch_dependency(
    json
    nlohmann_json
    "https://github.com/nlohmann/json.git"
    "v3.12.0"
    "external/json-3.12.0"
    STATIC  # Header-only; this does not affect its output.
)

# Project source files
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.cpp
)

if(WIN32)
    list(APPEND SOURCES ${CMAKE_SOURCE_DIR}/app_icon.rc)
endif()

# --- ImGui begin ---

# Keep ImGui source files grouped for easier maintenance.
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/external/imgui)
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    # Backend files
    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)

# Add ImGui and backend include directories.
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/app
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/entities
    ${CMAKE_SOURCE_DIR}/src/game
    ${CMAKE_SOURCE_DIR}/src/game/combat
    ${CMAKE_SOURCE_DIR}/src/game/rendering
    ${CMAKE_SOURCE_DIR}/src/game/scene
    ${CMAKE_SOURCE_DIR}/src/game/state
    ${CMAKE_SOURCE_DIR}/src/game/ui
    ${CMAKE_SOURCE_DIR}/src/render
    ${CMAKE_SOURCE_DIR}/src/resources
    ${CMAKE_SOURCE_DIR}/src/shop
    ${CMAKE_SOURCE_DIR}/src/systems
    ${CMAKE_SOURCE_DIR}/src/world
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# --- ImGui end ---


# ============================================
# Executable target
# ============================================

# Build the executable from project and ImGui sources.
add_executable(${TARGET} ${SOURCES} ${IMGUI_SOURCES})

# Link libraries
target_link_libraries(${TARGET}
                        SDL3::SDL3
                        nlohmann_json::nlohmann_json
                        $<$<PLATFORM_ID:Windows>:gdiplus>
                        )

# ============================================
# Compile options
# ============================================
# These options are set after add_executable so only the main target is affected.

if(MSVC)
    # Visual Studio: warnings plus UTF-8 source support.
    target_compile_options(${TARGET} PRIVATE /W4 /utf-8)
    # Keep a console window for debug output.
    target_link_options(${TARGET} PRIVATE "/SUBSYSTEM:CONSOLE")
elseif(WIN32 AND (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang"))
    # MinGW/Clang on Windows: use UTF-8 for input and execution charsets.
    target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Wpedantic -finput-charset=utf-8 -fexec-charset=utf-8)
else()
    # Non-Windows fallback.
    target_compile_options(${TARGET} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ============================================
# Pre-build setup
# ============================================

# The executable is under build/, so assets must be copied beside it.
file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/copy_assets_$<CONFIG>.cmake CONTENT "
# Generated asset copy script.
set(SOURCE_DIR \"${CMAKE_CURRENT_LIST_DIR}/assets\")
set(TARGET_DIR \"$<TARGET_FILE_DIR:${TARGET}>/assets\")

# Calculate source folder size.
file(GLOB_RECURSE SOURCE_FILES \"\${SOURCE_DIR}/*\")
set(SOURCE_SIZE 0)
foreach(FILE IN LISTS SOURCE_FILES)
    file(SIZE \"\${FILE}\" FILE_SIZE)
    math(EXPR SOURCE_SIZE \"\${SOURCE_SIZE} + \${FILE_SIZE}\")
endforeach()

# Calculate target folder size.
set(TARGET_SIZE 0)
if(EXISTS \"\${TARGET_DIR}\")
    file(GLOB_RECURSE TARGET_FILES \"\${TARGET_DIR}/*\")
    foreach(FILE IN LISTS TARGET_FILES)
        file(SIZE \"\${FILE}\" FILE_SIZE)
        math(EXPR TARGET_SIZE \"\${TARGET_SIZE} + \${FILE_SIZE}\")
    endforeach()
endif()

# Copy only when the total size differs.
if(NOT SOURCE_SIZE EQUAL TARGET_SIZE)
    file(REMOVE_RECURSE \"\${TARGET_DIR}\")
    file(COPY \"\${SOURCE_DIR}/\" DESTINATION \"\${TARGET_DIR}\")
    message(STATUS \"Updated assets folder (size: \${SOURCE_SIZE} bytes)\")
endif()
")

add_custom_command(TARGET ${TARGET} PRE_BUILD
    COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/copy_assets_$<CONFIG>.cmake
    COMMENT "Check and copy asset files"
)

# ============================================
# Post-build setup
# ============================================

# Windows builds need runtime DLLs copied beside the executable.
if(WIN32)
    message(STATUS "Configuring Windows runtime DLL detection and copy...")
    
    # CMake 3.21+ can detect target runtime DLLs.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.21)
        # file(GENERATE) expands generator expressions correctly.
        file(GENERATE OUTPUT ${CMAKE_BINARY_DIR}/copy_dlls_$<CONFIG>.cmake CONTENT "
# Generated DLL and PDB copy script.
set(DLL_LIST \"$<TARGET_RUNTIME_DLLS:${TARGET}>\")
set(TARGET_DIR \"$<TARGET_FILE_DIR:${TARGET}>\")

if(DLL_LIST)
    # Count files that actually need copying.
    set(COPIED_COUNT 0)
    set(COPIED_FILES \"\")
    
    foreach(DLL IN LISTS DLL_LIST)
        get_filename_component(DLL_NAME \"\${DLL}\" NAME)
        set(TARGET_DLL \"\${TARGET_DIR}/\${DLL_NAME}\")
        
        # Compare MD5 before copying.
        set(NEEDS_COPY FALSE)
        if(EXISTS \"\${TARGET_DLL}\")
            # Target exists; compare content hashes.
            file(MD5 \"\${DLL}\" SRC_MD5)
            file(MD5 \"\${TARGET_DLL}\" DST_MD5)
            if(NOT \"\${SRC_MD5}\" STREQUAL \"\${DST_MD5}\")
                set(NEEDS_COPY TRUE)
            endif()
        else()
            # Target is missing.
            set(NEEDS_COPY TRUE)
        endif()
        
        if(NEEDS_COPY)
            # Copy the DLL.
            execute_process(
                COMMAND \${CMAKE_COMMAND} -E copy_if_different \"\${DLL}\" \"\${TARGET_DIR}\"
                RESULT_VARIABLE COPY_RESULT
                OUTPUT_QUIET
                ERROR_QUIET
            )
            
            if(COPY_RESULT EQUAL 0)
                math(EXPR COPIED_COUNT \"\${COPIED_COUNT} + 1\")
                list(APPEND COPIED_FILES \"  - \${DLL_NAME}\")
            else()
                message(WARNING \"Failed to copy DLL: \${DLL}\")
            endif()
            
            # Copy the matching PDB if it exists.
            string(REGEX REPLACE \"\\\\.dll$\" \".pdb\" PDB_FILE \"\${DLL}\")
            if(EXISTS \"\${PDB_FILE}\")
                execute_process(
                    COMMAND \${CMAKE_COMMAND} -E copy_if_different \"\${PDB_FILE}\" \"\${TARGET_DIR}\"
                    OUTPUT_QUIET
                    ERROR_QUIET
                )
            endif()
        endif()
    endforeach()
    
    # Print details only when a copy happened.
    if(COPIED_COUNT GREATER 0)
        message(STATUS \"Updated \${COPIED_COUNT} runtime DLL(s):\")
        foreach(FILE IN LISTS COPIED_FILES)
            message(STATUS \"\${FILE}\")
        endforeach()
    endif()
    # Stay quiet when nothing changed.
else()
    # Print once for fully static builds.
    if(NOT EXISTS \"\${TARGET_DIR}/.dll_check_done\")
        message(STATUS \"No runtime DLL dependencies detected (fully static link)\")
        file(WRITE \"\${TARGET_DIR}/.dll_check_done\" \"checked\")
    endif()
endif()
")
        
        add_custom_command(TARGET ${TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/copy_dlls_$<CONFIG>.cmake
            COMMENT "Detect and copy runtime DLLs"
        )
        if(MINGW)
            get_filename_component(MINGW_BIN_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
            foreach(MINGW_RUNTIME_DLL
                    libstdc++-6.dll
                    libgcc_s_seh-1.dll
                    libwinpthread-1.dll)
                if(EXISTS "${MINGW_BIN_DIR}/${MINGW_RUNTIME_DLL}")
                    add_custom_command(TARGET ${TARGET} POST_BUILD
                        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                                "${MINGW_BIN_DIR}/${MINGW_RUNTIME_DLL}"
                                $<TARGET_FILE_DIR:${TARGET}>
                        COMMENT "Copying MinGW runtime ${MINGW_RUNTIME_DLL}"
                    )
                endif()
            endforeach()
        endif()
    else()
        message(WARNING "CMake version < 3.21 cannot automatically copy runtime DLLs.")
        message(WARNING "If shared libraries are used, copy DLLs to the executable directory manually.")
    endif()
endif()

# ============================================
# Configuration summary
# ============================================
message(STATUS "")
message(STATUS "==============================================")
message(STATUS "Project configuration complete.")
message(STATUS "  Target: ${TARGET}")
message(STATUS "  C++ standard: C++${CMAKE_CXX_STANDARD}")
# Show executable output directory.
if(CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    message(STATUS "  Executable output: ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
else()
    # Multi-config generators place executables in a config subdirectory.
    if(CMAKE_CONFIGURATION_TYPES)
        message(STATUS "  Executable output: ${CMAKE_BINARY_DIR}/<config> (Debug/Release)")
    else()
        message(STATUS "  Executable output: ${CMAKE_BINARY_DIR}")
    endif()
endif()
message(STATUS "  Dependency resolution: system package > local external source > online fetch")
if(BUILD_SHARED_LIBS)
    message(STATUS "  Default dependency link: shared")
else()
    message(STATUS "  Default dependency link: static")
endif()
if(WIN32)
    message(STATUS "  Runtime handling: detect and copy DLLs beside the executable")
    if(MSVC)
        message(STATUS "  Source encoding: UTF-8 (/utf-8)")
    endif()
elseif(APPLE)
    message(STATUS "  Runtime handling: RPATH (@executable_path)")
elseif(UNIX)
    message(STATUS "  Runtime handling: RPATH ($ORIGIN)")
endif()
message(STATUS "==============================================")
message(STATUS "")

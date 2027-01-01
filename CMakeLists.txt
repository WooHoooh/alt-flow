cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Apple: one universal macOS binary (arm64 for Apple Silicon, x86_64 for Intel), arm64 for iOS.
# This has to be set before project(); the other platforms ignore it.
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS")
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(AltFlow VERSION 2.17.0)

# every .cpp in src/ is built, so adding a file never needs a change here
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# the panel's look: buttons, sliders, themes, dialogs (header only)
add_subdirectory(external/afterflow-ui)
target_link_libraries(${PROJECT_NAME} afterflow_ui)

setup_geode_mod(${PROJECT_NAME})

# iOS: the loader dlopen()s the mod, so the dylib needs a code signature. Sign it ad-hoc during the
# build; a JIT-less install that needs its own certificate is re-signed with ZSign.
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR "${GEODE_TARGET_PLATFORM}" STREQUAL "iOS")
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND codesign --force --sign - "$<TARGET_FILE:${PROJECT_NAME}>"
        COMMENT "Signing the mod for iOS (the loader dlopen()s it, so it needs a signature)"
        VERBATIM
    )

    # The 2.2081 bindings call the fmod wrappers in the generated source for ios without pulling
    # in the fmod header, so that file does not compile there. Force the header in for them; the
    # geode 6.x bindings include it themselves.
    if (TARGET GeodeBindings AND GEODE_VERSION VERSION_LESS 6.0.0)
        target_compile_options(GeodeBindings PRIVATE "SHELL:-Xclang -include -Xclang fmod.hpp")
    endif()
endif()

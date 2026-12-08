cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if (APPLE)
    if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
        set(CMAKE_OSX_ARCHITECTURES "arm64")
    else()
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
    endif()
endif()
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(AltFlow VERSION 1.14.0)

# every .cpp in src/ is built, so adding a file never needs a change here
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})

# The SDK picks the platform it builds for, so ask it instead of guessing from the host
set(ALTFLOW_IOS OFF)
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR "${GEODE_TARGET_PLATFORM}" STREQUAL "iOS")
    set(ALTFLOW_IOS ON)
endif()

if (ALTFLOW_IOS)
    # The loader opens the mod with dlopen, and dyld only loads a dylib that carries a code
    # signature. Sign it ad-hoc here, so the file in the .geode is loadable as it is; players who
    # need it signed with their own certificate (the JIT-less install) re-sign it with ZSign.
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND codesign --force --sign - "$<TARGET_FILE:${PROJECT_NAME}>"
        COMMENT "Signing the mod for iOS (the loader dlopen()s it, so it needs a signature)"
        VERBATIM
    )

    # The 2.2081 bindings write the fmod wrappers into the generated source for ios, but nothing
    # in that file pulls in the fmod header, so the translation unit does not compile there. The
    # header is force included for the bindings instead. Only the geode 5.x line needs this; the
    # geode 6.x bindings include it themselves.
    if (TARGET GeodeBindings AND GEODE_VERSION AND GEODE_VERSION VERSION_LESS 6.0.0)
        if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
            target_compile_options(GeodeBindings PRIVATE
                "SHELL:-Xclang -include -Xclang fmod.hpp")
        else()
            target_compile_options(GeodeBindings PRIVATE "/FI\"fmod.hpp\"")
        endif()
    endif()
endif()

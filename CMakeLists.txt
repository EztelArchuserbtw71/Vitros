cmake_minimum_required(VERSION 3.16)
project(VIRTOS LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "VIRTOS targets Windows (Win32 console, CNG, urlmon).")
endif()

# Everything except main.cpp goes in a library so the self-test can link it too.
file(GLOB_RECURSE VIRTOS_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(virtos_core STATIC ${VIRTOS_SOURCES})
target_include_directories(virtos_core PUBLIC include)
target_compile_definitions(virtos_core PUBLIC WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00)  # Windows 10+ (BCryptHash)
target_link_libraries(virtos_core PUBLIC bcrypt urlmon ole32 uuid advapi32)

if(MSVC)
    target_compile_options(virtos_core PUBLIC /W4 /permissive- /utf-8 /EHsc)
else()
    target_compile_options(virtos_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(virtos main.cpp)
target_link_libraries(virtos PRIVATE virtos_core)

add_executable(virtos_selftest tests/selftest.cpp)
target_link_libraries(virtos_selftest PRIVATE virtos_core)

if(MINGW)
    # Static runtime so virtos.exe runs outside the MSYS2 shell.
    target_link_options(virtos PRIVATE -static)
    target_link_options(virtos_selftest PRIVATE -static)
endif()

enable_testing()
add_test(NAME selftest COMMAND virtos_selftest)

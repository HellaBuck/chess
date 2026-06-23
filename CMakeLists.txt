cmake_minimum_required(VERSION 3.16)
project(Chess CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

file(GLOB_RECURSE SOURCES src/*.cpp)
add_executable(Chess ${SOURCES})
target_include_directories(Chess PRIVATE include)
target_link_libraries(Chess PRIVATE sfml-graphics sfml-window sfml-system)

if(MSVC)
    target_compile_options(Chess PRIVATE /utf-8)
endif()

if(WIN32)
    add_custom_command(TARGET Chess POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:Chess>/assets"
    )
endif()

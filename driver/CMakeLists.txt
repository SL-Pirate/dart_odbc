cmake_minimum_required(VERSION 4.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

project(dart_odbc_driver)

file(GLOB_RECURSE sources src/*.cpp)
add_library(dart_odbc_driver SHARED ${sources})

find_package(ODBC REQUIRED)

FetchContent_Declare(
        glaze
        GIT_REPOSITORY https://github.com/stephenberry/glaze.git
        GIT_TAG main
        GIT_SHALLOW TRUE
        EXCLUDE_FROM_ALL
)

FetchContent_MakeAvailable(glaze)

target_include_directories(dart_odbc_driver PUBLIC include)
target_link_libraries(dart_odbc_driver PRIVATE
        ODBC::ODBC
        glaze::glaze
)

add_executable(playground EXCLUDE_FROM_ALL playground.cpp)
target_link_libraries(playground PRIVATE dart_odbc_driver)

install(TARGETS dart_odbc_driver
  RUNTIME DESTINATION lib
  LIBRARY DESTINATION lib
)

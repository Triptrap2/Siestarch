cmake_minimum_required(VERSION 3.20)
project(SiestaArchive VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(archiver
    src/archive.cpp
    src/crc32.cpp
    src/huffman.cpp
)
target_include_directories(archiver PUBLIC include)
target_compile_options(archiver PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive-> $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>)

add_executable(siestarch src/main.cpp)
target_link_libraries(siestarch PRIVATE archiver)
if(MINGW)
  # Make the distributed executable independent of MinGW's C++ runtime DLLs.
  target_link_options(siestarch PRIVATE -static -static-libgcc -static-libstdc++)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(archive_smoke tests/archive_smoke.cpp)
  target_link_libraries(archive_smoke PRIVATE archiver)
  add_test(NAME archive_smoke COMMAND archive_smoke)
endif()

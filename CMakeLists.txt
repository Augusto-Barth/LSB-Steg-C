cmake_minimum_required(VERSION 3.16)
project(LSBStegC VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PNG REQUIRED)

add_executable(lsbStegDiffuse
  src/lsbStegDiffuse.c
  src/image.c
  src/payload.c
  src/utils.c
)
target_include_directories(lsbStegDiffuse PRIVATE include)
target_link_libraries(lsbStegDiffuse PRIVATE PNG::PNG)

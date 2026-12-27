cmake_minimum_required(VERSION 3.14)
project(Lesson35_Practice)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include_directories("${CMAKE_CURRENT_SOURCE_DIR}/fail h")

add_executable(Lesson35_Practice "${CMAKE_CURRENT_SOURCE_DIR}/fail cpp/topk_words.cpp" "fail h/main.h"  )


if (MSVC)
   
else()

endif()
cmake_minimum_required(VERSION 3.7.2)
project(otus_cpp_homework8)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

add_executable(topk_words topk_words.cpp text_chunked.cpp)

if (MSVC)
    target_compile_options(topk_words PUBLIC /W4)
else ()
    target_compile_options(topk_words PUBLIC -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion)
endif ()
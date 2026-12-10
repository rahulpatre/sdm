cmake_minimum_required(VERSION 3.15)
project(sdmv1)

find_package(CURL REQUIRED)

include_directories(include)

add_executable(sdm
    src/test.cpp
    src/main.cpp
)


target_link_libraries(sdm PRIVATE CURL::libcurl)
cmake_minimum_required(VERSION 3.15)
project(sdmv1)

find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)

include_directories(include)

add_executable(sdm
    src/sdm/requests.cpp
    src/sdm/main.cpp
    src/sdm/hash.cpp
)

add_executable(coordinator
    src/coordinator/tracker.cpp
)

target_link_libraries(sdm PRIVATE CURL::libcurl)
# target_link_libraries(coordinator PRIVATE CURL::libcurl)
target_link_libraries(sdm PRIVATE OpenSSL::Crypto)
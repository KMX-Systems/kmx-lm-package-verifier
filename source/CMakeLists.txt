cmake_minimum_required(VERSION 3.25)
project(MintChecksumVerifier VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
find_package(ZLIB REQUIRED)

add_executable(mint_verifier
    src/main.cpp
    src/kmx/lm/package_verifier/application.cpp
    src/kmx/lm/package_verifier/http_client.cpp
    src/kmx/lm/package_verifier/mirror_finder.cpp
    src/kmx/lm/package_verifier/package_downloader.cpp
    src/kmx/lm/package_verifier/package_parser.cpp
    src/kmx/lm/package_verifier/checksum_comparator.cpp
)

target_include_directories(mint_verifier PRIVATE inc)
target_link_libraries(mint_verifier PRIVATE Threads::Threads ZLIB::ZLIB)
target_compile_options(mint_verifier PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O2>
)

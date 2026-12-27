cmake_minimum_required(VERSION 3.20)
project(PixelForgeBackend VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

find_package(Threads REQUIRED)
find_package(Boost 1.83 QUIET)
find_package(nlohmann_json 3.11.3 QUIET)

if(Boost_FOUND)
    message(STATUS "Boost found: ${Boost_VERSION} (Beast/Asio headers available)")
else()
    message(STATUS "Boost not found; using native C++17 socket HTTP/1.1 foundation transport")
endif()

if(nlohmann_json_FOUND)
    message(STATUS "nlohmann_json found: ${nlohmann_json_VERSION}")
else()
    message(STATUS "nlohmann_json not found; using built-in strict JSON syntax validator for M04")
endif()

add_library(pixelforge_core STATIC
    src/core/Config.cpp
    src/core/Logger.cpp
    src/core/Application.cpp
    src/middleware/CorsMiddleware.cpp
    src/middleware/ValidationMiddleware.cpp
    src/server/Router.cpp
    src/server/HttpServer.cpp
)

target_include_directories(pixelforge_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(pixelforge_core PUBLIC /W4 /permissive-)
else()
    target_compile_options(pixelforge_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

if(Boost_FOUND)
    target_compile_definitions(pixelforge_core PUBLIC PIXELFORGE_HAS_BOOST_BEAST=1)
    target_include_directories(pixelforge_core PUBLIC ${Boost_INCLUDE_DIRS})
endif()

if(nlohmann_json_FOUND)
    target_compile_definitions(pixelforge_core PUBLIC PIXELFORGE_HAS_NLOHMANN_JSON=1)
    target_link_libraries(pixelforge_core PUBLIC nlohmann_json::nlohmann_json)
endif()

if(WIN32)
    target_link_libraries(pixelforge_core PUBLIC ws2_32)
endif()
target_link_libraries(pixelforge_core PUBLIC Threads::Threads)

add_executable(pixelforge_server
    src/main.cpp
)
target_link_libraries(pixelforge_server PRIVATE pixelforge_core)

add_executable(pixelforge_m04_tests
    tests/api/m04_foundation_test.cpp
)
target_link_libraries(pixelforge_m04_tests PRIVATE pixelforge_core)

add_test(NAME m04_foundation COMMAND pixelforge_m04_tests)

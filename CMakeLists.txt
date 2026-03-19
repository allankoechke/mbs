cmake_minimum_required(VERSION 3.16)
project(mantis-script LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.5.2
)
FetchContent_MakeAvailable(nlohmann_json Catch2)
add_library(mantis_script STATIC
  src/lexer.cpp
  src/parser.cpp
  src/evaluator.cpp
  src/script.cpp
)
target_include_directories(mantis_script
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_link_libraries(mantis_script PUBLIC nlohmann_json::nlohmann_json)


add_executable(mbs-example examples/main.cpp)
target_link_libraries(mbs-example PUBLIC mantis_script)

add_executable(mantis_tests
  tests/test_script.cpp
  tests/test_extended.cpp
)
target_link_libraries(mantis_tests PRIVATE mantis_script Catch2::Catch2WithMain)
include(CTest)
add_test(NAME mantis_tests COMMAND $<TARGET_FILE:mantis_tests>)

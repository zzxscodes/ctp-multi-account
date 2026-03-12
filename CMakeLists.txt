cmake_minimum_required(VERSION 3.14)
project(ctp_multi_account VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CTP_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ctp" CACHE PATH "CTP SDK root")
set(CTP_USE_STUB TRUE CACHE BOOL "Use CTP stub when SDK not found")

find_package(spdlog QUIET)
if(NOT spdlog_FOUND)
  include(FetchContent)
  FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG       v1.11.0
  )
  set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "" FORCE)
  set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(spdlog)
endif()

add_subdirectory(ctp_stub)
add_subdirectory(src)

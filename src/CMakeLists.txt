set(COMMON_SOURCES
  common/logging.cpp
  common/protocol.cpp
  common/config.cpp
)
add_library(ctp_common STATIC ${COMMON_SOURCES})
target_include_directories(ctp_common PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(ctp_common PUBLIC spdlog::spdlog)

set_target_properties(ctp_common PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

add_executable(ctp_server
  server/main.cpp
  server/tcp_server.cpp
  server/session.cpp
  server/server_app.cpp
  server/ctp_md_adapter.cpp
  server/ctp_trader_adapter.cpp
)
target_include_directories(ctp_server PRIVATE ${CMAKE_SOURCE_DIR}/include)
if(CTP_USE_STUB)
  target_compile_definitions(ctp_server PRIVATE CTP_MULTI_USE_STUB=1)
  target_include_directories(ctp_server PRIVATE ${CMAKE_SOURCE_DIR}/ctp_stub)
  target_link_libraries(ctp_server PRIVATE ctp_common ctp_stub)
else()
  target_include_directories(ctp_server PRIVATE ${CTP_SDK_DIR}/include)
  target_link_directories(ctp_server PRIVATE ${CTP_SDK_DIR}/lib)
  target_link_libraries(ctp_server PRIVATE ctp_common thosttraderapi_se thostmduserapi_se dl pthread)
  set_target_properties(ctp_server PROPERTIES
    BUILD_RPATH "${CTP_SDK_DIR}/lib"
    INSTALL_RPATH "${CTP_SDK_DIR}/lib"
  )
endif()

add_executable(ctp_client
  client/main.cpp
)
target_include_directories(ctp_client PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(ctp_client PRIVATE ctp_common)

set_target_properties(ctp_server PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)
set_target_properties(ctp_client PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

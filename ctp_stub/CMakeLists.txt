# Stub implementation of CTP API for building without SDK.
# Replace with real CTP SDK (SimNow) for live/testnet.
add_library(ctp_stub STATIC
  ctp_md_api.h
  ctp_trader_api.h
  ctp_md_spi.cpp
  ctp_trader_spi.cpp
)
target_include_directories(ctp_stub PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ctp_stub PUBLIC spdlog::spdlog)

#ifndef CTP_MULTI_ACCOUNT_PROTOCOL_H
#define CTP_MULTI_ACCOUNT_PROTOCOL_H

#include <cstdint>
#include <string>
#include <vector>

namespace ctp {
namespace protocol {

enum class MsgType : uint16_t {
  LoginReq       = 1,
  OrderReq       = 2,
  CancelReq      = 6,
  QueryReq       = 3,
  ControlReq     = 4,
  SubMarketData  = 5,
  LoginRsp       = 101,
  OrderRsp       = 102,
  CancelRsp      = 107,
  QueryRsp       = 103,
  ControlRsp     = 104,
  MarketData     = 105,
  ErrorNotify    = 106,
  Ping           = 200,
  Pong           = 201,
};

constexpr uint32_t kHeaderSize = 8;
constexpr uint32_t kMaxBodySize = 1024 * 1024;

struct Message {
  MsgType type{MsgType::Ping};
  std::vector<char> body;

  std::vector<char> encode() const;
  static bool decode(const char* data, uint32_t len, Message& out);
};

struct LoginReqBody {
  std::string broker_id;
  std::string user_id;
  std::string password;
  std::string app_id;
  std::string auth_code;
  std::string front_md;
  std::string front_trade;
};
struct LoginRspBody {
  int32_t error_id{0};
  std::string error_msg;
  std::string user_id;
  std::string trading_day;
};

struct OrderReqBody {
  std::string user_id;
  std::string instrument_id;
  std::string exchange_id;
  char direction{'1'};
  char offset_flag{'0'};
  double price{0};
  int32_t volume{0};
  std::string order_ref;
};
struct OrderRspBody {
  int32_t error_id{0};
  std::string error_msg;
  std::string order_ref;
  std::string order_sys_id;
  int32_t order_status{0};
};

struct CancelReqBody {
  std::string user_id;
  std::string exchange_id;
  std::string instrument_id;
  std::string order_ref;
  std::string order_sys_id;
};
struct CancelRspBody {
  int32_t error_id{0};
  std::string error_msg;
  std::string order_ref;
  std::string order_sys_id;
};

enum class QueryType : uint8_t {
  QryInstrument = 1,
  QryTradingAccount = 2,
  QryInvestorPosition = 3,
  QryOrder = 4,
  QryTrade = 5,
};
struct QueryReqBody {
  std::string user_id;
  QueryType query_type{QueryType::QryTradingAccount};
  std::string instrument_id;
};
struct QueryRspBody {
  int32_t error_id{0};
  std::string error_msg;
  QueryType query_type{QueryType::QryTradingAccount};
  std::string payload;
};

enum class ControlType : uint8_t {
  DisconnectAccount = 1,
  ShutdownServer    = 2,
};
struct ControlReqBody {
  std::string user_id;
  ControlType control_type{ControlType::DisconnectAccount};
};
struct ControlRspBody {
  int32_t error_id{0};
  std::string error_msg;
  ControlType control_type{ControlType::DisconnectAccount};
};

struct SubMarketDataReqBody {
  std::string user_id;  // optional (for per-user routing)
  std::vector<std::string> instruments;
};

struct MarketDataBody {
  std::string instrument_id;
  std::string exchange_id;
  double last_price{0};
  double bid_price1{0};
  int32_t bid_volume1{0};
  double ask_price1{0};
  int32_t ask_volume1{0};
  std::string update_time;
  int32_t update_millisec{0};
};

void serialize_login_req(const LoginReqBody& b, std::vector<char>& out);
bool deserialize_login_req(const char* data, size_t len, LoginReqBody& out);
void serialize_login_rsp(const LoginRspBody& b, std::vector<char>& out);
bool deserialize_login_rsp(const char* data, size_t len, LoginRspBody& out);

void serialize_order_req(const OrderReqBody& b, std::vector<char>& out);
bool deserialize_order_req(const char* data, size_t len, OrderReqBody& out);
void serialize_order_rsp(const OrderRspBody& b, std::vector<char>& out);
bool deserialize_order_rsp(const char* data, size_t len, OrderRspBody& out);

void serialize_cancel_req(const CancelReqBody& b, std::vector<char>& out);
bool deserialize_cancel_req(const char* data, size_t len, CancelReqBody& out);
void serialize_cancel_rsp(const CancelRspBody& b, std::vector<char>& out);
bool deserialize_cancel_rsp(const char* data, size_t len, CancelRspBody& out);

void serialize_query_req(const QueryReqBody& b, std::vector<char>& out);
bool deserialize_query_req(const char* data, size_t len, QueryReqBody& out);
void serialize_query_rsp(const QueryRspBody& b, std::vector<char>& out);
bool deserialize_query_rsp(const char* data, size_t len, QueryRspBody& out);

void serialize_control_req(const ControlReqBody& b, std::vector<char>& out);
bool deserialize_control_req(const char* data, size_t len, ControlReqBody& out);
void serialize_control_rsp(const ControlRspBody& b, std::vector<char>& out);
bool deserialize_control_rsp(const char* data, size_t len, ControlRspBody& out);

void serialize_sub_md_req(const SubMarketDataReqBody& b, std::vector<char>& out);
bool deserialize_sub_md_req(const char* data, size_t len, SubMarketDataReqBody& out);
void serialize_market_data(const MarketDataBody& b, std::vector<char>& out);
bool deserialize_market_data(const char* data, size_t len, MarketDataBody& out);

}  // namespace protocol
}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_PROTOCOL_H

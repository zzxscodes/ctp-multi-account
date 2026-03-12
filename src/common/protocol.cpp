#include "ctp_multi_account/protocol.h"
#include <cstring>
#include <algorithm>

namespace ctp {
namespace protocol {

namespace {

inline void write_u32(char* p, uint32_t v) {
  p[0] = (v >> 0) & 0xff;
  p[1] = (v >> 8) & 0xff;
  p[2] = (v >> 16) & 0xff;
  p[3] = (v >> 24) & 0xff;
}
inline void write_u16(char* p, uint16_t v) {
  p[0] = (v >> 0) & 0xff;
  p[1] = (v >> 8) & 0xff;
}
inline uint32_t read_u32(const char* p) {
  return (uint32_t)(unsigned char)p[0] | ((uint32_t)(unsigned char)p[1] << 8) |
         ((uint32_t)(unsigned char)p[2] << 16) | ((uint32_t)(unsigned char)p[3] << 24);
}
inline uint16_t read_u16(const char* p) {
  return (uint16_t)(unsigned char)p[0] | ((uint16_t)(unsigned char)p[1] << 8);
}

void write_str(std::vector<char>& out, const std::string& s) {
  uint32_t n = static_cast<uint32_t>(s.size());
  out.push_back((n >> 0) & 0xff);
  out.push_back((n >> 8) & 0xff);
  out.push_back((n >> 16) & 0xff);
  out.push_back((n >> 24) & 0xff);
  out.insert(out.end(), s.begin(), s.end());
}
bool read_str(const char*& data, size_t& len, std::string& s) {
  if (len < 4) return false;
  uint32_t n = read_u32(data);
  data += 4; len -= 4;
  if (len < n) return false;
  s.assign(data, n);
  data += n; len -= n;
  return true;
}

}  // namespace

std::vector<char> Message::encode() const {
  uint32_t total = kHeaderSize + static_cast<uint32_t>(body.size());
  if (total > kMaxBodySize + kHeaderSize) return {};
  std::vector<char> out(total);
  write_u32(out.data(), total);
  write_u16(out.data() + 4, static_cast<uint16_t>(type));
  std::memcpy(out.data() + kHeaderSize, body.data(), body.size());
  return out;
}

bool Message::decode(const char* data, uint32_t len, Message& out) {
  if (len < kHeaderSize) return false;
  uint32_t total = read_u32(data);
  if (total < kHeaderSize || total > len) return false;
  out.type = static_cast<MsgType>(read_u16(data + 4));
  out.body.assign(data + kHeaderSize, data + total);
  return true;
}

#define SER_STR(f) write_str(out, b.f)
#define DES_STR(f) if (!read_str(data, len, out.f)) return false

void serialize_login_req(const LoginReqBody& b, std::vector<char>& out) {
  out.clear();
  SER_STR(broker_id);
  SER_STR(user_id);
  SER_STR(password);
  SER_STR(app_id);
  SER_STR(auth_code);
  SER_STR(front_md);
  SER_STR(front_trade);
}
bool deserialize_login_req(const char* data, size_t len, LoginReqBody& out) {
  DES_STR(broker_id);
  DES_STR(user_id);
  DES_STR(password);
  DES_STR(app_id);
  DES_STR(auth_code);
  DES_STR(front_md);
  DES_STR(front_trade);
  return true;
}

void serialize_login_rsp(const LoginRspBody& b, std::vector<char>& out) {
  out.clear();
  out.reserve(64);
  char buf[4];
  write_u32(buf, static_cast<uint32_t>(b.error_id));
  out.insert(out.end(), buf, buf + 4);
  write_str(out, b.error_msg);
  write_str(out, b.user_id);
  write_str(out, b.trading_day);
}
bool deserialize_login_rsp(const char* data, size_t len, LoginRspBody& out) {
  if (len < 4) return false;
  out.error_id = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  DES_STR(error_msg);
  DES_STR(user_id);
  DES_STR(trading_day);
  return true;
}

void serialize_order_req(const OrderReqBody& b, std::vector<char>& out) {
  out.clear();
  write_str(out, b.user_id);
  write_str(out, b.instrument_id);
  write_str(out, b.exchange_id);
  out.push_back(b.direction);
  out.push_back(b.offset_flag);
  out.resize(out.size() + 8);
  std::memcpy(out.data() + out.size() - 8, &b.price, 8);
  out.resize(out.size() + 4);
  write_u32(out.data() + out.size() - 4, static_cast<uint32_t>(b.volume));
  write_str(out, b.order_ref);
}
bool deserialize_order_req(const char* data, size_t len, OrderReqBody& out) {
  DES_STR(user_id);
  DES_STR(instrument_id);
  DES_STR(exchange_id);
  if (len < 2) return false;
  out.direction = data[0]; out.offset_flag = data[1];
  data += 2; len -= 2;
  if (len < 12) return false;
  std::memcpy(&out.price, data, 8);
  out.volume = static_cast<int32_t>(read_u32(data + 8));
  data += 12; len -= 12;
  DES_STR(order_ref);
  return true;
}

void serialize_order_rsp(const OrderRspBody& b, std::vector<char>& out) {
  out.clear();
  char buf[4];
  write_u32(buf, static_cast<uint32_t>(b.error_id));
  out.insert(out.end(), buf, buf + 4);
  write_str(out, b.error_msg);
  write_str(out, b.order_ref);
  write_str(out, b.order_sys_id);
  out.resize(out.size() + 4);
  write_u32(out.data() + out.size() - 4, static_cast<uint32_t>(b.order_status));
}
bool deserialize_order_rsp(const char* data, size_t len, OrderRspBody& out) {
  if (len < 4) return false;
  out.error_id = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  DES_STR(error_msg);
  DES_STR(order_ref);
  DES_STR(order_sys_id);
  if (len < 4) return false;
  out.order_status = static_cast<int32_t>(read_u32(data));
  return true;
}

void serialize_cancel_req(const CancelReqBody& b, std::vector<char>& out) {
  out.clear();
  write_str(out, b.user_id);
  write_str(out, b.exchange_id);
  write_str(out, b.instrument_id);
  write_str(out, b.order_ref);
  write_str(out, b.order_sys_id);
}

bool deserialize_cancel_req(const char* data, size_t len, CancelReqBody& out) {
  if (!read_str(data, len, out.user_id)) return false;
  if (!read_str(data, len, out.exchange_id)) return false;
  if (!read_str(data, len, out.instrument_id)) return false;
  if (!read_str(data, len, out.order_ref)) return false;
  if (!read_str(data, len, out.order_sys_id)) return false;
  return true;
}

void serialize_cancel_rsp(const CancelRspBody& b, std::vector<char>& out) {
  out.clear();
  char buf[4];
  write_u32(buf, static_cast<uint32_t>(b.error_id));
  out.insert(out.end(), buf, buf + 4);
  write_str(out, b.error_msg);
  write_str(out, b.order_ref);
  write_str(out, b.order_sys_id);
}

bool deserialize_cancel_rsp(const char* data, size_t len, CancelRspBody& out) {
  if (len < 4) return false;
  out.error_id = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  if (!read_str(data, len, out.error_msg)) return false;
  if (!read_str(data, len, out.order_ref)) return false;
  if (!read_str(data, len, out.order_sys_id)) return false;
  return true;
}

void serialize_query_req(const QueryReqBody& b, std::vector<char>& out) {
  out.clear();
  SER_STR(user_id);
  out.push_back(static_cast<char>(b.query_type));
  SER_STR(instrument_id);
}
bool deserialize_query_req(const char* data, size_t len, QueryReqBody& out) {
  DES_STR(user_id);
  if (len < 1) return false;
  out.query_type = static_cast<QueryType>(data[0]);
  data += 1; len -= 1;
  DES_STR(instrument_id);
  return true;
}

void serialize_query_rsp(const QueryRspBody& b, std::vector<char>& out) {
  out.clear();
  char buf[4];
  write_u32(buf, static_cast<uint32_t>(b.error_id));
  out.insert(out.end(), buf, buf + 4);
  write_str(out, b.error_msg);
  out.push_back(static_cast<char>(b.query_type));
  write_str(out, b.payload);
}
bool deserialize_query_rsp(const char* data, size_t len, QueryRspBody& out) {
  if (len < 4) return false;
  out.error_id = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  DES_STR(error_msg);
  if (len < 1) return false;
  out.query_type = static_cast<QueryType>(data[0]);
  data += 1; len -= 1;
  DES_STR(payload);
  return true;
}

void serialize_control_req(const ControlReqBody& b, std::vector<char>& out) {
  out.clear();
  SER_STR(user_id);
  out.push_back(static_cast<char>(b.control_type));
}
bool deserialize_control_req(const char* data, size_t len, ControlReqBody& out) {
  DES_STR(user_id);
  if (len < 1) return false;
  out.control_type = static_cast<ControlType>(data[0]);
  return true;
}

void serialize_control_rsp(const ControlRspBody& b, std::vector<char>& out) {
  out.clear();
  char buf[4];
  write_u32(buf, static_cast<uint32_t>(b.error_id));
  out.insert(out.end(), buf, buf + 4);
  write_str(out, b.error_msg);
  out.push_back(static_cast<char>(b.control_type));
}
bool deserialize_control_rsp(const char* data, size_t len, ControlRspBody& out) {
  if (len < 4) return false;
  out.error_id = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  DES_STR(error_msg);
  if (len < 1) return false;
  out.control_type = static_cast<ControlType>(data[0]);
  return true;
}

#if 1
// ---------- SubMarketData / MarketData ----------

void serialize_sub_md_req(const SubMarketDataReqBody& b, std::vector<char>& out) {
  out.clear();
  write_str(out, b.user_id);
  char buf[4];
  write_u32(buf, static_cast<uint32_t>(b.instruments.size()));
  out.insert(out.end(), buf, buf + 4);
  for (const auto& s : b.instruments) write_str(out, s);
}

bool deserialize_sub_md_req(const char* data, size_t len, SubMarketDataReqBody& out) {
  out.instruments.clear();
  if (!read_str(data, len, out.user_id)) return false;
  if (len < 4) return false;
  uint32_t n = read_u32(data);
  data += 4; len -= 4;
  if (n > 10000) return false;
  out.instruments.reserve(n);
  for (uint32_t i = 0; i < n; ++i) {
    std::string s;
    if (!read_str(data, len, s)) return false;
    out.instruments.push_back(std::move(s));
  }
  return true;
}

void serialize_market_data(const MarketDataBody& b, std::vector<char>& out) {
  out.clear();
  write_str(out, b.instrument_id);
  write_str(out, b.exchange_id);
  out.resize(out.size() + 8);
  std::memcpy(out.data() + out.size() - 8, &b.last_price, 8);
  out.resize(out.size() + 8);
  std::memcpy(out.data() + out.size() - 8, &b.bid_price1, 8);
  out.resize(out.size() + 4);
  write_u32(out.data() + out.size() - 4, static_cast<uint32_t>(b.bid_volume1));
  out.resize(out.size() + 8);
  std::memcpy(out.data() + out.size() - 8, &b.ask_price1, 8);
  out.resize(out.size() + 4);
  write_u32(out.data() + out.size() - 4, static_cast<uint32_t>(b.ask_volume1));
  write_str(out, b.update_time);
  out.resize(out.size() + 4);
  write_u32(out.data() + out.size() - 4, static_cast<uint32_t>(b.update_millisec));
}

bool deserialize_market_data(const char* data, size_t len, MarketDataBody& out) {
  if (!read_str(data, len, out.instrument_id)) return false;
  if (!read_str(data, len, out.exchange_id)) return false;
  if (len < 8) return false;
  std::memcpy(&out.last_price, data, 8);
  data += 8; len -= 8;
  if (len < 8) return false;
  std::memcpy(&out.bid_price1, data, 8);
  data += 8; len -= 8;
  if (len < 4) return false;
  out.bid_volume1 = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  if (len < 8) return false;
  std::memcpy(&out.ask_price1, data, 8);
  data += 8; len -= 8;
  if (len < 4) return false;
  out.ask_volume1 = static_cast<int32_t>(read_u32(data));
  data += 4; len -= 4;
  if (!read_str(data, len, out.update_time)) return false;
  if (len < 4) return false;
  out.update_millisec = static_cast<int32_t>(read_u32(data));
  return true;
}
#endif

#undef SER_STR
#undef DES_STR

}  // namespace protocol
}  // namespace ctp

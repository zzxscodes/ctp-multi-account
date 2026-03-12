#include "ctp_multi_account/ctp_md_adapter.h"
#include "ctp_multi_account/logging.h"
#include <cstring>
#include <thread>

namespace ctp {
namespace server {

CtpMdAdapter::CtpMdAdapter(const std::string& front_md) : front_md_(front_md) {}

CtpMdAdapter::~CtpMdAdapter() {
  shutdown();
}

void CtpMdAdapter::init() {
  if (api_) return;
  api_ = CThostFtdcMdApi::CreateFtdcMdApi("flow_md", false);
  api_->RegisterSpi(this);
  std::vector<char> buf(front_md_.begin(), front_md_.end());
  buf.push_back('\0');
  api_->RegisterFront(buf.data());
  api_->Init();
  CTP_LOG_INFO("CTP MD Init, front={}", front_md_);
}

void CtpMdAdapter::shutdown() {
  if (!api_) return;
  api_->Release();
  api_ = nullptr;
  connected_ = false;
  logged_in_ = false;
  CTP_LOG_INFO("CTP MD shutdown");
}

int CtpMdAdapter::subscribe(const std::vector<std::string>& instruments) {
  if (!api_) return -1;
  std::vector<char*> ptrs;
  std::vector<std::vector<char>> storage;
  for (const auto& s : instruments) {
    storage.emplace_back(s.begin(), s.end());
    storage.back().push_back('\0');
    ptrs.push_back(storage.back().data());
  }
  if (ptrs.empty()) return 0;
  return api_->SubscribeMarketData(ptrs.data(), static_cast<int>(ptrs.size()));
}

int CtpMdAdapter::login(const std::string& broker_id, const std::string& user_id, const std::string& password) {
  if (!api_) return -1;
  CThostFtdcReqUserLoginField login{};
  std::memset(&login, 0, sizeof(login));
  std::strncpy(login.BrokerID, broker_id.c_str(), sizeof(login.BrokerID) - 1);
  std::strncpy(login.UserID, user_id.c_str(), sizeof(login.UserID) - 1);
  std::strncpy(login.Password, password.c_str(), sizeof(login.Password) - 1);
  return api_->ReqUserLogin(&login, 1);
}

void CtpMdAdapter::OnFrontConnected() {
  connected_ = true;
  CTP_LOG_INFO("CTP MD OnFrontConnected");
}

void CtpMdAdapter::OnFrontDisconnected(int nReason) {
  connected_ = false;
  logged_in_ = false;
  CTP_LOG_WARN("CTP MD OnFrontDisconnected reason={}", nReason);
}

void CtpMdAdapter::OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin,
                                  CThostFtdcRspInfoField* pRspInfo,
                                  int nRequestID,
                                  bool bIsLast) {
  (void)pRspUserLogin; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  logged_in_ = true;
  CTP_LOG_INFO("CTP MD OnRspUserLogin");
}

void CtpMdAdapter::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData) {
  if (!pDepthMarketData) return;
  if (md_cb_) md_cb_(*pDepthMarketData);
}

void CtpMdAdapter::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast) {
  (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  CTP_LOG_WARN("CTP MD OnRspError");
}

}  // namespace server
}  // namespace ctp

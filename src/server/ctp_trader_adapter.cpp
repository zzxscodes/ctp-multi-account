#include "ctp_multi_account/ctp_trader_adapter.h"
#include "ctp_multi_account/logging.h"
#include <cstring>
#include <vector>
#include <sstream>

namespace ctp {
namespace server {

protocol::OrderRspBody CtpTraderAdapter::make_order_rsp_from_rspinfo(CThostFtdcRspInfoField* info) {
  protocol::OrderRspBody rsp;
  if (!info) return rsp;
  rsp.error_id = info->ErrorID;
  rsp.error_msg = info->ErrorMsg;
  return rsp;
}

protocol::CancelRspBody CtpTraderAdapter::make_cancel_rsp_from_rspinfo(CThostFtdcRspInfoField* info) {
  protocol::CancelRspBody rsp;
  if (!info) return rsp;
  rsp.error_id = info->ErrorID;
  rsp.error_msg = info->ErrorMsg;
  return rsp;
}

std::string CtpTraderAdapter::json_escape(const char* s) {
  if (!s) return "";
  std::string out;
  for (const char* p = s; *p; ++p) {
    char c = *p;
    if (c == '\\' || c == '\"') { out.push_back('\\'); out.push_back(c); }
    else if (c == '\n') out += "\\\\n";
    else if (c == '\r') out += "\\\\r";
    else if (c == '\t') out += "\\\\t";
    else out.push_back(c);
  }
  return out;
}

CtpTraderAdapter::CtpTraderAdapter(const std::string& front_trade,
                                   const std::string& broker_id,
                                   const std::string& user_id,
                                   const std::string& password,
                                   const std::string& app_id,
                                   const std::string& auth_code)
    : front_trade_(front_trade),
      broker_id_(broker_id),
      user_id_(user_id),
      password_(password),
      app_id_(app_id),
      auth_code_(auth_code) {}

CtpTraderAdapter::~CtpTraderAdapter() {
  shutdown();
}

void CtpTraderAdapter::init() {
  if (api_) return;
  api_ = CThostFtdcTraderApi::CreateFtdcTraderApi("flow_trade");
  api_->RegisterSpi(this);
  std::vector<char> buf(front_trade_.begin(), front_trade_.end());
  buf.push_back('\0');
  api_->RegisterFront(buf.data());
  api_->Init();
  CTP_LOG_INFO("CTP Trader Init user_id={} front={}", user_id_, front_trade_);
}

void CtpTraderAdapter::shutdown() {
  if (!api_) return;
  api_->Release();
  api_ = nullptr;
  connected_ = false;
  logged_in_ = false;
  CTP_LOG_INFO("CTP Trader shutdown user_id={}", user_id_);
}

int CtpTraderAdapter::send_order(const protocol::OrderReqBody& req, OrderRspCallback cb) {
  if (!api_ || !logged_in_) return -1;
  order_rsp_cb_ = std::move(cb);
  int req_id = next_req_id_++;

  CThostFtdcInputOrderField o{};
  std::memset(&o, 0, sizeof(o));
  std::strncpy(o.BrokerID, broker_id_.c_str(), sizeof(o.BrokerID) - 1);
  std::strncpy(o.InvestorID, user_id_.c_str(), sizeof(o.InvestorID) - 1);
  std::strncpy(o.InstrumentID, req.instrument_id.c_str(), sizeof(o.InstrumentID) - 1);
  if (!req.exchange_id.empty()) std::strncpy(o.ExchangeID, req.exchange_id.c_str(), sizeof(o.ExchangeID) - 1);

  // Basic order flags (most futures): Limit + Day + AV
  o.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
  o.TimeCondition = THOST_FTDC_TC_GFD;
  o.VolumeCondition = THOST_FTDC_VC_AV;
  o.ContingentCondition = THOST_FTDC_CC_Immediately;
  o.ForceCloseReason = THOST_FTDC_FCC_NotForceClose;
  o.MinVolume = 1;
  o.LimitPrice = req.price;
  o.VolumeTotalOriginal = req.volume;

  o.Direction = (req.direction == '0') ? THOST_FTDC_D_Buy : THOST_FTDC_D_Sell;
  o.CombOffsetFlag[0] = (req.offset_flag == '1') ? THOST_FTDC_OF_Close : THOST_FTDC_OF_Open;
  o.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;

  // OrderRef: if user provided, use it; else auto-increment numeric string
  if (!req.order_ref.empty()) {
    std::strncpy(o.OrderRef, req.order_ref.c_str(), sizeof(o.OrderRef) - 1);
  } else {
    if (next_order_ref_.empty()) next_order_ref_ = "1";
    std::strncpy(o.OrderRef, next_order_ref_.c_str(), sizeof(o.OrderRef) - 1);
    try {
      long long v = std::stoll(next_order_ref_);
      next_order_ref_ = std::to_string(v + 1);
    } catch (...) {
      next_order_ref_ = "1";
    }
  }

  int rc = api_->ReqOrderInsert(&o, req_id);
  if (rc != 0) {
    protocol::OrderRspBody rsp;
    rsp.error_id = rc;
    rsp.error_msg = "ReqOrderInsert failed";
    rsp.order_ref = o.OrderRef;
    if (order_rsp_cb_) order_rsp_cb_(rsp);
  }
  return req_id;
}

int CtpTraderAdapter::cancel_order(const protocol::CancelReqBody& req, CancelRspCallback cb) {
  if (!api_ || !logged_in_) return -1;
  cancel_rsp_cb_ = std::move(cb);
  int req_id = next_req_id_++;

  CThostFtdcInputOrderActionField a{};
  std::memset(&a, 0, sizeof(a));
  std::strncpy(a.BrokerID, broker_id_.c_str(), sizeof(a.BrokerID) - 1);
  std::strncpy(a.InvestorID, user_id_.c_str(), sizeof(a.InvestorID) - 1);
  a.ActionFlag = THOST_FTDC_AF_Delete;
  a.FrontID = front_id_;
  a.SessionID = session_id_;

  if (!req.exchange_id.empty()) std::strncpy(a.ExchangeID, req.exchange_id.c_str(), sizeof(a.ExchangeID) - 1);
  if (!req.instrument_id.empty()) std::strncpy(a.InstrumentID, req.instrument_id.c_str(), sizeof(a.InstrumentID) - 1);
  if (!req.order_ref.empty()) std::strncpy(a.OrderRef, req.order_ref.c_str(), sizeof(a.OrderRef) - 1);
  if (!req.order_sys_id.empty()) std::strncpy(a.OrderSysID, req.order_sys_id.c_str(), sizeof(a.OrderSysID) - 1);

  int rc = api_->ReqOrderAction(&a, req_id);
  if (rc != 0) {
    protocol::CancelRspBody rsp;
    rsp.error_id = rc;
    rsp.error_msg = "ReqOrderAction failed";
    rsp.order_ref = a.OrderRef;
    rsp.order_sys_id = a.OrderSysID;
    if (cancel_rsp_cb_) cancel_rsp_cb_(rsp);
  }
  return req_id;
}

int CtpTraderAdapter::query_account(QueryRspCallback cb) {
  if (!api_ || !logged_in_) return -1;
  query_rsp_cb_ = std::move(cb);
  int req_id = next_req_id_++;
  CThostFtdcQryTradingAccountField qry{};
  std::memset(&qry, 0, sizeof(qry));
  std::strncpy(qry.BrokerID, broker_id_.c_str(), sizeof(qry.BrokerID) - 1);
  std::strncpy(qry.InvestorID, user_id_.c_str(), sizeof(qry.InvestorID) - 1);
  api_->ReqQryTradingAccount(&qry, req_id);
  return req_id;
}

int CtpTraderAdapter::query_position(const std::string& instrument_id, QueryRspCallback cb) {
  if (!api_ || !logged_in_) return -1;
  query_rsp_cb_ = std::move(cb);
  int req_id = next_req_id_++;
  CThostFtdcQryInvestorPositionField qry{};
  std::memset(&qry, 0, sizeof(qry));
  std::strncpy(qry.BrokerID, broker_id_.c_str(), sizeof(qry.BrokerID) - 1);
  std::strncpy(qry.InvestorID, user_id_.c_str(), sizeof(qry.InvestorID) - 1);
  if (!instrument_id.empty()) {
    std::strncpy(qry.InstrumentID, instrument_id.c_str(), sizeof(qry.InstrumentID) - 1);
  }
  api_->ReqQryInvestorPosition(&qry, req_id);
  return req_id;
}

void CtpTraderAdapter::OnFrontConnected() {
  connected_ = true;
  CTP_LOG_INFO("CTP Trader OnFrontConnected user_id={}", user_id_);
  if (!api_) return;
  if (!app_id_.empty() && !auth_code_.empty()) {
    CThostFtdcReqAuthenticateField req{};
    std::memset(&req, 0, sizeof(req));
    std::strncpy(req.BrokerID, broker_id_.c_str(), sizeof(req.BrokerID) - 1);
    std::strncpy(req.UserID, user_id_.c_str(), sizeof(req.UserID) - 1);
    std::strncpy(req.AppID, app_id_.c_str(), sizeof(req.AppID) - 1);
    std::strncpy(req.AuthCode, auth_code_.c_str(), sizeof(req.AuthCode) - 1);
    int req_id = next_req_id_++;
    int rc = api_->ReqAuthenticate(&req, req_id);
    CTP_LOG_INFO("ReqAuthenticate rc={} req_id={}", rc, req_id);
    return;
  }
  CThostFtdcReqUserLoginField login{};
  std::memset(&login, 0, sizeof(login));
  std::strncpy(login.BrokerID, broker_id_.c_str(), sizeof(login.BrokerID) - 1);
  std::strncpy(login.UserID, user_id_.c_str(), sizeof(login.UserID) - 1);
  std::strncpy(login.Password, password_.c_str(), sizeof(login.Password) - 1);
  int req_id = next_req_id_++;
  int rc = api_->ReqUserLogin(&login, req_id);
  CTP_LOG_INFO("ReqUserLogin rc={} req_id={}", rc, req_id);
}

void CtpTraderAdapter::OnFrontDisconnected(int nReason) {
  connected_ = false;
  logged_in_ = false;
  CTP_LOG_WARN("CTP Trader OnFrontDisconnected user_id={} reason={}", user_id_, nReason);
}

void CtpTraderAdapter::OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin,
                                      CThostFtdcRspInfoField* pRspInfo,
                                      int nRequestID,
                                      bool bIsLast) {
  (void)nRequestID; (void)bIsLast;
  if (pRspInfo && pRspInfo->ErrorID != 0) {
    logged_in_ = false;
    CTP_LOG_WARN("CTP Trader OnRspUserLogin error_id={} msg={}", pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    if (login_done_cb_) login_done_cb_(pRspInfo->ErrorID, pRspInfo->ErrorMsg);
    return;
  }
  if (pRspUserLogin) {
    front_id_ = pRspUserLogin->FrontID;
    session_id_ = pRspUserLogin->SessionID;
    if (std::strlen(pRspUserLogin->MaxOrderRef) > 0) {
      next_order_ref_ = pRspUserLogin->MaxOrderRef;
      try {
        long long v = std::stoll(next_order_ref_);
        next_order_ref_ = std::to_string(v + 1);
      } catch (...) {
      }
    }
  }
  logged_in_ = true;
  CTP_LOG_INFO("CTP Trader OnRspUserLogin user_id={} front_id={} session_id={}", user_id_, front_id_, session_id_);
  if (login_done_cb_) login_done_cb_(0, "");
}

void CtpTraderAdapter::OnRspAuthenticate(CThostFtdcRspAuthenticateField* pRspAuthenticateField,
                                         CThostFtdcRspInfoField* pRspInfo,
                                         int nRequestID,
                                         bool bIsLast) {
  (void)pRspAuthenticateField; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  CTP_LOG_INFO("CTP Trader OnRspAuthenticate user_id={}", user_id_);
  if (!api_) return;
  CThostFtdcReqUserLoginField login{};
  std::memset(&login, 0, sizeof(login));
  std::strncpy(login.BrokerID, broker_id_.c_str(), sizeof(login.BrokerID) - 1);
  std::strncpy(login.UserID, user_id_.c_str(), sizeof(login.UserID) - 1);
  std::strncpy(login.Password, password_.c_str(), sizeof(login.Password) - 1);
  int req_id = next_req_id_++;
  int rc = api_->ReqUserLogin(&login, req_id);
  CTP_LOG_INFO("ReqUserLogin(after auth) rc={} req_id={}", rc, req_id);
}
void CtpTraderAdapter::OnRspUserLogout(CThostFtdcUserLogoutField* pUserLogout,
                                       CThostFtdcRspInfoField* pRspInfo,
                                       int nRequestID,
                                       bool bIsLast) {
  (void)pUserLogout; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  logged_in_ = false;
}

void CtpTraderAdapter::OnRspOrderInsert(CThostFtdcInputOrderField* pInputOrder,
                                        CThostFtdcRspInfoField* pRspInfo,
                                        int nRequestID,
                                        bool bIsLast) {
  (void)nRequestID; (void)bIsLast;
  protocol::OrderRspBody rsp = make_order_rsp_from_rspinfo(pRspInfo);
  if (pInputOrder) rsp.order_ref = pInputOrder->OrderRef;
  if (order_rsp_cb_) order_rsp_cb_(rsp);
}

void CtpTraderAdapter::OnRspOrderAction(CThostFtdcInputOrderActionField* pInputOrderAction,
                                        CThostFtdcRspInfoField* pRspInfo,
                                        int nRequestID,
                                        bool bIsLast) {
  (void)nRequestID; (void)bIsLast;
  protocol::CancelRspBody rsp = make_cancel_rsp_from_rspinfo(pRspInfo);
  if (pInputOrderAction) {
    rsp.order_ref = pInputOrderAction->OrderRef;
    rsp.order_sys_id = pInputOrderAction->OrderSysID;
  }
  if (cancel_rsp_cb_) cancel_rsp_cb_(rsp);
}

void CtpTraderAdapter::OnRtnOrder(CThostFtdcOrderField* pOrder) {
  if (!pOrder) return;
  protocol::OrderRspBody rsp;
  rsp.error_id = 0;
  rsp.order_ref = pOrder->OrderRef;
  rsp.order_sys_id = pOrder->OrderSysID;
  rsp.order_status = static_cast<int32_t>(pOrder->OrderStatus);
  if (order_rsp_cb_) order_rsp_cb_(rsp);
}

void CtpTraderAdapter::OnRtnTrade(CThostFtdcTradeField* pTrade) {
  (void)pTrade;
}

void CtpTraderAdapter::OnRspQryTradingAccount(CThostFtdcTradingAccountField* pTradingAccount,
                                              CThostFtdcRspInfoField* pRspInfo,
                                              int nRequestID,
                                              bool bIsLast) {
  protocol::QueryRspBody rsp;
  rsp.query_type = protocol::QueryType::QryTradingAccount;
  if (pRspInfo && pRspInfo->ErrorID != 0) {
    rsp.error_id = pRspInfo->ErrorID;
    rsp.error_msg = pRspInfo->ErrorMsg;
  }
  if (pTradingAccount) {
    std::ostringstream os;
    os << "{"
       << "\"BrokerID\":\"" << json_escape(pTradingAccount->BrokerID) << "\","
       << "\"AccountID\":\"" << json_escape(pTradingAccount->AccountID) << "\","
       << "\"PreBalance\":" << pTradingAccount->PreBalance << ","
       << "\"Balance\":" << pTradingAccount->Balance << ","
       << "\"Available\":" << pTradingAccount->Available << ","
       << "\"CurrMargin\":" << pTradingAccount->CurrMargin << ","
       << "\"CloseProfit\":" << pTradingAccount->CloseProfit << ","
       << "\"PositionProfit\":" << pTradingAccount->PositionProfit
       << "}";
    rsp.payload = os.str();
  } else {
    rsp.payload = "{}";
  }
  if (query_rsp_cb_) query_rsp_cb_(rsp);
}

void CtpTraderAdapter::OnRspQryInvestorPosition(CThostFtdcInvestorPositionField* pInvestorPosition,
                                                CThostFtdcRspInfoField* pRspInfo,
                                                int nRequestID,
                                                bool bIsLast) {
  protocol::QueryRspBody rsp;
  rsp.query_type = protocol::QueryType::QryInvestorPosition;
  if (pRspInfo && pRspInfo->ErrorID != 0) {
    rsp.error_id = pRspInfo->ErrorID;
    rsp.error_msg = pRspInfo->ErrorMsg;
  }
  if (pInvestorPosition) {
    std::ostringstream os;
    os << "{"
       << "\"InstrumentID\":\"" << json_escape(pInvestorPosition->InstrumentID) << "\","
       << "\"PosiDirection\":\"" << (char)pInvestorPosition->PosiDirection << "\","
       << "\"Position\":" << pInvestorPosition->Position << ","
       << "\"YdPosition\":" << pInvestorPosition->YdPosition << ","
       << "\"TodayPosition\":" << pInvestorPosition->TodayPosition << ","
       << "\"OpenCost\":" << pInvestorPosition->OpenCost << ","
       << "\"PositionCost\":" << pInvestorPosition->PositionCost << ","
       << "\"PositionProfit\":" << pInvestorPosition->PositionProfit
       << "}";
    rsp.payload = os.str();
  } else {
    rsp.payload = "[]";
  }
  if (query_rsp_cb_) query_rsp_cb_(rsp);
}

void CtpTraderAdapter::OnRspQryOrder(CThostFtdcOrderField* pOrder,
                                     CThostFtdcRspInfoField* pRspInfo,
                                     int nRequestID,
                                     bool bIsLast) {
  (void)pOrder; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
}

void CtpTraderAdapter::OnRspQryTrade(CThostFtdcTradeField* pTrade,
                                     CThostFtdcRspInfoField* pRspInfo,
                                     int nRequestID,
                                     bool bIsLast) {
  (void)pTrade; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
}

void CtpTraderAdapter::OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast) {
  (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  CTP_LOG_WARN("CTP Trader OnRspError user_id={}", user_id_);
}

}  // namespace server
}  // namespace ctp

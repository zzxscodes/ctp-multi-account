#ifndef CTP_MULTI_ACCOUNT_CTP_TRADER_ADAPTER_H
#define CTP_MULTI_ACCOUNT_CTP_TRADER_ADAPTER_H

#include "ctp_multi_account/ctp_api_includes.h"
#include "ctp_multi_account/protocol.h"
#include <functional>
#include <memory>
#include <string>

struct Session;

namespace ctp {
namespace server {

using OrderRspCallback = std::function<void(const protocol::OrderRspBody&)>;
using CancelRspCallback = std::function<void(const protocol::CancelRspBody&)>;
using QueryRspCallback = std::function<void(const protocol::QueryRspBody&)>;

class CtpTraderAdapter : public CThostFtdcTraderSpi {
 public:
  CtpTraderAdapter(const std::string& front_trade,
                  const std::string& broker_id,
                  const std::string& user_id,
                  const std::string& password,
                  const std::string& app_id,
                  const std::string& auth_code);
  ~CtpTraderAdapter();

  void init();
  void shutdown();
  bool is_logged_in() const { return logged_in_; }
  const std::string& user_id() const { return user_id_; }

  int send_order(const protocol::OrderReqBody& req, OrderRspCallback cb);
  int cancel_order(const protocol::CancelReqBody& req, CancelRspCallback cb);
  int query_account(QueryRspCallback cb);
  int query_position(const std::string& instrument_id, QueryRspCallback cb);

  void set_order_rsp_callback(OrderRspCallback cb) { order_rsp_cb_ = std::move(cb); }
  void set_cancel_rsp_callback(CancelRspCallback cb) { cancel_rsp_cb_ = std::move(cb); }
  void set_query_rsp_callback(QueryRspCallback cb) { query_rsp_cb_ = std::move(cb); }
  using LoginDoneCallback = std::function<void(int error_id, const std::string& error_msg)>;
  void set_login_done_callback(LoginDoneCallback cb) { login_done_cb_ = std::move(cb); }

  void OnFrontConnected() override;
  void OnFrontDisconnected(int nReason) override;
  void OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin,
                      CThostFtdcRspInfoField* pRspInfo,
                      int nRequestID,
                      bool bIsLast) override;
  void OnRspUserLogout(CThostFtdcUserLogoutField* pUserLogout,
                       CThostFtdcRspInfoField* pRspInfo,
                       int nRequestID,
                       bool bIsLast) override;
  void OnRspOrderInsert(CThostFtdcInputOrderField* pInputOrder,
                        CThostFtdcRspInfoField* pRspInfo,
                        int nRequestID,
                        bool bIsLast) override;
  void OnRspOrderAction(CThostFtdcInputOrderActionField* pInputOrderAction,
                        CThostFtdcRspInfoField* pRspInfo,
                        int nRequestID,
                        bool bIsLast) override;
  void OnRtnOrder(CThostFtdcOrderField* pOrder) override;
  void OnRtnTrade(CThostFtdcTradeField* pTrade) override;
  void OnRspQryTradingAccount(CThostFtdcTradingAccountField* pTradingAccount,
                              CThostFtdcRspInfoField* pRspInfo,
                              int nRequestID,
                              bool bIsLast) override;
  void OnRspQryInvestorPosition(CThostFtdcInvestorPositionField* pInvestorPosition,
                                CThostFtdcRspInfoField* pRspInfo,
                                int nRequestID,
                                bool bIsLast) override;
  void OnRspAuthenticate(CThostFtdcRspAuthenticateField* pRspAuthenticateField,
                         CThostFtdcRspInfoField* pRspInfo,
                         int nRequestID,
                         bool bIsLast) override;
  void OnRspQryOrder(CThostFtdcOrderField* pOrder,
                     CThostFtdcRspInfoField* pRspInfo,
                     int nRequestID,
                     bool bIsLast) override;
  void OnRspQryTrade(CThostFtdcTradeField* pTrade,
                     CThostFtdcRspInfoField* pRspInfo,
                     int nRequestID,
                     bool bIsLast) override;
  void OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast) override;

 private:
  static protocol::OrderRspBody make_order_rsp_from_rspinfo(CThostFtdcRspInfoField* info);
  static protocol::CancelRspBody make_cancel_rsp_from_rspinfo(CThostFtdcRspInfoField* info);
  static std::string json_escape(const char* s);

  std::string front_trade_;
  std::string broker_id_;
  std::string user_id_;
  std::string password_;
  std::string app_id_;
  std::string auth_code_;
  CThostFtdcTraderApi* api_{nullptr};
  bool connected_{false};
  bool logged_in_{false};
  int next_req_id_{1};
  int front_id_{0};
  int session_id_{0};
  std::string next_order_ref_;
  OrderRspCallback order_rsp_cb_;
  CancelRspCallback cancel_rsp_cb_;
  QueryRspCallback query_rsp_cb_;
  LoginDoneCallback login_done_cb_;
};

}  // namespace server
}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_CTP_TRADER_ADAPTER_H

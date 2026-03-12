#ifndef CTP_MULTI_ACCOUNT_CTP_MD_ADAPTER_H
#define CTP_MULTI_ACCOUNT_CTP_MD_ADAPTER_H

#include "ctp_multi_account/ctp_api_includes.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace ctp {
namespace server {

class CtpMdAdapter : public CThostFtdcMdSpi {
 public:
  using MarketDataCallback = std::function<void(const CThostFtdcDepthMarketDataField&)>;

  explicit CtpMdAdapter(const std::string& front_md);
  ~CtpMdAdapter();
  void init();
  void shutdown();
  int subscribe(const std::vector<std::string>& instruments);
  int login(const std::string& broker_id, const std::string& user_id, const std::string& password);
  void set_market_data_callback(MarketDataCallback cb) { md_cb_ = std::move(cb); }

  void OnFrontConnected() override;
  void OnFrontDisconnected(int nReason) override;
  void OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin,
                      CThostFtdcRspInfoField* pRspInfo,
                      int nRequestID,
                      bool bIsLast) override;
  void OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData) override;
  void OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast) override;

 private:
  std::string front_md_;
  CThostFtdcMdApi* api_{nullptr};
  bool connected_{false};
  bool logged_in_{false};
  MarketDataCallback md_cb_;
};

}  // namespace server
}  // namespace ctp

#endif  // CTP_MULTI_ACCOUNT_CTP_MD_ADAPTER_H

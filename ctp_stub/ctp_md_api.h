// Stub: simulates ThostFtdcMdApi.h for build without CTP SDK
#ifndef CTP_STUB_THOST_FTDC_MD_API_H
#define CTP_STUB_THOST_FTDC_MD_API_H

class CThostFtdcMdSpi;

// Minimal forward declarations to match real CTP signatures
struct CThostFtdcRspUserLoginField;
struct CThostFtdcRspUserLogoutField;
struct CThostFtdcRspInfoField;
struct CThostFtdcDepthMarketDataField;
struct CThostFtdcSpecificInstrumentField;

class CThostFtdcMdApi {
 public:
  static CThostFtdcMdApi* CreateFtdcMdApi(const char* flow_path = "", const bool is_using_udp = false) {
    (void)flow_path; (void)is_using_udp;
    return new CThostFtdcMdApi();
  }
  static const char* GetVersion() { return "stub-1.0"; }
  void Release() { delete this; }
  void Init() {}
  int Join() { return 0; }
  const char* GetTradingDay() { return "20260101"; }
  void RegisterFront(char* front_address) { (void)front_address; }
  void RegisterSpi(CThostFtdcMdSpi* spi) { spi_ = spi; }
  int SubscribeMarketData(char* ppInstrumentID[], int nCount) { (void)ppInstrumentID; (void)nCount; return 0; }
  int UnSubscribeMarketData(char* ppInstrumentID[], int nCount) { (void)ppInstrumentID; (void)nCount; return 0; }
  int ReqUserLogin(void* pReqUserLogin, int nRequestID) { (void)pReqUserLogin; (void)nRequestID; return 0; }
  int ReqUserLogout(void* pUserLogout, int nRequestID) { (void)pUserLogout; (void)nRequestID; return 0; }
 private:
  CThostFtdcMdApi() = default;
  ~CThostFtdcMdApi() = default;
  CThostFtdcMdSpi* spi_{nullptr};
};

class CThostFtdcMdSpi {
 public:
  virtual ~CThostFtdcMdSpi() = default;
  virtual void OnFrontConnected() {}
  virtual void OnFrontDisconnected(int nReason) { (void)nReason; }
  virtual void OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin,
                              CThostFtdcRspInfoField* pRspInfo,
                              int nRequestID,
                              bool bIsLast) {
    (void)pRspUserLogin; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspUserLogout(CThostFtdcRspUserLogoutField* pUserLogout,
                               CThostFtdcRspInfoField* pRspInfo,
                               int nRequestID,
                               bool bIsLast) {
    (void)pUserLogout; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRtnDepthMarketData(CThostFtdcDepthMarketDataField* pDepthMarketData) { (void)pDepthMarketData; }
  virtual void OnRspSubMarketData(CThostFtdcSpecificInstrumentField* pSpecificInstrument,
                                  CThostFtdcRspInfoField* pRspInfo,
                                  int nRequestID,
                                  bool bIsLast) {
    (void)pSpecificInstrument; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast) {
    (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
};

#endif  // CTP_STUB_THOST_FTDC_MD_API_H

// Stub: simulates ThostFtdcTraderApi.h for build without CTP SDK
#ifndef CTP_STUB_THOST_FTDC_TRADER_API_H
#define CTP_STUB_THOST_FTDC_TRADER_API_H

class CThostFtdcTraderSpi;

// Minimal forward declarations to match real CTP signatures
struct CThostFtdcRspUserLoginField;
struct CThostFtdcUserLogoutField;
struct CThostFtdcReqAuthenticateField;
struct CThostFtdcRspAuthenticateField;
struct CThostFtdcRspInfoField;
struct CThostFtdcInputOrderField;
struct CThostFtdcOrderField;
struct CThostFtdcTradeField;
struct CThostFtdcTradingAccountField;
struct CThostFtdcInvestorPositionField;
struct CThostFtdcQryOrderField;
struct CThostFtdcQryTradeField;
struct CThostFtdcQryTradingAccountField;
struct CThostFtdcQryInvestorPositionField;
struct CThostFtdcQryInstrumentField;

class CThostFtdcTraderApi {
 public:
  static CThostFtdcTraderApi* CreateFtdcTraderApi(const char* flow_path = "") {
    (void)flow_path;
    return new CThostFtdcTraderApi();
  }
  static const char* GetVersion() { return "stub-1.0"; }
  void Release() { delete this; }
  void Init() {}
  int Join() { return 0; }
  const char* GetTradingDay() { return "20260101"; }
  void RegisterFront(char* front_address) { (void)front_address; }
  void RegisterSpi(CThostFtdcTraderSpi* spi) { spi_ = spi; }
  int ReqAuthenticate(CThostFtdcReqAuthenticateField* pReqAuthenticateField, int nRequestID) {
    (void)pReqAuthenticateField; (void)nRequestID; return 0;
  }
  int ReqUserLogin(void* pReqUserLogin, int nRequestID) { (void)pReqUserLogin; (void)nRequestID; return 0; }
  int ReqUserLogout(void* pUserLogout, int nRequestID) { (void)pUserLogout; (void)nRequestID; return 0; }
  int ReqOrderInsert(void* pInputOrder, int nRequestID) { (void)pInputOrder; (void)nRequestID; return 0; }
  int ReqOrderAction(void* pInputOrderAction, int nRequestID) { (void)pInputOrderAction; (void)nRequestID; return 0; }
  int ReqQryTradingAccount(void* pQryTradingAccount, int nRequestID) { (void)pQryTradingAccount; (void)nRequestID; return 0; }
  int ReqQryInvestorPosition(void* pQryInvestorPosition, int nRequestID) { (void)pQryInvestorPosition; (void)nRequestID; return 0; }
  int ReqQryOrder(void* pQryOrder, int nRequestID) { (void)pQryOrder; (void)nRequestID; return 0; }
  int ReqQryTrade(void* pQryTrade, int nRequestID) { (void)pQryTrade; (void)nRequestID; return 0; }
  int ReqQryInstrument(void* pQryInstrument, int nRequestID) { (void)pQryInstrument; (void)nRequestID; return 0; }
 private:
  CThostFtdcTraderApi() = default;
  ~CThostFtdcTraderApi() = default;
  CThostFtdcTraderSpi* spi_{nullptr};
};

class CThostFtdcTraderSpi {
 public:
  virtual ~CThostFtdcTraderSpi() = default;
  virtual void OnFrontConnected() {}
  virtual void OnFrontDisconnected(int nReason) { (void)nReason; }
  virtual void OnRspUserLogin(CThostFtdcRspUserLoginField* pRspUserLogin,
                              CThostFtdcRspInfoField* pRspInfo,
                              int nRequestID,
                              bool bIsLast) {
    (void)pRspUserLogin; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspUserLogout(CThostFtdcUserLogoutField* pUserLogout,
                               CThostFtdcRspInfoField* pRspInfo,
                               int nRequestID,
                               bool bIsLast) {
    (void)pUserLogout; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspOrderInsert(CThostFtdcInputOrderField* pInputOrder,
                                CThostFtdcRspInfoField* pRspInfo,
                                int nRequestID,
                                bool bIsLast) {
    (void)pInputOrder; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRtnOrder(CThostFtdcOrderField* pOrder) { (void)pOrder; }
  virtual void OnRtnTrade(CThostFtdcTradeField* pTrade) { (void)pTrade; }
  virtual void OnRspQryTradingAccount(CThostFtdcTradingAccountField* pTradingAccount,
                                      CThostFtdcRspInfoField* pRspInfo,
                                      int nRequestID,
                                      bool bIsLast) {
    (void)pTradingAccount; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspQryInvestorPosition(CThostFtdcInvestorPositionField* pInvestorPosition,
                                        CThostFtdcRspInfoField* pRspInfo,
                                        int nRequestID,
                                        bool bIsLast) {
    (void)pInvestorPosition; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspAuthenticate(CThostFtdcRspAuthenticateField* pRspAuthenticateField,
                                 CThostFtdcRspInfoField* pRspInfo,
                                 int nRequestID,
                                 bool bIsLast) {
    (void)pRspAuthenticateField; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspQryOrder(CThostFtdcOrderField* pOrder,
                             CThostFtdcRspInfoField* pRspInfo,
                             int nRequestID,
                             bool bIsLast) {
    (void)pOrder; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspQryTrade(CThostFtdcTradeField* pTrade,
                             CThostFtdcRspInfoField* pRspInfo,
                             int nRequestID,
                             bool bIsLast) {
    (void)pTrade; (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
  virtual void OnRspError(CThostFtdcRspInfoField* pRspInfo, int nRequestID, bool bIsLast) {
    (void)pRspInfo; (void)nRequestID; (void)bIsLast;
  }
};

#endif  // CTP_STUB_THOST_FTDC_TRADER_API_H

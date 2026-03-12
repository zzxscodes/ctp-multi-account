#ifndef CTP_MULTI_ACCOUNT_CTP_API_INCLUDES_H
#define CTP_MULTI_ACCOUNT_CTP_API_INCLUDES_H

// When building with real CTP SDK, add include path:
//   third_party/ctp/include
// which contains ThostFtdcTraderApi.h / ThostFtdcMdApi.h / ...
//
// When building with stub, include the stub headers from ctp_stub/.

#if defined(CTP_MULTI_USE_STUB)
  #include "ctp_md_api.h"
  #include "ctp_trader_api.h"
#else
  #include "ThostFtdcMdApi.h"
  #include "ThostFtdcTraderApi.h"
  #include "ThostFtdcUserApiStruct.h"
  #include "ThostFtdcUserApiDataType.h"
#endif

#endif  // CTP_MULTI_ACCOUNT_CTP_API_INCLUDES_H


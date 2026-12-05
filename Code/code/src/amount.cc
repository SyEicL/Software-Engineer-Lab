#include "market/amount.h"

namespace market {
namespace desktop {

Money ParseAmount(const std::wstring& value) {
  Require(!value.empty() && value.size() <= 12, ErrorCode::kValidation,
          "Invalid price");
  Money whole = 0;
  Money fraction = 0;
  int decimals = -1;
  bool digit = false;
  for (wchar_t c : value) {
    if (c == L'.' && decimals == -1 && digit) {
      decimals = 0;
      continue;
    }
    Require(c >= L'0' && c <= L'9', ErrorCode::kValidation, "Invalid price");
    digit = true;
    if (decimals == -1) {
      whole = whole * 10 + c - L'0';
      Require(whole <= 1000000, ErrorCode::kValidation, "Invalid price");
    } else {
      Require(decimals < 2, ErrorCode::kValidation, "Invalid price");
      fraction = fraction * 10 + c - L'0';
      ++decimals;
    }
  }
  Require(decimals != 0, ErrorCode::kValidation, "Invalid price");
  if (decimals == 1) fraction *= 10;
  const Money result = whole * 100 + fraction;
  Require(result <= 100000000, ErrorCode::kValidation, "Invalid price");
  return result;
}

}  // namespace desktop
}  // namespace market

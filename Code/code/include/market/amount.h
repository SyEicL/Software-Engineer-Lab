#ifndef MARKET_AMOUNT_H_
#define MARKET_AMOUNT_H_

#include <string>

#include "market/domain.h"

namespace market {
namespace desktop {
// Parse unsigned decimal yuan (up to two fractional digits) into cents.
Money ParseAmount(const std::wstring& value);
}  // namespace desktop
}  // namespace market

#endif  // MARKET_AMOUNT_H_

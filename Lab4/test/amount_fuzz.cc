#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <regex>
#include <string>

#include "market/amount.h"

namespace {
market::Money Expected(const std::wstring& text) {
  static const std::wregex pattern(L"([0-9]+)(?:\\.([0-9]{1,2}))?");
  std::wsmatch pieces;
  if (text.size() > 12 || !std::regex_match(text, pieces, pattern)) return -1;
  const auto fractional = pieces[2].str();
  const market::Money value =
      std::stoll(pieces[1].str()) * 100 +
      std::stoll((fractional + L"00").substr(0, 2));
  return value <= 100000000 ? value : -1;
}
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data,
                                      std::size_t size) {
  if (size > 16) return 0;
  const std::wstring text(data, data + size);
  const auto expected = Expected(text);
  market::Money actual = -1;
  try {
    actual = market::desktop::ParseAmount(text);
  } catch (const market::Error& error) {
    if (error.code() != market::ErrorCode::kValidation) std::abort();
  }
  if (actual != expected) {
    std::cerr << "amount mismatch: expected=" << expected
              << " actual=" << actual << '\n';
    std::abort();
  }
  return 0;
}

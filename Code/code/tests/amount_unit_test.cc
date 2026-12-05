#include <iostream>

#include "market/amount.h"

int main() {
  using market::desktop::ParseAmount;
  struct Case {
    const char* id;
    const wchar_t* input;
    market::Money cents;
  };
  constexpr market::Money kInvalid = -1;
  const Case cases[] = {
      {"U01", L"0", 0},
      {"U02", L"0.01", 1},
      {"U03", L"28", 2800},
      {"U04", L"28.5", 2850},
      {"U05", L"28.05", 2805},
      {"U06", L"1000000.00", 100000000},
      {"U07", L"000000001.25", 125},
      {"U08", L"", kInvalid},
      {"U09", L"-1", kInvalid},
      {"U10", L"+1", kInvalid},
      {"U11", L".5", kInvalid},
      {"U12", L"1.", kInvalid},
      {"U13", L"2.999", kInvalid},
      {"U14", L"1.2.3", kInvalid},
      {"U15", L"1000000.01", kInvalid},
      {"U16", L"1000001", kInvalid},
      {"U17", L" 28", kInvalid},
      {"U18", L"0000000001.25", kInvalid},
      {"U19", L"\uff11", kInvalid},
      {"U20", L"1e2", kInvalid},
  };
  int failures = 0;
  for (const auto& test : cases) {
    market::Money actual = kInvalid;
    try {
      actual = ParseAmount(test.input);
    } catch (const market::Error& error) {
      if (error.code() != market::ErrorCode::kValidation) throw;
    }
    const bool passed = actual == test.cents;
    failures += !passed;
    std::cout << test.id << ' ' << (passed ? "PASS" : "FAIL")
              << " expected=" << test.cents << " actual=" << actual << '\n';
  }
  return failures == 0 ? 0 : 1;
}

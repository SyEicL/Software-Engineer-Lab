#ifndef MARKET_TESTS_TEST_PATHS_H_
#define MARKET_TESTS_TEST_PATHS_H_

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>

namespace market {
namespace testing {

inline std::string TempDirectory() {
#ifdef _MSC_VER
  char* temp = nullptr;
  if (_dupenv_s(&temp, nullptr, "TEMP") != 0) {
    throw std::runtime_error("Cannot read the temporary directory");
  }
  const std::unique_ptr<char, decltype(&std::free)> owned_temp(temp, std::free);
  return owned_temp ? owned_temp.get() : "/tmp";
#else
  const char* temp = std::getenv("TEMP");
  return temp ? temp : "/tmp";
#endif
}

}  // namespace testing
}  // namespace market

#endif  // MARKET_TESTS_TEST_PATHS_H_

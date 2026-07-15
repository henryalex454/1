#include "native_tests.h"
#include <iostream>

int main() {
    const std::string report = recon::core::runAllNativeTests();
    std::cout << report;
    return report.find("[FAIL]") == std::string::npos ? 0 : 1;
}

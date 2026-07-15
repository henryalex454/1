#ifndef CORE_NATIVE_TESTS_H
#define CORE_NATIVE_TESTS_H

#include <string>

namespace recon::core {

/**
 * Executes the entire PHASE-02 Native Core Suite.
 * Returns "SUCCESS" on success, or a detailed assertion failure log on error.
 */
std::string runAllNativeTests();

} // namespace recon::core

#endif // CORE_NATIVE_TESTS_H

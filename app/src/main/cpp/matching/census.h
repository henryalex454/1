#ifndef MATCHING_CENSUS_H
#define MATCHING_CENSUS_H

#include <stdint.h>
#include <stddef.h>
#include <bit>
#include <vector>
#include "../native_frame.h"

namespace recon::matching {

enum class CensusWindowSize {
    WINDOW_3x3,
    WINDOW_5x5
};

struct CensusDescriptorBuffer {
    CensusWindowSize window_size = CensusWindowSize::WINDOW_3x3;
    int32_t width = 0;
    int32_t height = 0;
    std::vector<uint32_t> descriptors; // Packs each descriptor as a uint32_t
};

/**
 * Computes the scalar Census Transform for the given luma frame.
 * Border pixels where the window does not fit are filled with 0.
 */
bool compute_census_scalar(const NativeFrame& frame, CensusWindowSize window_size, CensusDescriptorBuffer& out_buffer);

/**
 * Computes the NEON-optimized Census Transform for the given luma frame (for ARM64).
 * On non-ARM platforms, falls back to compute_census_scalar automatically.
 */
bool compute_census_neon(const NativeFrame& frame, CensusWindowSize window_size, CensusDescriptorBuffer& out_buffer);

/**
 * Compute the Hamming distance between two 32-bit Census descriptors.
 */
inline int32_t hamming_distance(uint32_t a, uint32_t b) {
    return static_cast<int32_t>(std::popcount(a ^ b));
}

} // namespace recon::matching

#endif // MATCHING_CENSUS_H

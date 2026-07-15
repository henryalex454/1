#include "census.h"
#include <cstring>
#include <cmath>
#include <algorithm>

#if defined(__ARM_NEON)
#include <arm_neon.h>
#endif

namespace recon::matching {

struct Offset {
    int dx;
    int dy;
};

// 3x3 has 8 neighbors (excluding center 0,0)
const Offset OFFSETS_3x3[8] = {
    {-1, -1}, {0, -1}, {1, -1},
    {-1,  0},          {1,  0},
    {-1,  1}, {0,  1}, {1,  1}
};

// 5x5 has 24 neighbors (excluding center 0,0)
const Offset OFFSETS_5x5[24] = {
    {-2, -2}, {-1, -2}, {0, -2}, {1, -2}, {2, -2},
    {-2, -1}, {-1, -1}, {0, -1}, {1, -1}, {2, -1},
    {-2,  0}, {-1,  0},          {1,  0}, {2,  0},
    {-2,  1}, {-1,  1}, {0,  1}, {1,  1}, {2,  1},
    {-2,  2}, {-1,  2}, {0,  2}, {1,  2}, {2,  2}
};

bool compute_census_scalar(const NativeFrame& frame, CensusWindowSize window_size, CensusDescriptorBuffer& out_buffer) {
    if (!frame.luma_data || frame.width <= 0 || frame.height <= 0) {
        return false;
    }

    out_buffer.window_size = window_size;
    out_buffer.width = frame.width;
    out_buffer.height = frame.height;
    out_buffer.descriptors.assign(frame.width * frame.height, 0);

    const int pad = (window_size == CensusWindowSize::WINDOW_3x3) ? 1 : 2;
    const int num_neighbors = (window_size == CensusWindowSize::WINDOW_3x3) ? 8 : 24;
    const Offset* offsets = (window_size == CensusWindowSize::WINDOW_3x3) ? OFFSETS_3x3 : OFFSETS_5x5;

    for (int y = pad; y < frame.height - pad; ++y) {
        for (int x = pad; x < frame.width - pad; ++x) {
            uint8_t center_val = frame.luma_data[y * frame.row_stride + x];
            uint32_t desc = 0;

            for (int i = 0; i < num_neighbors; ++i) {
                int nx = x + offsets[i].dx;
                int ny = y + offsets[i].dy;
                uint8_t neighbor_val = frame.luma_data[ny * frame.row_stride + nx];

                if (neighbor_val < center_val) {
                    desc |= (1U << i);
                }
            }
            out_buffer.descriptors[y * frame.width + x] = desc;
        }
    }

    return true;
}

bool compute_census_neon(const NativeFrame& frame, CensusWindowSize window_size, CensusDescriptorBuffer& out_buffer) {
#if defined(__ARM_NEON)
    if (!frame.luma_data || frame.width <= 0 || frame.height <= 0) {
        return false;
    }

    out_buffer.window_size = window_size;
    out_buffer.width = frame.width;
    out_buffer.height = frame.height;
    out_buffer.descriptors.assign(frame.width * frame.height, 0);

    const int pad = (window_size == CensusWindowSize::WINDOW_3x3) ? 1 : 2;
    const int num_neighbors = (window_size == CensusWindowSize::WINDOW_3x3) ? 8 : 24;
    const Offset* offsets = (window_size == CensusWindowSize::WINDOW_3x3) ? OFFSETS_3x3 : OFFSETS_5x5;

    for (int y = pad; y < frame.height - pad; ++y) {
        int x = pad;
        // Process 4 pixels at a time
        for (; x <= frame.width - pad - 4; x += 4) {
            const uint8_t* center_ptr = &frame.luma_data[y * frame.row_stride + x];
            
            uint32_t center_temp;
            std::memcpy(&center_temp, center_ptr, 4);
            
            // Build 8-lane vector where lanes 0-3 contain center pixels, lanes 4-7 are 0
            uint8x8_t C_u8 = vreinterpret_u8_u64(vcreate_u64((uint64_t)center_temp));

            uint32x4_t D = vdupq_n_u32(0);

            for (int i = 0; i < num_neighbors; ++i) {
                const uint8_t* neighbor_ptr = &frame.luma_data[(y + offsets[i].dy) * frame.row_stride + x + offsets[i].dx];
                
                uint32_t neighbor_temp;
                std::memcpy(&neighbor_temp, neighbor_ptr, 4);
                
                // Build 8-lane vector where lanes 0-3 contain neighbor pixels, lanes 4-7 are 0
                uint8x8_t N_u8 = vreinterpret_u8_u64(vcreate_u64((uint64_t)neighbor_temp));

                // Compare center > neighbor (equivalent to neighbor < center)
                uint8x8_t cmp = vcgt_u8(C_u8, N_u8); // 0xFF for true, 0x00 for false

                // Extend lower 4 lanes of cmp to 16-bit, then to 32-bit
                uint16x4_t cmp_u16 = vget_low_u16(vmovl_u8(cmp));
                uint32x4_t cmp_u32 = vmovl_u16(cmp_u16);

                // Mask with bit i
                uint32x4_t bit_i = vdupq_n_u32(1U << i);
                uint32x4_t masked = vandq_u32(cmp_u32, bit_i);

                // Accumulate to descriptor vector
                D = vorrq_u32(D, masked);
            }

            // Write 4 descriptors to buffer
            uint32_t* dest_ptr = &out_buffer.descriptors[y * frame.width + x];
            vst1q_u32(dest_ptr, D);
        }

        // Clean up remaining pixels in row with scalar loop
        for (; x < frame.width - pad; ++x) {
            uint8_t center_val = frame.luma_data[y * frame.row_stride + x];
            uint32_t desc = 0;

            for (int i = 0; i < num_neighbors; ++i) {
                int nx = x + offsets[i].dx;
                int ny = y + offsets[i].dy;
                uint8_t neighbor_val = frame.luma_data[ny * frame.row_stride + nx];

                if (neighbor_val < center_val) {
                    desc |= (1U << i);
                }
            }
            out_buffer.descriptors[y * frame.width + x] = desc;
        }
    }

    return true;
#else
    // Fallback to scalar on non-ARM devices
    return compute_census_scalar(frame, window_size, out_buffer);
#endif
}

} // namespace recon::matching

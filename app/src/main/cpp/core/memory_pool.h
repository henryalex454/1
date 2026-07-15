#ifndef CORE_MEMORY_POOL_H
#define CORE_MEMORY_POOL_H

#include <vector>
#include <map>
#include <mutex>
#include <memory>
#include <cstdint>
#include <cstddef>

namespace recon::core {

class BufferPool;

/**
 * Smart buffer wrapper that automatically recycles its memory resource back to
 * its parent BufferPool on destruction.
 */
class PooledBuffer {
public:
    PooledBuffer() : data_(nullptr), size_(0), pool_(nullptr) {}
    PooledBuffer(uint8_t* data, size_t size, std::shared_ptr<BufferPool> pool);
    ~PooledBuffer();

    // Prevent copying (strict resource ownership)
    PooledBuffer(const PooledBuffer&) = delete;
    PooledBuffer& operator=(const PooledBuffer&) = delete;

    // Support moving
    PooledBuffer(PooledBuffer&& other) noexcept;
    PooledBuffer& operator=(PooledBuffer&& other) noexcept;

    uint8_t* data() { return data_; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    bool isValid() const { return data_ != nullptr; }

    void release();

private:
    uint8_t* data_;
    size_t size_;
    std::shared_ptr<BufferPool> pool_; // Keeps pool alive
};

/**
 * Thread-safe Memory Buffer Pool to allocate and recycle memory blocks
 * of varying sizes (cost volumes, depth maps, luma maps).
 */
class BufferPool : public std::enable_shared_from_this<BufferPool> {
public:
    static std::shared_ptr<BufferPool> create(size_t max_pool_bytes = 100 * 1024 * 1024); // 100MB Default limit
    ~BufferPool();

    /**
     * Acquire a buffer of at least 'size' bytes. 
     * Rounds up to nearest power-of-two to encourage reuse across varying resolutions.
     */
    PooledBuffer acquire(size_t size);

    /**
     * Clear and free all cached memory buffers.
     */
    void clear();

    // Diagnostic Metrics
    size_t getTotalAllocatedBytes() const;
    size_t getCachedBytes() const;
    size_t getCheckedOutBytes() const;
    uint64_t getAllocationHits() const;
    uint64_t getAllocationMisses() const;

private:
    friend class PooledBuffer;
    explicit BufferPool(size_t max_pool_bytes);

    // Called by PooledBuffer destructor to return raw memory
    void returnBuffer(uint8_t* ptr, size_t size);

    size_t max_pool_bytes_;
    size_t total_allocated_bytes_ = 0;
    size_t cached_bytes_ = 0;
    size_t checked_out_bytes_ = 0;

    uint64_t hits_ = 0;
    uint64_t misses_ = 0;

    // Organize free buffers by size for rapid lookup
    std::multimap<size_t, uint8_t*> free_buffers_;
    mutable std::mutex mutex_;
};

} // namespace recon::core

#endif // CORE_MEMORY_POOL_H

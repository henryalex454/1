#include "memory_pool.h"
#include "logging.h"
#include <algorithm>

namespace recon::core {

// Helper to round up sizes to the nearest power of 2
static size_t roundUpPowerOfTwo(size_t size) {
    if (size == 0) return 1;
    size--;
    size |= size >> 1;
    size |= size >> 2;
    size |= size >> 4;
    size |= size >> 8;
    size |= size >> 16;
#if SIZE_MAX > 0xFFFFFFFF
    size |= size >> 32;
#endif
    size++;
    return size;
}

// ==========================================
// PooledBuffer Implementation
// ==========================================

PooledBuffer::PooledBuffer(uint8_t* data, size_t size, std::shared_ptr<BufferPool> pool)
    : data_(data), size_(size), pool_(std::move(pool)) {}

PooledBuffer::~PooledBuffer() {
    release();
}

PooledBuffer::PooledBuffer(PooledBuffer&& other) noexcept
    : data_(other.data_), size_(other.size_), pool_(std::move(other.pool_)) {
    other.data_ = nullptr;
    other.size_ = 0;
}

PooledBuffer& PooledBuffer::operator=(PooledBuffer&& other) noexcept {
    if (this != &other) {
        release();
        data_ = other.data_;
        size_ = other.size_;
        pool_ = std::move(other.pool_);
        other.data_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

void PooledBuffer::release() {
    if (data_ && pool_) {
        pool_->returnBuffer(data_, size_);
    }
    data_ = nullptr;
    size_ = 0;
    pool_ = nullptr;
}

// ==========================================
// BufferPool Implementation
// ==========================================

BufferPool::BufferPool(size_t max_pool_bytes) : max_pool_bytes_(max_pool_bytes) {}

BufferPool::~BufferPool() {
    clear();
}

std::shared_ptr<BufferPool> BufferPool::create(size_t max_pool_bytes) {
    return std::shared_ptr<BufferPool>(new BufferPool(max_pool_bytes));
}

PooledBuffer BufferPool::acquire(size_t size) {
    size_t aligned_size = roundUpPowerOfTwo(size);
    std::lock_guard<std::mutex> lock(mutex_);

    // Search for a matching free buffer that fits the aligned size
    auto it = free_buffers_.lower_bound(aligned_size);
    if (it != free_buffers_.end()) {
        uint8_t* data = it->second;
        size_t actual_size = it->first;
        free_buffers_.erase(it);

        cached_bytes_ -= actual_size;
        checked_out_bytes_ += actual_size;
        hits_++;

        RECON_LOGD("BufferPool", "Cache HIT: acquired buffer size=%zu, requested=%zu", actual_size, size);
        return PooledBuffer(data, actual_size, shared_from_this());
    }

    // Cache MISS: allocate a new buffer
    uint8_t* data = nullptr;
    try {
        data = new uint8_t[aligned_size];
    } catch (const std::bad_alloc&) {
        RECON_LOGE("BufferPool", "OOM: Failed to allocate buffer of size %zu", aligned_size);
        return PooledBuffer();
    }

    total_allocated_bytes_ += aligned_size;
    checked_out_bytes_ += aligned_size;
    misses_++;

    RECON_LOGD("BufferPool", "Cache MISS: allocated buffer size=%zu, total=%zu", aligned_size, total_allocated_bytes_);
    return PooledBuffer(data, aligned_size, shared_from_this());
}

void BufferPool::returnBuffer(uint8_t* ptr, size_t size) {
    if (!ptr) return;

    std::lock_guard<std::mutex> lock(mutex_);
    checked_out_bytes_ -= size;

    // Check if caching this buffer would exceed our maximum pool memory limit
    if (cached_bytes_ + size > max_pool_bytes_) {
        // Exceeded: delete the buffer immediately to reclaim memory
        delete[] ptr;
        total_allocated_bytes_ -= size;
        RECON_LOGD("BufferPool", "Pool Limit Exceeded: deleted returned buffer size=%zu", size);
    } else {
        // Enqueue for reuse
        free_buffers_.insert({size, ptr});
        cached_bytes_ += size;
        RECON_LOGD("BufferPool", "Recycled buffer size=%zu back to cache.", size);
    }
}

void BufferPool::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& pair : free_buffers_) {
        delete[] pair.second;
    }
    free_buffers_.clear();
    total_allocated_bytes_ -= cached_bytes_;
    cached_bytes_ = 0;
    RECON_LOGI("BufferPool", "Cleared all cached buffers. Remaining checked out: %zu bytes", checked_out_bytes_);
}

size_t BufferPool::getTotalAllocatedBytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return total_allocated_bytes_;
}

size_t BufferPool::getCachedBytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return cached_bytes_;
}

size_t BufferPool::getCheckedOutBytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return checked_out_bytes_;
}

uint64_t BufferPool::getAllocationHits() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return hits_;
}

uint64_t BufferPool::getAllocationMisses() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return misses_;
}

} // namespace recon::core

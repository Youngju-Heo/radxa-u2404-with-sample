#pragma once

#include <cerrno>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

// On this ROCK 3A the default CMA heap is below the RGA2 4 GiB limit.
class RgaBuffer {
public:
    explicit RgaBuffer(std::size_t bytes) : size_(bytes) {
        const int heap = open("/dev/dma_heap/reserved", O_RDONLY | O_CLOEXEC);
        if (heap < 0) {
            std::perror("Open /dev/dma_heap/reserved");
            return;
        }

        dma_heap_allocation_data request = {};
        request.len = bytes;
        request.fd_flags = O_RDWR | O_CLOEXEC;
        const int rc = ioctl(heap, DMA_HEAP_IOCTL_ALLOC, &request);
        if (rc < 0) std::perror("Allocate DMA buffer");
        close(heap);
        if (rc < 0) return;

        fd_ = request.fd;
        data_ = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd_, 0);
        if (data_ == MAP_FAILED) {
            std::perror("Map DMA buffer");
            close(fd_);
            fd_ = -1;
        }
    }

    ~RgaBuffer() {
        if (data_ != MAP_FAILED) munmap(data_, size_);
        if (fd_ >= 0) close(fd_);
    }

    RgaBuffer(const RgaBuffer&) = delete;
    RgaBuffer& operator=(const RgaBuffer&) = delete;

    int fd() const { return fd_; }

    // The caller provides a contiguous array of exactly size_ bytes.
    bool write(const void* src) { return transfer(data_, src, DMA_BUF_SYNC_WRITE); }
    bool read(void* dst) { return transfer(dst, data_, DMA_BUF_SYNC_READ); }

private:
    bool sync(unsigned flags) {
        dma_buf_sync request = {flags};
        while (ioctl(fd_, DMA_BUF_IOCTL_SYNC, &request) < 0) {
            if (errno == EINTR || errno == EAGAIN) continue;
            std::perror("Synchronize DMA buffer");
            return false;
        }
        return true;
    }

    bool transfer(void* dst, const void* src, unsigned access) {
        if (fd_ < 0 || !sync(DMA_BUF_SYNC_START | access)) return false;
        std::memcpy(dst, src, size_);
        return sync(DMA_BUF_SYNC_END | access);
    }

    const std::size_t size_;
    int fd_ = -1;
    void* data_ = MAP_FAILED;
};

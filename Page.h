#ifndef PAGE_H
#define PAGE_H

#include <cstring>
#include <memory>
#include "storage_mgr.h"

/**
 * Page class - C++ wrapper for page management
 * Provides RAII and modern C++ interface for page operations
 */
class Page {
private:
    char* data_;
    int pageNum_;
    bool dirty_;
    int pinCount_;

public:
    /**
     * Constructor - allocates page memory
     */
    Page(int pageNum = -1) 
        : pageNum_(pageNum), dirty_(false), pinCount_(0) {
        data_ = new char[PAGE_SIZE];
        std::memset(data_, 0, PAGE_SIZE);
    }

    /**
     * Destructor - frees page memory
     */
    ~Page() {
        delete[] data_;
    }

    // Disable copy (prevent accidental copies of large page data)
    Page(const Page&) = delete;
    Page& operator=(const Page&) = delete;

    // Enable move semantics
    Page(Page&& other) noexcept 
        : data_(other.data_), 
          pageNum_(other.pageNum_),
          dirty_(other.dirty_),
          pinCount_(other.pinCount_) {
        other.data_ = nullptr;
        other.pageNum_ = -1;
    }

    Page& operator=(Page&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            pageNum_ = other.pageNum_;
            dirty_ = other.dirty_;
            pinCount_ = other.pinCount_;
            other.data_ = nullptr;
            other.pageNum_ = -1;
        }
        return *this;
    }

    /**
     * Get raw data pointer
     */
    char* getData() { return data_; }
    const char* getData() const { return data_; }

    /**
     * Get page number
     */
    int getPageNum() const { return pageNum_; }
    void setPageNum(int pageNum) { pageNum_ = pageNum; }

    /**
     * Dirty flag management
     */
    bool isDirty() const { return dirty_; }
    void setDirty(bool dirty) { dirty_ = dirty; }
    void markDirty() { dirty_ = true; }

    /**
     * Pin count management for buffer pool
     */
    int getPinCount() const { return pinCount_; }
    void pin() { pinCount_++; }
    void unpin() { 
        if (pinCount_ > 0) pinCount_--; 
    }
    bool isPinned() const { return pinCount_ > 0; }

    /**
     * Clear page data
     */
    void clear() {
        std::memset(data_, 0, PAGE_SIZE);
        dirty_ = false;
    }

    /**
     * Write data to page at offset
     */
    void write(const void* src, size_t offset, size_t size) {
        if (offset + size > PAGE_SIZE) {
            throw std::out_of_range("Write exceeds page size");
        }
        std::memcpy(data_ + offset, src, size);
        dirty_ = true;
    }

    /**
     * Read data from page at offset
     */
    void read(void* dest, size_t offset, size_t size) const {
        if (offset + size > PAGE_SIZE) {
            throw std::out_of_range("Read exceeds page size");
        }
        std::memcpy(dest, data_ + offset, size);
    }

    /**
     * Template methods for structured data
     */
    template<typename T>
    void writeAt(const T& value, size_t offset) {
        write(&value, offset, sizeof(T));
    }

    template<typename T>
    T readAt(size_t offset) const {
        T value;
        read(&value, offset, sizeof(T));
        return value;
    }
};

#endif // PAGE_H
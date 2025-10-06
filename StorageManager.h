#ifndef STORAGE_MANAGER_H
#define STORAGE_MANAGER_H

#include <string>
#include <memory>
#include <stdexcept>
#include "storage_mgr.h"
#include "Page.h"

/**
 * StorageManager - C++ wrapper for the C storage manager
 * Provides exception-based error handling and RAII
 */
class StorageManager {
private:
    SM_FileHandle fileHandle_;
    std::string fileName_;
    bool isOpen_;

    /**
     * Convert RC codes to exceptions
     */
    void checkRC(RC rc, const std::string& operation) {
        if (rc != RC_OK) {
            throw std::runtime_error(operation + " failed with error code: " + std::to_string(rc));
        }
    }

public:
    /**
     * Constructor
     */
    StorageManager() : isOpen_(false) {
        initStorageManager();
    }

    /**
     * Destructor - ensures file is closed
     */
    ~StorageManager() {
        if (isOpen_) {
            try {
                close();
            } catch (...) {
                // Suppress exceptions in destructor
            }
        }
    }

    // Disable copy
    StorageManager(const StorageManager&) = delete;
    StorageManager& operator=(const StorageManager&) = delete;

    // Enable move
    StorageManager(StorageManager&& other) noexcept 
        : fileHandle_(other.fileHandle_),
          fileName_(std::move(other.fileName_)),
          isOpen_(other.isOpen_) {
        other.isOpen_ = false;
    }

    /**
     * Create a new page file
     */
    static void createFile(const std::string& fileName) {
        RC rc = createPageFile(const_cast<char*>(fileName.c_str()));
        if (rc != RC_OK) {
            throw std::runtime_error("Failed to create file: " + fileName);
        }
    }

    /**
     * Destroy (delete) a page file
     */
    static void destroyFile(const std::string& fileName) {
        RC rc = destroyPageFile(const_cast<char*>(fileName.c_str()));
        if (rc != RC_OK) {
            throw std::runtime_error("Failed to destroy file: " + fileName);
        }
    }

    /**
     * Open an existing file
     */
    void open(const std::string& fileName) {
        if (isOpen_) {
            throw std::runtime_error("A file is already open");
        }
        
        RC rc = openPageFile(const_cast<char*>(fileName.c_str()), &fileHandle_);
        checkRC(rc, "Open file");
        
        fileName_ = fileName;
        isOpen_ = true;
    }

    /**
     * Close the current file
     */
    void close() {
        if (!isOpen_) {
            return;
        }
        
        RC rc = closePageFile(&fileHandle_);
        checkRC(rc, "Close file");
        
        isOpen_ = false;
        fileName_.clear();
    }

    /**
     * Check if file is open
     */
    bool isOpen() const { return isOpen_; }

    /**
     * Get file name
     */
    std::string getFileName() const { return fileName_; }

    /**
     * Get total number of pages
     */
    int getTotalPages() const {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        return fileHandle_.totalNumPages;
    }

    /**
     * Get current page position
     */
    int getCurrentPosition() const {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        return getBlockPos(&fileHandle_);
    }

    /**
     * Read a page
     */
    void readPage(int pageNum, Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = readBlock(pageNum, &fileHandle_, page.getData());
        checkRC(rc, "Read page " + std::to_string(pageNum));
        
        page.setPageNum(pageNum);
        page.setDirty(false);
    }

    /**
     * Write a page
     */
    void writePage(int pageNum, Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = writeBlock(pageNum, &fileHandle_, page.getData());
        checkRC(rc, "Write page " + std::to_string(pageNum));
        
        page.setDirty(false);
    }

    /**
     * Read first page
     */
    void readFirstPage(Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = readFirstBlock(&fileHandle_, page.getData());
        checkRC(rc, "Read first page");
        
        page.setPageNum(0);
        page.setDirty(false);
    }

    /**
     * Read last page
     */
    void readLastPage(Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = readLastBlock(&fileHandle_, page.getData());
        checkRC(rc, "Read last page");
        
        page.setPageNum(fileHandle_.totalNumPages - 1);
        page.setDirty(false);
    }

    /**
     * Read next page
     */
    void readNextPage(Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = readNextBlock(&fileHandle_, page.getData());
        checkRC(rc, "Read next page");
        
        page.setPageNum(getBlockPos(&fileHandle_));
        page.setDirty(false);
    }

    /**
     * Read previous page
     */
    void readPreviousPage(Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = readPreviousBlock(&fileHandle_, page.getData());
        checkRC(rc, "Read previous page");
        
        page.setPageNum(getBlockPos(&fileHandle_));
        page.setDirty(false);
    }

    /**
     * Read current page
     */
    void readCurrentPage(Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = readCurrentBlock(&fileHandle_, page.getData());
        checkRC(rc, "Read current page");
        
        page.setPageNum(getBlockPos(&fileHandle_));
        page.setDirty(false);
    }

    /**
     * Write current page
     */
    void writeCurrentPage(Page& page) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = writeCurrentBlock(&fileHandle_, page.getData());
        checkRC(rc, "Write current page");
        
        page.setDirty(false);
    }

    /**
     * Append empty page
     */
    void appendEmptyPage() {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = appendEmptyBlock(&fileHandle_);
        checkRC(rc, "Append empty page");
    }

    /**
     * Ensure capacity
     */
    void ensureCapacity(int numberOfPages) {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        
        RC rc = ::ensureCapacity(numberOfPages, &fileHandle_);
        checkRC(rc, "Ensure capacity");
    }

    /**
     * Get file handle (for advanced usage)
     */
    SM_FileHandle* getFileHandle() {
        if (!isOpen_) {
            throw std::runtime_error("No file is open");
        }
        return &fileHandle_;
    }
};

#endif // STORAGE_MANAGER_H
#ifndef BUFFER_POOL_H
#define BUFFER_POOL_H

#include <vector>
#include <unordered_map>
#include <memory>
#include <stdexcept>
#include "Page.h"
#include "StorageManager.h"

/**
 * Buffer Pool Manager - Caches pages in memory
 * Implements LRU (Least Recently Used) replacement policy
 */
class BufferPool {
private:
    struct Frame {
        std::unique_ptr<Page> page;
        int lastUsed;
        
        Frame() : page(std::make_unique<Page>()), lastUsed(0) {}
    };

    std::vector<Frame> frames_;
    std::unordered_map<int, int> pageTable_;  // pageNum -> frameIndex
    StorageManager* storageManager_;
    int numFrames_;
    int clockTick_;
    
    // Statistics
    int numReads_;
    int numWrites_;
    int numHits_;
    int numMisses_;

    /**
     * Find victim frame using LRU policy
     */
    int findVictimFrame() {
        int victimFrame = 0;
        int oldestTime = frames_[0].lastUsed;
        
        for (int i = 1; i < numFrames_; i++) {
            if (!frames_[i].page->isPinned() && frames_[i].lastUsed < oldestTime) {
                victimFrame = i;
                oldestTime = frames_[i].lastUsed;
            }
        }
        
        // Check if victim is pinned
        if (frames_[victimFrame].page->isPinned()) {
            throw std::runtime_error("All frames are pinned, cannot evict");
        }
        
        return victimFrame;
    }

    /**
     * Evict a page from buffer pool
     */
    void evictPage(int frameIndex) {
        Page* page = frames_[frameIndex].page.get();
        
        // Write back if dirty
        if (page->isDirty()) {
            storageManager_->writePage(page->getPageNum(), *page);
            numWrites_++;
        }
        
        // Remove from page table
        pageTable_.erase(page->getPageNum());
        
        // Clear the page
        page->clear();
        page->setPageNum(-1);
    }

public:
    /**
     * Constructor
     */
    BufferPool(StorageManager* sm, int numFrames = 10) 
        : storageManager_(sm), 
          numFrames_(numFrames),
          clockTick_(0),
          numReads_(0),
          numWrites_(0),
          numHits_(0),
          numMisses_(0) {
        
        if (numFrames <= 0) {
            throw std::invalid_argument("Number of frames must be positive");
        }
        
        frames_.resize(numFrames);
    }

    /**
     * Destructor - flush all dirty pages
     */
    ~BufferPool() {
        try {
            flushAll();
        } catch (...) {
            // Suppress exceptions
        }
    }

    /**
     * Fetch a page from buffer pool
     */
    Page* fetchPage(int pageNum) {
        clockTick_++;
        
        // Check if page is in buffer
        auto it = pageTable_.find(pageNum);
        if (it != pageTable_.end()) {
            // Cache hit
            numHits_++;
            int frameIndex = it->second;
            frames_[frameIndex].lastUsed = clockTick_;
            return frames_[frameIndex].page.get();
        }
        
        // Cache miss
        numMisses_++;
        
        // Find a free frame or evict
        int frameIndex = -1;
        
        // Look for empty frame first
        for (int i = 0; i < numFrames_; i++) {
            if (frames_[i].page->getPageNum() == -1) {
                frameIndex = i;
                break;
            }
        }
        
        // No free frame, need to evict
        if (frameIndex == -1) {
            frameIndex = findVictimFrame();
            evictPage(frameIndex);
        }
        
        // Load page from disk
        Page* page = frames_[frameIndex].page.get();
        storageManager_->readPage(pageNum, *page);
        numReads_++;
        
        // Update metadata
        frames_[frameIndex].lastUsed = clockTick_;
        pageTable_[pageNum] = frameIndex;
        
        return page;
    }

    /**
     * Unpin a page (decrease pin count)
     */
    void unpinPage(int pageNum, bool isDirty) {
        auto it = pageTable_.find(pageNum);
        if (it == pageTable_.end()) {
            throw std::runtime_error("Page not in buffer pool");
        }
        
        int frameIndex = it->second;
        Page* page = frames_[frameIndex].page.get();
        
        page->unpin();
        
        if (isDirty) {
            page->markDirty();
        }
    }

    /**
     * Flush a specific page to disk
     */
    void flushPage(int pageNum) {
        auto it = pageTable_.find(pageNum);
        if (it == pageTable_.end()) {
            return;  // Page not in buffer
        }
        
        int frameIndex = it->second;
        Page* page = frames_[frameIndex].page.get();
        
        if (page->isDirty()) {
            storageManager_->writePage(pageNum, *page);
            page->setDirty(false);
            numWrites_++;
        }
    }

    /**
     * Flush all dirty pages to disk
     */
    void flushAll() {
        for (const auto& pair : pageTable_) {
            flushPage(pair.first);
        }
    }

    /**
     * Allocate a new page
     */
    Page* newPage(int& pageNum) {
        // Append empty page to file
        int currentPages = storageManager_->getTotalPages();
        storageManager_->appendEmptyPage();
        pageNum = currentPages;
        
        // Fetch the new page into buffer
        return fetchPage(pageNum);
    }

    /**
     * Delete a page (mark as free)
     */
    void deletePage(int pageNum) {
        // Remove from buffer if present
        auto it = pageTable_.find(pageNum);
        if (it != pageTable_.end()) {
            int frameIndex = it->second;
            Page* page = frames_[frameIndex].page.get();
            
            if (page->isPinned()) {
                throw std::runtime_error("Cannot delete pinned page");
            }
            
            // Clear without writing back
            pageTable_.erase(it);
            page->clear();
            page->setPageNum(-1);
        }
    }

    /**
     * Get statistics
     */
    int getNumReads() const { return numReads_; }
    int getNumWrites() const { return numWrites_; }
    int getNumHits() const { return numHits_; }
    int getNumMisses() const { return numMisses_; }
    
    double getHitRate() const {
        int total = numHits_ + numMisses_;
        return total > 0 ? static_cast<double>(numHits_) / total : 0.0;
    }

    /**
     * Print statistics
     */
    void printStats() const {
        std::cout << "Buffer Pool Statistics:\n";
        std::cout << "  Reads: " << numReads_ << "\n";
        std::cout << "  Writes: " << numWrites_ << "\n";
        std::cout << "  Hits: " << numHits_ << "\n";
        std::cout << "  Misses: " << numMisses_ << "\n";
        std::cout << "  Hit Rate: " << (getHitRate() * 100) << "%\n";
        std::cout << "  Pages in Buffer: " << pageTable_.size() << "/" << numFrames_ << "\n";
    }

    /**
     * Reset statistics
     */
    void resetStats() {
        numReads_ = 0;
        numWrites_ = 0;
        numHits_ = 0;
        numMisses_ = 0;
    }

    /**
     * Get number of frames
     */
    int getNumFrames() const { return numFrames_; }
    
    /**
     * Get number of pages in buffer
     */
    int getNumPagesInBuffer() const { return pageTable_.size(); }
};

#endif // BUFFER_POOL_H
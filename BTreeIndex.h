#ifndef BTREE_INDEX_H
#define BTREE_INDEX_H

#include <vector>
#include <algorithm>
#include "BufferPool.h"
#include "Record.h"

/**
 * BTreeIndex - B+ Tree index implementation for fast lookups
 * Stores keys and pointers to records
 */
class BTreeIndex {
public:
    struct KeyValue {
        int key;
        RecordID rid;
        
        KeyValue(int k = 0, RecordID r = RecordID()) 
            : key(k), rid(r) {}
        
        bool operator<(const KeyValue& other) const {
            return key < other.key;
        }
    };

private:
    struct BTreeNode {
        static const int MAX_KEYS = 100;  // Adjust based on page size
        
        bool isLeaf;
        int numKeys;
        KeyValue keys[MAX_KEYS];
        int children[MAX_KEYS + 1];  // Page numbers of children
        int nextLeaf;  // For leaf nodes, link to next leaf
        
        BTreeNode() : isLeaf(true), numKeys(0), nextLeaf(-1) {
            for (int i = 0; i <= MAX_KEYS; i++) {
                children[i] = -1;
            }
        }
        
        // Serialize to page
        void writeTo(Page* page) const {
            char* data = page->getData();
            int offset = 0;
            
            // Write header
            memcpy(data + offset, &isLeaf, sizeof(bool));
            offset += sizeof(bool);
            memcpy(data + offset, &numKeys, sizeof(int));
            offset += sizeof(int);
            memcpy(data + offset, &nextLeaf, sizeof(int));
            offset += sizeof(int);
            
            // Write keys and values
            for (int i = 0; i < numKeys; i++) {
                memcpy(data + offset, &keys[i].key, sizeof(int));
                offset += sizeof(int);
                memcpy(data + offset, &keys[i].rid.pageNum, sizeof(int));
                offset += sizeof(int);
                memcpy(data + offset, &keys[i].rid.slotNum, sizeof(int));
                offset += sizeof(int);
            }
            
            // Write children
            if (!isLeaf) {
                for (int i = 0; i <= numKeys; i++) {
                    memcpy(data + offset, &children[i], sizeof(int));
                    offset += sizeof(int);
                }
            }
            
            page->markDirty();
        }
        
        // Deserialize from page
        void readFrom(const Page* page) {
            const char* data = page->getData();
            int offset = 0;
            
            // Read header
            memcpy(&isLeaf, data + offset, sizeof(bool));
            offset += sizeof(bool);
            memcpy(&numKeys, data + offset, sizeof(int));
            offset += sizeof(int);
            memcpy(&nextLeaf, data + offset, sizeof(int));
            offset += sizeof(int);
            
            // Read keys and values
            for (int i = 0; i < numKeys; i++) {
                memcpy(&keys[i].key, data + offset, sizeof(int));
                offset += sizeof(int);
                memcpy(&keys[i].rid.pageNum, data + offset, sizeof(int));
                offset += sizeof(int);
                memcpy(&keys[i].rid.slotNum, data + offset, sizeof(int));
                offset += sizeof(int);
            }
            
            // Read children
            if (!isLeaf) {
                for (int i = 0; i <= numKeys; i++) {
                    memcpy(&children[i], data + offset, sizeof(int));
                    offset += sizeof(int);
                }
            }
        }
    };

    BufferPool* bufferPool_;
    int rootPageNum_;
    int numNodes_;

    /**
     * Search for key in node
     */
    int searchInNode(const BTreeNode& node, int key) const {
        int pos = 0;
        while (pos < node.numKeys && key > node.keys[pos].key) {
            pos++;
        }
        return pos;
    }

    /**
     * Insert into non-full node
     */
    void insertNonFull(int nodePageNum, const KeyValue& kv) {
        Page* nodePage = bufferPool_->fetchPage(nodePageNum);
        nodePage->pin();
        
        BTreeNode node;
        node.readFrom(nodePage);
        
        int pos = node.numKeys - 1;
        
        if (node.isLeaf) {
            // Shift keys to make room
            while (pos >= 0 && kv.key < node.keys[pos].key) {
                node.keys[pos + 1] = node.keys[pos];
                pos--;
            }
            
            // Insert new key
            node.keys[pos + 1] = kv;
            node.numKeys++;
            
            node.writeTo(nodePage);
            bufferPool_->unpinPage(nodePageNum, true);
        } else {
            // Find child to insert into
            while (pos >= 0 && kv.key < node.keys[pos].key) {
                pos--;
            }
            pos++;
            
            int childPageNum = node.children[pos];
            bufferPool_->unpinPage(nodePageNum, false);
            
            // Check if child is full
            Page* childPage = bufferPool_->fetchPage(childPageNum);
            childPage->pin();
            BTreeNode child;
            child.readFrom(childPage);
            bufferPool_->unpinPage(childPageNum, false);
            
            if (child.numKeys == BTreeNode::MAX_KEYS) {
                // Split child
                splitChild(nodePageNum, pos, childPageNum);
                
                // Determine which child to insert into
                nodePage = bufferPool_->fetchPage(nodePageNum);
                nodePage->pin();
                node.readFrom(nodePage);
                bufferPool_->unpinPage(nodePageNum, false);
                
                if (kv.key > node.keys[pos].key) {
                    pos++;
                }
            }
            
            insertNonFull(node.children[pos], kv);
        }
    }

    /**
     * Split a full child node
     */
    void splitChild(int parentPageNum, int childIndex, int childPageNum) {
        Page* childPage = bufferPool_->fetchPage(childPageNum);
        childPage->pin();
        
        BTreeNode fullChild;
        fullChild.readFrom(childPage);
        
        // Create new node
        int newPageNum;
        Page* newPage = bufferPool_->newPage(newPageNum);
        newPage->pin();
        numNodes_++;
        
        BTreeNode newNode;
        newNode.isLeaf = fullChild.isLeaf;
        
        int mid = BTreeNode::MAX_KEYS / 2;
        newNode.numKeys = BTreeNode::MAX_KEYS - mid - 1;
        
        // Copy upper half to new node
        for (int i = 0; i < newNode.numKeys; i++) {
            newNode.keys[i] = fullChild.keys[mid + 1 + i];
        }
        
        if (!fullChild.isLeaf) {
            for (int i = 0; i <= newNode.numKeys; i++) {
                newNode.children[i] = fullChild.children[mid + 1 + i];
            }
        } else {
            // Link leaf nodes
            newNode.nextLeaf = fullChild.nextLeaf;
            fullChild.nextLeaf = newPageNum;
        }
        
        fullChild.numKeys = mid;
        
        // Update parent
        Page* parentPage = bufferPool_->fetchPage(parentPageNum);
        parentPage->pin();
        
        BTreeNode parent;
        parent.readFrom(parentPage);
        
        // Shift keys and children in parent
        for (int i = parent.numKeys; i > childIndex; i--) {
            parent.keys[i] = parent.keys[i - 1];
            parent.children[i + 1] = parent.children[i];
        }
        
        parent.keys[childIndex] = fullChild.keys[mid];
        parent.children[childIndex + 1] = newPageNum;
        parent.numKeys++;
        
        // Write back all nodes
        fullChild.writeTo(childPage);
        newNode.writeTo(newPage);
        parent.writeTo(parentPage);
        
        bufferPool_->unpinPage(childPageNum, true);
        bufferPool_->unpinPage(newPageNum, true);
        bufferPool_->unpinPage(parentPageNum, true);
    }

    /**
     * Search for key starting from node
     */
    bool searchFromNode(int nodePageNum, int key, RecordID& result) const {
        if (nodePageNum == -1) {
            return false;
        }
        
        Page* nodePage = bufferPool_->fetchPage(nodePageNum);
        nodePage->pin();
        
        BTreeNode node;
        node.readFrom(nodePage);
        
        int pos = searchInNode(node, key);
        
        if (node.isLeaf) {
            bufferPool_->unpinPage(nodePageNum, false);
            
            if (pos < node.numKeys && node.keys[pos].key == key) {
                result = node.keys[pos].rid;
                return true;
            }
            return false;
        } else {
            int childPageNum;
            
            if (pos < node.numKeys && key == node.keys[pos].key) {
                childPageNum = node.children[pos + 1];
            } else {
                childPageNum = node.children[pos];
            }
            
            bufferPool_->unpinPage(nodePageNum, false);
            return searchFromNode(childPageNum, key, result);
        }
    }

public:
    /**
     * Constructor
     */
    BTreeIndex(BufferPool* bufferPool) 
        : bufferPool_(bufferPool), 
          rootPageNum_(-1),
          numNodes_(0) {}

    /**
     * Initialize new index
     */
    void create() {
        // Create root node
        Page* rootPage = bufferPool_->newPage(rootPageNum_);
        rootPage->pin();
        numNodes_++;
        
        BTreeNode root;
        root.isLeaf = true;
        root.numKeys = 0;
        
        root.writeTo(rootPage);
        bufferPool_->unpinPage(rootPageNum_, true);
    }

    /**
     * Insert key-value pair
     */
    void insert(int key, const RecordID& rid) {
        if (rootPageNum_ == -1) {
            create();
        }
        
        KeyValue kv(key, rid);
        
        // Check if root is full
        Page* rootPage = bufferPool_->fetchPage(rootPageNum_);
        rootPage->pin();
        
        BTreeNode root;
        root.readFrom(rootPage);
        bufferPool_->unpinPage(rootPageNum_, false);
        
        if (root.numKeys == BTreeNode::MAX_KEYS) {
            // Create new root
            int newRootPageNum;
            Page* newRootPage = bufferPool_->newPage(newRootPageNum);
            newRootPage->pin();
            numNodes_++;
            
            BTreeNode newRoot;
            newRoot.isLeaf = false;
            newRoot.numKeys = 0;
            newRoot.children[0] = rootPageNum_;
            
            newRoot.writeTo(newRootPage);
            bufferPool_->unpinPage(newRootPageNum, true);
            
            // Split old root
            splitChild(newRootPageNum, 0, rootPageNum_);
            rootPageNum_ = newRootPageNum;
        }
        
        insertNonFull(rootPageNum_, kv);
    }

    /**
     * Search for key
     */
    bool search(int key, RecordID& result) const {
        return searchFromNode(rootPageNum_, key, result);
    }

    /**
     * Range query - find all keys in [minKey, maxKey]
     */
    std::vector<RecordID> rangeSearch(int minKey, int maxKey) const {
        std::vector<RecordID> results;
        
        if (rootPageNum_ == -1) {
            return results;
        }
        
        // Find leftmost leaf containing minKey
        int nodePageNum = rootPageNum_;
        
        while (true) {
            Page* nodePage = bufferPool_->fetchPage(nodePageNum);
            nodePage->pin();
            
            BTreeNode node;
            node.readFrom(nodePage);
            
            if (node.isLeaf) {
                bufferPool_->unpinPage(nodePageNum, false);
                
                // Scan leaves for range
                while (nodePageNum != -1) {
                    nodePage = bufferPool_->fetchPage(nodePageNum);
                    nodePage->pin();
                    node.readFrom(nodePage);
                    
                    for (int i = 0; i < node.numKeys; i++) {
                        if (node.keys[i].key >= minKey && node.keys[i].key <= maxKey) {
                            results.push_back(node.keys[i].rid);
                        }
                        if (node.keys[i].key > maxKey) {
                            bufferPool_->unpinPage(nodePageNum, false);
                            return results;
                        }
                    }
                    
                    nodePageNum = node.nextLeaf;
                    bufferPool_->unpinPage(nodePage->getPageNum(), false);
                }
                
                break;
            } else {
                int pos = searchInNode(node, minKey);
                nodePageNum = node.children[pos];
                bufferPool_->unpinPage(nodePage->getPageNum(), false);
            }
        }
        
        return results;
    }

    /**
     * Get root page number
     */
    int getRootPageNum() const { return rootPageNum_; }
    
    /**
     * Get number of nodes
     */
    int getNumNodes() const { return numNodes_; }

    /**
     * Print tree structure (for debugging)
     */
    void printTree() const {
        if (rootPageNum_ == -1) {
            std::cout << "Empty tree\n";
            return;
        }
        printNode(rootPageNum_, 0);
    }

private:
    void printNode(int nodePageNum, int level) const {
        if (nodePageNum == -1) return;
        
        Page* nodePage = bufferPool_->fetchPage(nodePageNum);
        nodePage->pin();
        
        BTreeNode node;
        node.readFrom(nodePage);
        
        // Indent based on level
        for (int i = 0; i < level; i++) {
            std::cout << "  ";
        }
        
        std::cout << "Node " << nodePageNum << " (" 
                  << (node.isLeaf ? "leaf" : "internal") << "): ";
        
        for (int i = 0; i < node.numKeys; i++) {
            std::cout << node.keys[i].key << " ";
        }
        std::cout << "\n";
        
        if (!node.isLeaf) {
            for (int i = 0; i <= node.numKeys; i++) {
                printNode(node.children[i], level + 1);
            }
        }
        
        bufferPool_->unpinPage(nodePageNum, false);
    }
};

#endif // BTREE_INDEX_H
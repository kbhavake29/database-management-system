# Storage Manager API Examples

This document provides practical examples of using the Storage Manager API.

## Table of Contents
1. [Basic Operations](#basic-operations)
2. [Sequential Access Patterns](#sequential-access-patterns)
3. [Random Access Patterns](#random-access-patterns)
4. [Error Handling](#error-handling)
5. [Advanced Use Cases](#advanced-use-cases)

## Basic Operations

### Creating and Opening a File

```c
#include "storage_mgr.h"
#include <stdlib.h>

int main() {
    SM_FileHandle fh;
    RC rc;
    
    // Initialize the storage manager
    initStorageManager();
    
    // Create a new page file
    rc = createPageFile("mydata.bin");
    if (rc != RC_OK) {
        printf("Error creating file\n");
        return 1;
    }
    
    // Open the file
    rc = openPageFile("mydata.bin", &fh);
    if (rc != RC_OK) {
        printf("Error opening file\n");
        return 1;
    }
    
    printf("File opened successfully!\n");
    printf("Total pages: %d\n", fh.totalNumPages);
    
    // Close the file
    closePageFile(&fh);
    
    return 0;
}
```

### Writing Data to a Page

```c
void writeSimpleData() {
    SM_FileHandle fh;
    SM_PageHandle ph;
    RC rc;
    
    // Allocate memory for a page
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    
    // Fill the page with some data
    for (int i = 0; i < PAGE_SIZE; i++) {
        ph[i] = 'A' + (i % 26);  // Fill with A-Z pattern
    }
    
    // Open file
    openPageFile("mydata.bin", &fh);
    
    // Write to first page
    rc = writeBlock(0, &fh, ph);
    if (rc == RC_OK) {
        printf("Data written successfully!\n");
    }
    
    // Cleanup
    free(ph);
    closePageFile(&fh);
}
```

### Reading Data from a Page

```c
void readSimpleData() {
    SM_FileHandle fh;
    SM_PageHandle ph;
    RC rc;
    
    // Allocate memory
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    
    // Open file
    openPageFile("mydata.bin", &fh);
    
    // Read first page
    rc = readBlock(0, &fh, ph);
    if (rc == RC_OK) {
        printf("First 10 bytes: ");
        for (int i = 0; i < 10; i++) {
            printf("%c ", ph[i]);
        }
        printf("\n");
    }
    
    // Cleanup
    free(ph);
    closePageFile(&fh);
}
```

## Sequential Access Patterns

### Reading All Pages Sequentially

```c
void readAllPages() {
    SM_FileHandle fh;
    SM_PageHandle ph;
    RC rc;
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("mydata.bin", &fh);
    
    // Read first page
    rc = readFirstBlock(&fh, ph);
    
    // Read remaining pages
    for (int i = 1; i < fh.totalNumPages; i++) {
        rc = readNextBlock(&fh, ph);
        if (rc == RC_OK) {
            printf("Read page %d\n", i);
            // Process page data...
        }
    }
    
    free(ph);
    closePageFile(&fh);
}
```

### Writing Multiple Pages

```c
void writeMultiplePages(int numPages) {
    SM_FileHandle fh;
    SM_PageHandle ph;
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("mydata.bin", &fh);
    
    // Ensure file has enough capacity
    ensureCapacity(numPages, &fh);
    
    // Write each page with different data
    for (int i = 0; i < numPages; i++) {
        // Fill page with page-specific data
        for (int j = 0; j < PAGE_SIZE; j++) {
            ph[j] = (char)('0' + (i % 10));
        }
        
        // Write the page
        writeBlock(i, &fh, ph);
        printf("Wrote page %d\n", i);
    }
    
    free(ph);
    closePageFile(&fh);
}
```

### Scanning Backwards

```c
void scanBackwards() {
    SM_FileHandle fh;
    SM_PageHandle ph;
    RC rc;
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("mydata.bin", &fh);
    
    // Start from last page
    rc = readLastBlock(&fh, ph);
    printf("Last page data: %c\n", ph[0]);
    
    // Read backwards
    while (getBlockPos(&fh) > 0) {
        rc = readPreviousBlock(&fh, ph);
        if (rc == RC_OK) {
            printf("Page %d data: %c\n", getBlockPos(&fh), ph[0]);
        }
    }
    
    free(ph);
    closePageFile(&fh);
}
```

## Random Access Patterns

### Updating Specific Pages

```c
void updateSpecificPages(int *pageNumbers, int count) {
    SM_FileHandle fh;
    SM_PageHandle ph;
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("mydata.bin", &fh);
    
    for (int i = 0; i < count; i++) {
        int pageNum = pageNumbers[i];
        
        // Read current page
        readBlock(pageNum, &fh, ph);
        
        // Modify data (example: increment all bytes)
        for (int j = 0; j < PAGE_SIZE; j++) {
            ph[j] = ph[j] + 1;
        }
        
        // Write back
        writeBlock(pageNum, &fh, ph);
        printf("Updated page %d\n", pageNum);
    }
    
    free(ph);
    closePageFile(&fh);
}
```

### Sparse File Access

```c
void sparseAccess() {
    SM_FileHandle fh;
    SM_PageHandle ph;
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("mydata.bin", &fh);
    
    // Ensure we have at least 100 pages
    ensureCapacity(100, &fh);
    
    // Write to pages 0, 10, 20, 30, etc.
    for (int i = 0; i < 100; i += 10) {
        memset(ph, 'X', PAGE_SIZE);
        writeBlock(i, &fh, ph);
        printf("Wrote to page %d\n", i);
    }
    
    free(ph);
    closePageFile(&fh);
}
```

## Error Handling

### Comprehensive Error Checking

```c
void robustFileOperation() {
    SM_FileHandle fh;
    SM_PageHandle ph;
    RC rc;
    
    // Allocate page
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    if (ph == NULL) {
        printf("Memory allocation failed\n");
        return;
    }
    
    // Try to open file
    rc = openPageFile("mydata.bin", &fh);
    if (rc == RC_FILE_NOT_FOUND) {
        printf("File not found, creating new file...\n");
        rc = createPageFile("mydata.bin");
        if (rc != RC_OK) {
            printf("Failed to create file\n");
            free(ph);
            return;
        }
        rc = openPageFile("mydata.bin", &fh);
    }
    
    if (rc != RC_OK) {
        printf("Failed to open file\n");
        free(ph);
        return;
    }
    
    // Try to read a page
    rc = readBlock(0, &fh, ph);
    switch(rc) {
        case RC_OK:
            printf("Read successful\n");
            break;
        case RC_READ_NON_EXISTING_PAGE:
            printf("Page doesn't exist\n");
            break;
        case RC_FILE_HANDLE_NOT_INIT:
            printf("File handle not initialized\n");
            break;
        default:
            printf("Unknown error: %d\n", rc);
    }
    
    // Cleanup
    free(ph);
    closePageFile(&fh);
}
```

### Validating Page Numbers

```c
RC safeReadBlock(int pageNum, SM_FileHandle *fh, SM_PageHandle ph) {
    // Validate page number
    if (pageNum < 0) {
        printf("Error: Negative page number\n");
        return RC_READ_NON_EXISTING_PAGE;
    }
    
    if (pageNum >= fh->totalNumPages) {
        printf("Error: Page %d doesn't exist (total pages: %d)\n",
               pageNum, fh->totalNumPages);
        return RC_READ_NON_EXISTING_PAGE;
    }
    
    // Safe to read
    return readBlock(pageNum, fh, ph);
}
```

## Advanced Use Cases

### Implementing a Simple Database Table

```c
typedef struct {
    int id;
    char name[50];
    int age;
    float salary;
} Employee;

void storeEmployees(Employee *employees, int count) {
    SM_FileHandle fh;
    SM_PageHandle ph;
    int recordsPerPage = PAGE_SIZE / sizeof(Employee);
    int pagesNeeded = (count + recordsPerPage - 1) / recordsPerPage;
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    createPageFile("employees.bin");
    openPageFile("employees.bin", &fh);
    ensureCapacity(pagesNeeded, &fh);
    
    int recordIndex = 0;
    for (int pageNum = 0; pageNum < pagesNeeded; pageNum++) {
        // Clear page
        memset(ph, 0, PAGE_SIZE);
        
        // Copy records to page
        Employee *pageRecords = (Employee *)ph;
        int recordsThisPage = 
            (count - recordIndex < recordsPerPage) ? 
            (count - recordIndex) : recordsPerPage;
        
        for (int i = 0; i < recordsThisPage; i++) {
            pageRecords[i] = employees[recordIndex++];
        }
        
        // Write page
        writeBlock(pageNum, &fh, ph);
    }
    
    free(ph);
    closePageFile(&fh);
    printf("Stored %d employees in %d pages\n", count, pagesNeeded);
}

void loadEmployees(Employee *employees, int maxCount, int *actualCount) {
    SM_FileHandle fh;
    SM_PageHandle ph;
    int recordsPerPage = PAGE_SIZE / sizeof(Employee);
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("employees.bin", &fh);
    
    int recordIndex = 0;
    for (int pageNum = 0; pageNum < fh.totalNumPages && recordIndex < maxCount; pageNum++) {
        readBlock(pageNum, &fh, ph);
        
        Employee *pageRecords = (Employee *)ph;
        int recordsThisPage = 
            (maxCount - recordIndex < recordsPerPage) ? 
            (maxCount - recordIndex) : recordsPerPage;
        
        for (int i = 0; i < recordsThisPage; i++) {
            // Check if record is valid (non-zero ID)
            if (pageRecords[i].id != 0) {
                employees[recordIndex++] = pageRecords[i];
            }
        }
    }
    
    *actualCount = recordIndex;
    free(ph);
    closePageFile(&fh);
}
```

### Implementing a Simple Log File

```c
typedef struct {
    time_t timestamp;
    char message[200];
    int severity;
} LogEntry;

void appendLogEntry(LogEntry entry) {
    SM_FileHandle fh;
    SM_PageHandle ph;
    int entriesPerPage = PAGE_SIZE / sizeof(LogEntry);
    
    ph = (SM_PageHandle) malloc(PAGE_SIZE);
    openPageFile("logfile.bin", &fh);
    
    // Calculate which page to write to
    int totalEntries = fh.totalNumPages * entriesPerPage;
    int targetPage = totalEntries / entriesPerPage;
    int offsetInPage = totalEntries % entriesPerPage;
    
    // Ensure capacity
    ensureCapacity(targetPage + 1, &fh);
    
    // Read current page (if not the first entry in page)
    if (offsetInPage > 0) {
        readBlock(targetPage, &fh, ph);
    } else {
        memset(ph, 0, PAGE_SIZE);
    }
    
    // Add new entry
    LogEntry *entries = (LogEntry *)ph;
    entries[offsetInPage] = entry;
    
    // Write back
    writeBlock(targetPage, &fh, ph);
    
    free(ph);
    closePageFile(&fh);
}
```

### Implementing Page Caching

```c
typedef struct {
    int pageNum;
    char *data;
    int dirty;  // 1 if modified, 0 otherwise
} CachedPage;

typedef struct {
    SM_FileHandle *fh;
    CachedPage *cache;
    int cacheSize;
    int nextSlot;  // Simple round-robin
} PageCache;

PageCache* createCache(SM_FileHandle *fh, int size) {
    PageCache *cache = malloc(sizeof(PageCache));
    cache->fh = fh;
    cache->cacheSize = size;
    cache->cache = calloc(size, sizeof(CachedPage));
    cache->nextSlot = 0;
    
    for (int i = 0; i < size; i++) {
        cache->cache[i].pageNum = -1;
        cache->cache[i].data = malloc(PAGE_SIZE);
        cache->cache[i].dirty = 0;
    }
    
    return cache;
}

RC cachedReadBlock(PageCache *cache, int pageNum, SM_PageHandle ph) {
    // Check if page is in cache
    for (int i = 0; i < cache->cacheSize; i++) {
        if (cache->cache[i].pageNum == pageNum) {
            memcpy(ph, cache->cache[i].data, PAGE_SIZE);
            printf("Cache hit for page %d\n", pageNum);
            return RC_OK;
        }
    }
    
    // Cache miss - read from disk
    printf("Cache miss for page %d\n", pageNum);
    RC rc = readBlock(pageNum, cache->fh, ph);
    if (rc != RC_OK) return rc;
    
    // Add to cache (evict oldest if full)
    int slot = cache->nextSlot;
    
    // Write back if dirty
    if (cache->cache[slot].dirty) {
        writeBlock(cache->cache[slot].pageNum, cache->fh, 
                   cache->cache[slot].data);
    }
    
    // Store new page
    cache->cache[slot].pageNum = pageNum;
    memcpy(cache->cache[slot].data, ph, PAGE_SIZE);
    cache->cache[slot].dirty = 0;
    
    cache->nextSlot = (cache->nextSlot + 1) % cache->cacheSize;
    
    return RC_OK;
}

void flushCache(PageCache *cache) {
    for (int i = 0; i < cache->cacheSize; i++) {
        if (cache->cache[i].dirty && cache->cache[i].pageNum != -1) {
            writeBlock(cache->cache[i].pageNum, cache->fh, 
                       cache->cache[i].data);
            cache->cache[i].dirty = 0;
        }
    }
}
```

## Best Practices

### 1. Always Check Return Codes
```c
RC rc = writeBlock(0, &fh, ph);
if (rc != RC_OK) {
    // Handle error appropriately
}
```

### 2. Free Allocated Memory
```c
SM_PageHandle ph = malloc(PAGE_SIZE);
// ... use ph ...
free(ph);  // Don't forget!
```

### 3. Close Files
```c
openPageFile("data.bin", &fh);
// ... operations ...
closePageFile(&fh);  // Always close
```

### 4. Initialize Before Use
```c
initStorageManager();  // Call once at program start
```

### 5. Check Capacity Before Writing
```c
if (pageNum >= fh.totalNumPages) {
    ensureCapacity(pageNum + 1, &fh);
}
writeBlock(pageNum, &fh, ph);
```

## Common Pitfalls

### 1. Forgetting to Initialize
```c
// WRONG
SM_FileHandle fh;
readBlock(0, &fh, ph);  // Undefined behavior!

// CORRECT
SM_FileHandle fh;
openPageFile("data.bin", &fh);
readBlock(0, &fh, ph);
```

### 2. Buffer Overflow
```c
// WRONG
char smallBuffer[100];
readBlock(0, &fh, smallBuffer);  // Buffer overflow!

// CORRECT
SM_PageHandle ph = malloc(PAGE_SIZE);
readBlock(0, &fh, ph);
```

### 3. Not Checking File Existence
```c
// WRONG
openPageFile("nonexistent.bin", &fh);  // Will fail!

// CORRECT
RC rc = openPageFile("nonexistent.bin", &fh);
if (rc == RC_FILE_NOT_FOUND) {
    createPageFile("nonexistent.bin");
    openPageFile("nonexistent.bin", &fh);
}
```

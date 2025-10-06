# Storage Manager Architecture

## Overview

The Storage Manager is a low-level component that provides page-based file management functionality. It acts as an abstraction layer between the file system and higher-level database components, managing fixed-size pages within files.

## System Architecture

```
┌─────────────────────────────────────────┐
│     Database Management System          │
├─────────────────────────────────────────┤
│                                         │
│  ┌───────────────────────────────┐     │
│  │   Storage Manager (this)      │     │
│  │  - Page File Operations       │     │
│  │  - Block Read/Write           │     │
│  │  - File Handle Management     │     │
│  └───────────────────────────────┘     │
│              ↓                          │
│  ┌───────────────────────────────┐     │
│  │   Operating System            │     │
│  │   File System (stdio.h)       │     │
│  └───────────────────────────────┘     │
└─────────────────────────────────────────┘
```

## Core Concepts

### Page-Based Storage
- **Page Size**: Fixed at `PAGE_SIZE` bytes (typically 4KB)
- **Page Numbering**: Zero-indexed (0, 1, 2, ...)
- **Page Organization**: Sequential pages within a single file

### File Handle
The `SM_FileHandle` structure maintains metadata about open files:
- `fileName`: Name of the physical file
- `totalNumPages`: Total number of pages in the file
- `curPagePos`: Current position pointer (for sequential access)
- `mgmtInfo`: Additional management information

## Component Architecture

### 1. Initialization Layer
**Purpose**: Setup and teardown of storage manager resources

```
initStorageManager()
    ↓
Initialize global structures
Set default values
```

### 2. File Management Layer
**Purpose**: Create, open, close, and destroy page files

```
createPageFile(fileName)
    ↓
Create physical file
Initialize first empty page
Write zeros to disk

openPageFile(fileName, fHandle)
    ↓
Open file for R/W
Calculate totalNumPages
Initialize file handle

closePageFile(fHandle)
    ↓
Clean up resources
Clear file handle

destroyPageFile(fileName)
    ↓
Remove file from disk
```

### 3. Read Operations Layer
**Purpose**: Read blocks from disk into memory

```
readBlock(pageNum, fHandle, memPage)
    ↓
Seek to page position
Read PAGE_SIZE bytes
Update current position

Convenience Functions:
- readFirstBlock()    → readBlock(0, ...)
- readLastBlock()     → readBlock(totalNumPages-1, ...)
- readCurrentBlock()  → readBlock(curPagePos, ...)
- readNextBlock()     → readBlock(curPagePos+1, ...)
- readPreviousBlock() → readBlock(curPagePos-1, ...)
```

### 4. Write Operations Layer
**Purpose**: Write blocks from memory to disk

```
writeBlock(pageNum, fHandle, memPage)
    ↓
Seek to page position
Write PAGE_SIZE bytes
Flush to disk

writeCurrentBlock(fHandle, memPage)
    ↓
Write to current position

appendEmptyBlock(fHandle)
    ↓
Append new page filled with '\0'
Increment totalNumPages

ensureCapacity(numberOfPages, fHandle)
    ↓
Check if totalNumPages >= numberOfPages
If not, append empty blocks
```

## Data Flow

### Read Operation Flow
```
Application Request
    ↓
readBlock(pageNum, fHandle, memPage)
    ↓
Validate: fHandle initialized?
    ↓
Validate: pageNum < totalNumPages?
    ↓
fseek(file, pageNum * PAGE_SIZE)
    ↓
fread(memPage, 1, PAGE_SIZE, file)
    ↓
Update curPagePos
    ↓
Return RC_OK or error code
```

### Write Operation Flow
```
Application Request
    ↓
writeBlock(pageNum, fHandle, memPage)
    ↓
Validate: fHandle initialized?
    ↓
fseek(file, pageNum * PAGE_SIZE)
    ↓
fwrite(memPage, 1, PAGE_SIZE, file)
    ↓
fflush(file) - ensure written to disk
    ↓
Update curPagePos
    ↓
Return RC_OK or error code
```

## Error Handling Strategy

### Error Codes
- `RC_OK`: Successful operation
- `RC_FILE_NOT_FOUND`: File doesn't exist
- `RC_FILE_HANDLE_NOT_INIT`: File handle not initialized
- `RC_WRITE_FAILED`: Write operation failed
- `RC_READ_NON_EXISTING_PAGE`: Attempting to read invalid page
- `RC_FILE_SEEK_FAILED`: Seek operation failed

### Error Propagation
```
Low-Level Function (fopen, fread, fwrite)
    ↓ (returns NULL or error)
Storage Manager Function
    ↓ (returns RC_ERROR_CODE)
Application Layer
    ↓ (handles error appropriately)
```

## Memory Management

### Responsibilities
1. **Application**: Allocates memory for `memPage` buffer
2. **Storage Manager**: 
   - Manages file handles
   - Opens/closes files
   - Does NOT allocate page memory
3. **OS**: Manages file I/O buffers

### Lifecycle
```
malloc(PAGE_SIZE) → Application allocates
    ↓
readBlock/writeBlock → Storage Manager uses
    ↓
free() → Application deallocates
```

## Performance Considerations

### Sequential Access Optimization
- Maintains `curPagePos` to avoid repeated seeks
- Functions like `readNextBlock()` leverage sequential position

### I/O Optimization
- Uses buffered I/O (stdio.h functions)
- `fflush()` called after writes to ensure durability

### File Handle Caching
- File opened/closed per operation to avoid resource leaks
- Trade-off: Safety vs. performance

## Design Decisions

### Why Page-Based?
- **Fixed Size**: Simplifies address calculation
- **Alignment**: Matches OS page size for efficiency
- **Predictability**: Easier buffer management

### Why C and stdio.h?
- **Low-level control**: Direct file system access
- **Portability**: Standard C library works everywhere
- **Performance**: Minimal overhead

### Why Separate Read/Write Functions?
- **Clarity**: Clear intent in code
- **Error Handling**: Specific error messages
- **Convenience**: Helper functions for common patterns

## Testing Strategy

### Unit Tests Cover:
1. File creation and deletion
2. Reading/writing at various positions
3. Boundary conditions (first/last page)
4. Error conditions (invalid handles, missing files)
5. Capacity management

### Test Flow
```
test_assign_1.c
    ↓
Test Case 1: File Creation
Test Case 2: Read/Write Operations
Test Case 3: Edge Cases
    ↓
Assert results
Report pass/fail
```

## Future Enhancements

### Potential Improvements
1. **Caching Layer**: Keep recently accessed pages in memory
2. **Concurrent Access**: Add locking mechanisms
3. **Compression**: Compress pages on disk
4. **Checksums**: Detect data corruption
5. **Transaction Support**: ACID properties for writes

### Scalability Considerations
- Large files (>2GB): Use 64-bit file operations
- Many concurrent operations: Thread-safe file handles
- High throughput: Asynchronous I/O operations

## Integration Points

### Used By (Higher Layers)
- Buffer Manager
- Record Manager
- Index Manager

### Uses (Lower Layers)
- C Standard Library (stdio.h, stdlib.h, string.h)
- Operating System File System

## Dependencies

```
storage_mgr.h
    ├── dberror.h (Error codes and handling)
    └── test_helper.h (Testing utilities)

storage_mgr.c
    ├── stdio.h (File I/O)
    ├── stdlib.h (Memory allocation)
    └── string.h (String operations)
```

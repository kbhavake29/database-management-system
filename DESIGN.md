# Storage Manager Design Document

## Overview

This document explains the design decisions, implementation details, and rationale behind the Storage Manager component.

## Design Goals

### Primary Goals
1. **Simplicity**: Easy to understand and maintain
2. **Reliability**: Robust error handling and data integrity
3. **Performance**: Efficient I/O operations
4. **Portability**: Works across different POSIX systems

### Non-Goals
- Thread safety (single-threaded assumption)
- Network file systems
- Advanced features like caching or compression

## Design Patterns

### 1. Handle Pattern
The `SM_FileHandle` structure acts as an opaque handle:

```c
typedef struct SM_FileHandle {
    char *fileName;
    int totalNumPages;
    int curPagePos;
    void *mgmtInfo;
} SM_FileHandle;
```

**Benefits**:
- Encapsulation: Internal details hidden from clients
- Flexibility: Can change internal implementation
- State management: Maintains file metadata

### 2. Resource Acquisition Is Initialization (RAII-like)
Though C doesn't have RAII, we follow similar principles:

```c
openPageFile()   // Acquire resource
// ... use resource
closePageFile()  // Release resource
```

**Implementation**:
- Clear ownership semantics
- Explicit cleanup functions
- Error codes guide proper resource management

### 3. Strategy Pattern (Implicit)
Different read functions share common implementation:

```c
RC readBlock(int pageNum, ...);

RC readFirstBlock(...) {
    return readBlock(0, fHandle, memPage);
}

RC readLastBlock(...) {
    return readBlock(fHandle->totalNumPages - 1, ...);
}
```

**Benefits**:
- Code reuse
- Consistent behavior
- Easy to maintain

## Implementation Details

### File I/O Strategy

#### Choice: stdio.h over POSIX I/O
We chose standard C library functions (`fopen`, `fread`, `fwrite`) instead of POSIX system calls (`open`, `read`, `write`).

**Rationale**:
- **Portability**: stdio.h is standard across all C implementations
- **Buffering**: Automatic buffering improves performance
- **Simplicity**: Higher-level API is easier to use
- **Error handling**: Consistent error reporting

**Trade-offs**:
- Less control over buffering behavior
- Can't use advanced features like direct I/O
- File descriptor limits still apply

#### File Opening Strategy
Files are opened and closed for each operation rather than kept open.

**Rationale**:
- **Safety**: Reduces risk of corruption from crashes
- **Resource management**: Avoids file descriptor exhaustion
- **Simplicity**: No need to track open file states

**Trade-offs**:
- Performance: Overhead of repeated open/close
- Could be optimized with file handle caching in future

### Page Addressing

#### Formula
```
Byte offset = pageNum * PAGE_SIZE
```

**Properties**:
- **O(1) access**: Direct calculation, no seek overhead
- **Alignment**: Natural alignment for OS page cache
- **Predictability**: Easy to reason about file layout

#### Example
```
PAGE_SIZE = 4096 bytes

Page 0: bytes 0-4095
Page 1: bytes 4096-8191
Page 2: bytes 8192-12287
...
```

### Error Handling Philosophy

#### Error Code Approach
We return error codes rather than using exceptions or error flags.

**Rationale**:
- C doesn't have exceptions
- Explicit error checking forces clients to handle errors
- Error codes are clear and traceable

#### Error Code Hierarchy
```
RC_OK (0)                      - Success
RC_FILE_NOT_FOUND              - File doesn't exist
RC_FILE_HANDLE_NOT_INIT        - Handle not initialized
RC_WRITE_FAILED                - Write operation failed
RC_READ_NON_EXISTING_PAGE      - Invalid page access
...
```

**Design principle**: Each error code indicates a specific, actionable problem

### Memory Management

#### Responsibility Split
```
┌──────────────────┬─────────────────────┐
│ Component        │ Responsibility      │
├──────────────────┼─────────────────────┤
│ Client           │ Allocate memPage    │
│ Client           │ Free memPage        │
│ Storage Manager  │ Manage file handles │
│ Storage Manager  │ Open/close files    │
│ OS               │ I/O buffering       │
└──────────────────┴─────────────────────┘
```

**Rationale**:
- **Clear ownership**: No ambiguity about who owns what
- **Flexibility**: Client controls memory allocation strategy
- **Safety**: Less chance of memory leaks

#### Example
```c
// Client code
SM_PageHandle page = malloc(PAGE_SIZE);  // Client allocates
readBlock(0, &fh, page);                 // SM uses
// ... use page ...
free(page);                              // Client frees
```

## Data Structures

### File Handle Design

```c
typedef struct SM_FileHandle {
    char *fileName;      // Dynamic allocation for flexibility
    int totalNumPages;   // Cached for performance
    int curPagePos;      // Sequential access optimization
    void *mgmtInfo;      // Extensibility point
} SM_FileHandle;
```

**Design decisions**:
- `fileName` is dynamically allocated for variable-length names
- `totalNumPages` is cached to avoid repeated stat() calls
- `curPagePos` enables efficient sequential access
- `mgmtInfo` provides extension point without breaking API

### Page Handle
```c
typedef char* SM_PageHandle;
```

**Rationale**:
- Simple byte buffer
- Client has full control over allocation
- Type alias improves code readability

## Algorithms

### writeBlock Implementation

```
1. Validate inputs
   - Check file handle initialized
   - Check page number valid
   
2. Open file (r+b mode)
   - Binary mode for exact byte control
   - Read+write for in-place updates
   
3. Seek to position
   - Calculate: pageNum * PAGE_SIZE
   - Use fseek for random access
   
4. Write data
   - Use fwrite for block write
   - Write exactly PAGE_SIZE bytes
   
5. Flush
   - Call fflush to ensure durability
   
6. Update metadata
   - Set curPagePos
   
7. Close file
   - Release file descriptor
   
8. Return status
```

**Key features**:
- Validation before I/O
- Explicit flush for durability
- Atomic updates (write + flush)

### ensureCapacity Implementation

```
1. Check current capacity
   totalNumPages vs numberOfPages
   
2. If insufficient:
   while (totalNumPages < numberOfPages):
       appendEmptyBlock()
       
3. Return RC_OK
```

**Design choice**: Append blocks one at a time rather than in bulk

**Rationale**:
- Simpler implementation
- Easier to track progress
- Can easily add progress reporting

**Future optimization**: Bulk append for better performance

## Performance Considerations

### Sequential Access Optimization
The `curPagePos` field enables efficient sequential access:

```c
readFirstBlock();     // Sets curPagePos = 0
readNextBlock();      // Uses curPagePos++
readNextBlock();      // Uses curPagePos++
```

**Benefit**: Client doesn't need to track position manually

### I/O Buffering
stdio.h provides automatic buffering:
- Reads: Buffer reduces system calls
- Writes: Buffer batches small writes

**Trade-off**: Less predictable I/O timing

### Seek Optimization Opportunity
Current implementation: `O(1)` seek to any page

**Future optimization**: Track last position to avoid redundant seeks

## Safety and Correctness

### Input Validation
Every function validates inputs:
```c
// Check file handle
if (fHandle == NULL || fHandle->fileName == NULL)
    return RC_FILE_HANDLE_NOT_INIT;

// Check page bounds
if (pageNum < 0 || pageNum >= fHandle->totalNumPages)
    return RC_READ_NON_EXISTING_PAGE;
```

### Null Checks
All pointer parameters are checked before use.

### File Operations
- Binary mode (`"rb"`, `"wb"`, `"r+b"`) ensures exact byte handling
- Error checking on all file operations
- Explicit close to release resources

## Testing Strategy

### Unit Test Design
Each test case follows AAA pattern:
```c
// Arrange
SM_FileHandle fh;
createPageFile("test.bin");

// Act
RC result = openPageFile("test.bin", &fh);

// Assert
ASSERT_TRUE(result == RC_OK, "should open successfully");
```

### Test Coverage Matrix

| Function            | Basic | Edge Cases | Error Cases |
|---------------------|-------|------------|-------------|
| createPageFile      | ✓     | ✓          | ✓           |
| openPageFile        | ✓     | ✓          | ✓           |
| readBlock           | ✓     | ✓          | ✓           |
| writeBlock          | ✓     | ✓          | ✓           |
| appendEmptyBlock    | ✓     | ✓          | ✓           |
| ensureCapacity      | ✓     | ✓          | ✓           |

## Future Enhancements

### Phase 1: Performance
- File handle caching
- Bulk operations (readBlocks, writeBlocks)
- Asynchronous I/O

### Phase 2: Features
- Page compression
- Checksums for integrity
- Encryption support

### Phase 3: Scalability
- Large file support (64-bit offsets)
- Concurrent access (locking)
- Distributed storage

## Lessons Learned

### What Worked Well
1. Simple, focused API
2. Clear error handling
3. Extensive validation
4. Good test coverage

### What Could Be Improved
1. File handle caching for performance
2. Bulk operations for efficiency
3. More detailed error messages
4. Performance benchmarking

## References

- POSIX File I/O: IEEE Std 1003.1
- C Standard Library: ISO/IEC 9899
- Database System Concepts (Silberschatz et al.)
- File Organization and Processing (Weiderhold)

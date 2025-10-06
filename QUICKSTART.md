# Quick Start Guide

Get started with the Storage Manager in 5 minutes!

## Prerequisites

- GCC compiler
- Make
- Basic knowledge of C

## Installation

```bash
# Clone or download the project
cd storage-manager

# Build everything
make

# Run tests to verify
make run_test
```

Expected output:
```
test name: test single page content
...
TEST CHECK PASSED
```

## Your First Program

Create a file called `my_first_storage.c`:

```c
#include "storage_mgr.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main() {
    // Step 1: Initialize
    initStorageManager();
    printf("✓ Storage Manager initialized\n");
    
    // Step 2: Create a file
    RC rc = createPageFile("myfile.bin");
    if (rc == RC_OK) {
        printf("✓ File created\n");
    }
    
    // Step 3: Open the file
    SM_FileHandle fh;
    rc = openPageFile("myfile.bin", &fh);
    if (rc == RC_OK) {
        printf("✓ File opened (total pages: %d)\n", fh.totalNumPages);
    }
    
    // Step 4: Allocate a page buffer
    SM_PageHandle page = malloc(PAGE_SIZE);
    strcpy(page, "Hello, Storage Manager!");
    printf("✓ Page buffer created\n");
    
    // Step 5: Write to the first page
    rc = writeBlock(0, &fh, page);
    if (rc == RC_OK) {
        printf("✓ Data written to page 0\n");
    }
    
    // Step 6: Read it back
    memset(page, 0, PAGE_SIZE);  // Clear the buffer
    rc = readBlock(0, &fh, page);
    if (rc == RC_OK) {
        printf("✓ Data read from page 0: '%s'\n", page);
    }
    
    // Step 7: Cleanup
    free(page);
    closePageFile(&fh);
    printf("✓ Cleanup complete\n");
    
    printf("\n🎉 Success! You've used the Storage Manager!\n");
    return 0;
}
```

## Compile and Run

```bash
# Compile with the storage manager
gcc -o my_program my_first_storage.c storage_mgr.c dberror.c

# Run it
./my_program
```

Expected output:
```
✓ Storage Manager initialized
✓ File created
✓ File opened (total pages: 1)
✓ Page buffer created
✓ Data written to page 0
✓ Data read from page 0: 'Hello, Storage Manager!'
✓ Cleanup complete

🎉 Success! You've used the Storage Manager!
```

## Common Workflows

### Workflow 1: Create and Write

```c
initStorageManager();
createPageFile("data.bin");

SM_FileHandle fh;
openPageFile("data.bin", &fh);

SM_PageHandle page = malloc(PAGE_SIZE);
// ... fill page with data ...
writeBlock(0, &fh, page);

free(page);
closePageFile(&fh);
```

### Workflow 2: Read Existing File

```c
initStorageManager();

SM_FileHandle fh;
openPageFile("data.bin", &fh);

SM_PageHandle page = malloc(PAGE_SIZE);
readBlock(0, &fh, page);
// ... process page data ...

free(page);
closePageFile(&fh);
```

### Workflow 3: Add Pages to File

```c
SM_FileHandle fh;
openPageFile("data.bin", &fh);

// Add 10 more pages
ensureCapacity(fh.totalNumPages + 10, &fh);

closePageFile(&fh);
```

## Key Concepts

### 1. Pages
- Fixed size: 4096 bytes (4KB)
- Numbered starting from 0
- Think of them as "blocks" of data

### 2. File Handle
- Keeps track of open files
- Stores metadata (total pages, current position)
- Must be initialized with `openPageFile()`

### 3. Page Handle
- Just a pointer to a buffer
- YOU allocate it (`malloc`)
- YOU free it (`free`)

### 4. Return Codes
- `RC_OK` = Success
- Other codes = Error (check `dberror.h`)

## Debugging Tips

### Problem: File Not Found
```c
RC rc = openPageFile("data.bin", &fh);
if (rc == RC_FILE_NOT_FOUND) {
    // File doesn't exist - create it first!
    createPageFile("data.bin");
    openPageFile("data.bin", &fh);
}
```

### Problem: Segmentation Fault
```c
// Make sure you allocate memory!
SM_PageHandle page = malloc(PAGE_SIZE);  // ← Don't forget this!

// And free it when done
free(page);
```

### Problem: Garbage Data
```c
// Clear your buffer before reading
SM_PageHandle page = malloc(PAGE_SIZE);
memset(page, 0, PAGE_SIZE);  // Zero it out
readBlock(0, &fh, page);
```

## Next Steps

1. **Read the docs**: Check out `README.md` for full API reference
2. **Study examples**: Look at `API_EXAMPLES.md` for more code samples
3. **Understand design**: Read `ARCHITECTURE.md` to see how it works
4. **Run tests**: Study `test_assign_1.c` to see test patterns
5. **Build something**: Try creating a simple database!

## Quick Reference Card

```c
// Setup
initStorageManager();

// File operations
createPageFile(fileName);
openPageFile(fileName, &fh);
closePageFile(&fh);
destroyPageFile(fileName);

// Read operations
readBlock(pageNum, &fh, page);
readFirstBlock(&fh, page);
readLastBlock(&fh, page);
readNextBlock(&fh, page);
readPreviousBlock(&fh, page);
readCurrentBlock(&fh, page);

// Write operations
writeBlock(pageNum, &fh, page);
writeCurrentBlock(&fh, page);
appendEmptyBlock(&fh);
ensureCapacity(numPages, &fh);

// Info
getBlockPos(&fh);              // Get current position
fh.totalNumPages               // Total pages in file
```

## Example Projects

### Project 1: Simple Key-Value Store
Store string keys with string values across multiple pages.

### Project 2: Log File System
Append-only log entries with timestamps.

### Project 3: Mini Database
Store structured records (like a table with rows).

See `API_EXAMPLES.md` for implementation details!

## Getting Help

1. Check `README.md` for API documentation
2. Look at `ARCHITECTURE.md` for system design
3. Browse `API_EXAMPLES.md` for code examples
4. Review `DESIGN.md` for implementation details
5. Open an issue on GitHub

## Common Mistakes to Avoid

❌ **Don't**: Forget to call `initStorageManager()`
✅ **Do**: Call it once at program start

❌ **Don't**: Use uninitialized file handles
✅ **Do**: Call `openPageFile()` first

❌ **Don't**: Forget to free allocated memory
✅ **Do**: `free(page)` when done

❌ **Don't**: Ignore return codes
✅ **Do**: Check `if (rc != RC_OK)` after every operation

❌ **Don't**: Write to pages that don't exist
✅ **Do**: Use `ensureCapacity()` first

## Congratulations! 🎉

You now know the basics of the Storage Manager. Happy coding!

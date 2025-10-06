#include <iostream>
#include <cassert>
#include "StorageManager.h"
#include "Page.h"
#include "BufferPool.h"
#include "Record.h"

using namespace std;

void testPageClass() {
    cout << "\n=== Testing Page Class ===\n";
    
    Page page(0);
    
    // Test write and read
    int value = 12345;
    page.writeAt(value, 0);
    int retrieved = page.readAt<int>(0);
    
    assert(retrieved == value);
    cout << "✓ Page write/read test passed\n";
    
    // Test dirty flag
    assert(page.isDirty());
    page.setDirty(false);
    assert(!page.isDirty());
    cout << "✓ Dirty flag test passed\n";
    
    // Test pin/unpin
    page.pin();
    assert(page.isPinned());
    page.unpin();
    assert(!page.isPinned());
    cout << "✓ Pin/unpin test passed\n";
}

void testStorageManagerClass() {
    cout << "\n=== Testing StorageManager Class ===\n";
    
    const string fileName = "test_cpp.bin";
    
    // Create file
    StorageManager::createFile(fileName);
    cout << "✓ File created\n";
    
    // Open file
    StorageManager sm;
    sm.open(fileName);
    cout << "✓ File opened\n";
    cout << "  Total pages: " << sm.getTotalPages() << "\n";
    
    // Write to page
    Page writePage(0);
    string testData = "Hello from C++!";
    writePage.write(testData.c_str(), 0, testData.length() + 1);
    sm.writePage(0, writePage);
    cout << "✓ Data written to page 0\n";
    
    // Read from page
    Page readPage;
    sm.readPage(0, readPage);
    string retrievedData(readPage.getData());
    assert(retrievedData == testData);
    cout << "✓ Data read from page 0: \"" << retrievedData << "\"\n";
    
    // Test append
    sm.appendEmptyPage();
    cout << "✓ Empty page appended\n";
    cout << "  Total pages now: " << sm.getTotalPages() << "\n";
    
    // Close
    sm.close();
    cout << "✓ File closed\n";
    
    // Clean up
    StorageManager::destroyFile(fileName);
    cout << "✓ File destroyed\n";
}

void testBufferPool() {
    cout << "\n=== Testing BufferPool Class ===\n";
    
    const string fileName = "test_buffer.bin";
    
    // Create and open file
    StorageManager::createFile(fileName);
    StorageManager sm;
    sm.open(fileName);
    
    // Add some pages
    sm.ensureCapacity(5);
    cout << "  Created file with 5 pages\n";
    
    // Create buffer pool with 3 frames
    BufferPool bufferPool(&sm, 3);
    cout << "✓ Buffer pool created with 3 frames\n";
    
    // Fetch pages (should cause misses)
    Page* page0 = bufferPool.fetchPage(0);
    page0->pin();
    page0->writeAt<int>(100, 0);
    cout << "✓ Fetched page 0 (miss)\n";
    
    Page* page1 = bufferPool.fetchPage(1);
    page1->pin();
    page1->writeAt<int>(200, 0);
    cout << "✓ Fetched page 1 (miss)\n";
    
    Page* page2 = bufferPool.fetchPage(2);
    page2->pin();
    page2->writeAt<int>(300, 0);
    cout << "✓ Fetched page 2 (miss)\n";
    
    // Fetch page 0 again (should be hit)
    Page* page0Again = bufferPool.fetchPage(0);
    assert(page0 == page0Again);
    assert(page0Again->readAt<int>(0) == 100);
    cout << "✓ Fetched page 0 again (hit)\n";
    
    // Unpin pages
    bufferPool.unpinPage(0, true);
    bufferPool.unpinPage(1, true);
    bufferPool.unpinPage(2, true);
    cout << "✓ Unpinned pages\n";
    
    // Fetch page 3 (should cause eviction)
    Page* page3 = bufferPool.fetchPage(3);
    page3->pin();
    page3->writeAt<int>(400, 0);
    cout << "✓ Fetched page 3 (miss, caused eviction)\n";
    bufferPool.unpinPage(3, true);
    
    // Print statistics
    bufferPool.printStats();
    
    // Flush all
    bufferPool.flushAll();
    cout << "✓ Flushed all pages\n";
    
    // Clean up
    sm.close();
    StorageManager::destroyFile(fileName);
    cout << "✓ Test completed\n";
}

void testRecordClass() {
    cout << "\n=== Testing Record Class ===\n";
    
    // Create schema
    Schema schema;
    schema.addAttribute("id", Schema::INT);
    schema.addAttribute("name", Schema::STRING, 50);
    schema.addAttribute("age", Schema::INT);
    schema.addAttribute("salary", Schema::FLOAT);
    
    cout << "✓ Schema created with " << schema.getNumAttributes() << " attributes\n";
    cout << "  Record size: " << schema.getRecordSize() << " bytes\n";
    
    // Create record
    Record record(&schema);
    record.setInt(0, 1001);
    record.setString(1, "John Doe");
    record.setInt(2, 30);
    record.setFloat(3, 75000.50f);
    record.setRID(RecordID(0, 0));
    
    cout << "✓ Record created and populated\n";
    record.print();
    
    // Verify data
    assert(record.getInt(0) == 1001);
    assert(record.getString(1) == "John Doe");
    assert(record.getInt(2) == 30);
    assert(record.getFloat(3) == 75000.50f);
    
    cout << "✓ Record data verified\n";
    
    // Test another record
    Record record2(&schema);
    record2.setInt(0, 1002);
    record2.setString(1, "Jane Smith");
    record2.setInt(2, 28);
    record2.setFloat(3, 82000.75f);
    record2.setRID(RecordID(0, 1));
    
    record2.print();
}

void testIntegratedExample() {
    cout << "\n=== Testing Integrated Example ===\n";
    cout << "Storing employee records using buffer pool...\n";
    
    const string fileName = "employees.bin";
    
    // Setup
    StorageManager::createFile(fileName);
    StorageManager sm;
    sm.open(fileName);
    sm.ensureCapacity(10);
    
    BufferPool bufferPool(&sm, 5);
    
    // Define schema
    Schema schema;
    schema.addAttribute("id", Schema::INT);
    schema.addAttribute("name", Schema::STRING, 50);
    schema.addAttribute("salary", Schema::FLOAT);
    
    int recordsPerPage = PAGE_SIZE / schema.getRecordSize();
    cout << "  Records per page: " << recordsPerPage << "\n";
    
    // Create and store 5 employee records
    vector<Record> employees;
    employees.push_back(Record(&schema));
    employees.back().setInt(0, 1001);
    employees.back().setString(1, "Alice Johnson");
    employees.back().setFloat(2, 75000.0f);
    
    employees.push_back(Record(&schema));
    employees.back().setInt(0, 1002);
    employees.back().setString(1, "Bob Smith");
    employees.back().setFloat(2, 82000.0f);
    
    employees.push_back(Record(&schema));
    employees.back().setInt(0, 1003);
    employees.back().setString(1, "Carol Williams");
    employees.back().setFloat(2, 68000.0f);
    
    employees.push_back(Record(&schema));
    employees.back().setInt(0, 1004);
    employees.back().setString(1, "David Brown");
    employees.back().setFloat(2, 91000.0f);
    
    employees.push_back(Record(&schema));
    employees.back().setInt(0, 1005);
    employees.back().setString(1, "Eve Davis");
    employees.back().setFloat(2, 79000.0f);
    
    // Write records to pages
    int currentPage = 0;
    int currentSlot = 0;
    
    for (auto& emp : employees) {
        Page* page = bufferPool.fetchPage(currentPage);
        page->pin();
        
        int offset = currentSlot * schema.getRecordSize();
        page->write(emp.getData(), offset, emp.getSize());
        
        emp.setRID(RecordID(currentPage, currentSlot));
        
        bufferPool.unpinPage(currentPage, true);
        
        currentSlot++;
        if (currentSlot >= recordsPerPage) {
            currentSlot = 0;
            currentPage++;
        }
    }
    
    cout << "✓ Stored " << employees.size() << " employee records\n";
    
    // Read back and verify
    cout << "\nReading back employee records:\n";
    for (const auto& emp : employees) {
        RecordID rid = emp.getRID();
        Page* page = bufferPool.fetchPage(rid.pageNum);
        page->pin();
        
        int offset = rid.slotNum * schema.getRecordSize();
        Record retrieved(&schema, page->getData() + offset, schema.getRecordSize());
        retrieved.setRID(rid);
        
        retrieved.print();
        
        bufferPool.unpinPage(rid.pageNum, false);
    }
    
    // Print buffer stats
    cout << "\n";
    bufferPool.printStats();
    
    // Cleanup
    bufferPool.flushAll();
    sm.close();
    StorageManager::destroyFile(fileName);
    cout << "\n✓ Integrated test completed\n";
}

int main() {
    cout << "======================================\n";
    cout << " C++ Storage Manager Test Suite\n";
    cout << "======================================\n";
    
    try {
        testPageClass();
        testStorageManagerClass();
        testBufferPool();
        testRecordClass();
        testIntegratedExample();
        
        cout << "\n======================================\n";
        cout << " ✓ All tests passed!\n";
        cout << "======================================\n";
        
    } catch (const exception& e) {
        cerr << "\n✗ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
    
    return 0;
}
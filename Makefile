# Compiler settings
CC = gcc
CXX = g++
CFLAGS = -g -Wall -std=c99
CXXFLAGS = -g -Wall -std=c++17
LDFLAGS =

# Source files
C_SOURCES = storage_mgr.c dberror.c
C_HEADERS = storage_mgr.h dberror.h test_helper.h
CPP_HEADERS = Page.h StorageManager.h BufferPool.h Record.h

# Object files
C_OBJECTS = $(C_SOURCES:.c=.o)

# Executables
C_TEST = test_assign_1
CPP_TEST = test_cpp

# Default target
all: $(C_TEST) $(CPP_TEST)

# C test executable
$(C_TEST): $(C_OBJECTS) test_assign_1_1.c
	$(CC) $(CFLAGS) -o $@ test_assign_1_1.c $(C_OBJECTS) $(LDFLAGS)

# C++ test executable
$(CPP_TEST): $(C_OBJECTS) test_cpp.cpp $(CPP_HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ test_cpp.cpp $(C_OBJECTS) $(LDFLAGS)

# C object files
%.o: %.c $(C_HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Run C tests
run_test: $(C_TEST)
	./$(C_TEST)

# Run C++ tests
run_cpp_test: $(CPP_TEST)
	./$(CPP_TEST)

# Run all tests
run_all_tests: run_test run_cpp_test
	@echo "All tests completed!"

# Clean build artifacts
clean:
	rm -f $(C_OBJECTS) $(C_TEST) $(CPP_TEST)
	rm -f *.bin

# Clean everything including test files
distclean: clean
	rm -f *~

# Help target
help:
	@echo "Available targets:"
	@echo "  all             - Build both C and C++ tests (default)"
	@echo "  test_assign_1   - Build C test only"
	@echo "  test_cpp        - Build C++ test only"
	@echo "  run_test        - Build and run C tests"
	@echo "  run_cpp_test    - Build and run C++ tests"
	@echo "  run_all_tests   - Build and run all tests"
	@echo "  clean           - Remove build artifacts and .bin files"
	@echo "  distclean       - Remove all generated files"
	@echo "  help            - Show this help message"

.PHONY: all run_test run_cpp_test run_all_tests clean distclean help
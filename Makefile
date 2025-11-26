# Compiler
CC = clang

# Compilation Flags
CFLAGS_DEBUG = -Wall -Wextra -g     # Debugging mode (includes debug symbols)
CFLAGS_FAST = -O2                   # Fast mode (optimized)

# Libraries (e.g., FFmpeg)
LIBS = $(shell pkg-config --cflags --libs libavformat libavcodec libavutil libswscale)

# Output Binaries
TARGET_DEBUG = out_debug
TARGET_FAST = out_fast

# Source Files
SRC = main.c

# Default build
all: fast debug

# Fast build (optimized, no debug symbols)
fast: $(SRC)
	$(CC) $(CFLAGS_FAST) $(LIBS) -o $(TARGET_FAST) $(SRC)

# Debug build (includes debug symbols)
debug: $(SRC)
	$(CC) $(CFLAGS_DEBUG) $(LIBS) -o $(TARGET_DEBUG) $(SRC)

# Run optimized version
run: fast
	./$(TARGET_FAST) $(VIDEO)

# Run debug version with GDB
debug-run: debug
	gdb --args ./$(TARGET_DEBUG) $(VIDEO)

# Clean rule
clean:
	rm -f $(TARGET_FAST) $(TARGET_DEBUG)

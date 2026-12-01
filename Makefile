# Compiler settings
CC = gcc
CFLAGS = -g -Wall -Wextra #-pthread

# The final executable name
TARGET = server

# The object files required
OBJS = server.o

# Default target
all: $(TARGET)

# Step 2: Link object files into the final executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Step 1: Compile .c source files into .o object files (Pattern Rule)
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Cleanup generated files
clean:
	rm -rf $(TARGET) *.o *.dSYM

# Mark targets that don't represent physical files
.PHONY: all clean
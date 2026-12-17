# Compiler and flags
CC = gcc
CFLAGS = -Wall -g -Iheaders

# Folders
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

# Source and object files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SOURCES))

# Target binary
TARGET = peer

# Default target
all: $(TARGET)

# Link objects into final binary
$(TARGET): $(OBJECTS)
	@mkdir -p $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^ -lpthread
	@echo "[OK] Build complete: $@"

# Compile .c files into .o files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	@echo "[OK] Compiled $< → $@"

# Clean build
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

.PHONY: all clean

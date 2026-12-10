#
# Makefile for the mkromfs host tool.
#
# Builds mkromfs from mkromfs.c together with the ROMFS file system
# implementation (romfs.c/romfs.h) at the top level of the project.
#
# Restored from the Lua RTOS build system (components/mkromfs/src).
#

CFLAGS		?= -std=gnu99 -Os -Wall

ROMFS_SRC ?= ../../romfs

CC=gcc

TARGET := mkromfs

TARGET_CFLAGS = -DMKROMFS -std=gnu99 -Os -Wall -I$(ROMFS_SRC) -I.

OBJ             := mkromfs.o \
                   romfs.o

.PHONY: all clean

all: $(TARGET)

$(TARGET): mkromfs.c $(ROMFS_SRC)/romfs.c $(ROMFS_SRC)/romfs.h
	@echo "Building mkromfs ..."
	$(CC) $(TARGET_CFLAGS) -c $(ROMFS_SRC)/romfs.c -o romfs.o
	$(CC) $(TARGET_CFLAGS) -c mkromfs.c -o mkromfs.o
	$(CC) $(TARGET_CFLAGS) -o $(TARGET) $(OBJ)

clean:
	@rm -f *.o
	@rm -f $(TARGET)

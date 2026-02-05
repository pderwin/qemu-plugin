# Define the plugin name and source files
PLUGIN_NAME := qemu_plugin
SRCS        := plugin.c mem.c check_subroutines.c line_number.c register_parse.c sim.c tpu.c util.c vector_table.c
OBJS        := $(SRCS:.c=.o)

# QEMU header paths (adjust if QEMU is installed elsewhere)
QEMU := $(HOME)/tools/qemu-10.2.0

# Compiler and Flags
CC      := gcc
CFLAGS  := -fPIC -shared -O3 -Wall -Werror $(shell pkg-config --cflags glib-2.0) -I$(QEMU)/include -I$(QEMU)/include/qemu -I$(QEMU)/build
LDFLAGS := -shared $(shell pkg-config --libs glib-2.0)

# Build the shared library (.so)
$(PLUGIN_NAME).so: $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

# Compile source files into object files
%.o: ../%.c ../plugin.h
	@echo [GCC] $< ; \
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(PLUGIN_NAME).so

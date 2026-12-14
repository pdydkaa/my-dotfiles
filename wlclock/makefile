CC = gcc
CFLAGS = -Wall -Wextra -O3 $(shell pkg-config --cflags wayland-client wayland-protocols)
LIBS = $(shell pkg-config --libs wayland-client wayland-protocols) -lm
TARGET = wlclock

WAYLAND_SCANNER = $(shell pkg-config --variable=wayland_scanner wayland-scanner)
XDG_SHELL_XML = $(shell pkg-config --variable=pkgdatadir wayland-protocols)/stable/xdg-shell/xdg-shell.xml

GEN_SRC = xdg-shell-protocol.c
GEN_HDR = xdg-shell-client-protocol.h
SRC = main.c $(GEN_SRC)
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(GEN_HDR) $(OBJ)
	@$(CC) $(OBJ) -o $(TARGET) $(LIBS)
	@echo "Build complete: ./$(TARGET)"

$(GEN_HDR):
	@$(WAYLAND_SCANNER) client-header $(XDG_SHELL_XML) $(GEN_HDR)
	@echo "Generated $@"

$(GEN_SRC):
	@$(WAYLAND_SCANNER) private-code $(XDG_SHELL_XML) $(GEN_SRC)
	@echo "Generated $@"

%.o: %.c config.h $(GEN_HDR)
	@$(CC) $(CFLAGS) -c $< -o $@

clean:
	@rm -f $(OBJ) $(TARGET) $(GEN_SRC) $(GEN_HDR)
	@echo "Wiped binary and generated protocol files."

install: all
	@mkdir -p $(DESTDIR)/usr/local/bin
	@cp -f $(TARGET) $(DESTDIR)/usr/local/bin
	@chmod 755 $(DESTDIR)/usr/local/bin/$(TARGET)

help:
	@echo "Usage:"
	@echo " make         - Build the clock"
	@echo " make run     - Build and launch"
	@echo " make install - Install to /usr/local/bin"
	@echo " make clean   - Remove all generated files"

.PHONY: all clean install

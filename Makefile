CC = gcc
CFLAGS = `pkg-config --cflags gtk+-3.0 libevdev` -Wall
LDFLAGS = `pkg-config --libs gtk+-3.0 libevdev` -lpthread -ludev

TARGET = kbd_manager
SRCS = main.c keymap_manager.c usb_manager.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) -c $< -o $@ $(CFLAGS)

clean:
	rm -f $(OBJS) $(TARGET)
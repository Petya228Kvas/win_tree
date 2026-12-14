CC ?= gcc
METERLIB ?= $(if $(wildcard /home/mylib/meterlib.h),/home/mylib,$(HOME)/mylib)
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -I$(METERLIB)
LDFLAGS ?= -L$(METERLIB) -lmeterlib -Wl,-rpath,$(METERLIB)

OBJS = main.o binheap.o wintree.o
TARGET = app

.PHONY: all clean run plot

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

main.o: main.c binheap.h wintree.h stats.h
	$(CC) $(CFLAGS) -c main.c -o $@

binheap.o: binheap.c binheap.h stats.h
	$(CC) $(CFLAGS) -c binheap.c -o $@

wintree.o: wintree.c wintree.h stats.h
	$(CC) $(CFLAGS) -c wintree.c -o $@

run: $(TARGET)
	./$(TARGET)

plot: run
	gnuplot plot.gp

clean:
	rm -f $(OBJS) $(TARGET) *.dat *.png

CC := gcc
CFLAGS := -g -O0

sender: sender.c
	$(CC) $(CFLAGS) -o $@ $<

receiver: receiver.c
	$(CC) $(CFLAGS) -o $@ $<

all: sender receiver

clean:
	@rm -rf \
	sender \
	receiver

.PHONY: clean all
.DEFAULT_GOAL := all
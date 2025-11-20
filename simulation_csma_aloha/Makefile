CC = gcc
CFLAGS := -g -O0

purealoha: purealoha.c
	$(CC) $(CFLAGS) -o $@ $< -lm

slottedaloha: slottedaloha.c
	$(CC) $(CFLAGS) -o $@ $< -lm

csma_cd: csma_cd.c
	$(CC) $(CFLAGS) -o $@ $< -lm


.PHONY: all clean

all: purealoha slottedaloha csma_cd
clean:
	@rm -rf purealoha slottedaloha csma_cd

.DEFAULT_GOAL := all

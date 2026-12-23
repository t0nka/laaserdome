CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
laserdome: laserdome.c scores.h
	$(CC) $(CFLAGS) $< -o $@ -lncurses

.PHONY: run test clean
run: laserdome
	./laserdome
test: laserdome
	./laserdome --test
clean:
	rm -f laserdome

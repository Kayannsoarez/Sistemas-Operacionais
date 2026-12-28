CFLAGS = -Wall -Wextra -pthread

malloc: main.c allocator.c allocator.h
	gcc $(CFLAGS) main.c allocator.c -o malloc

clean:
	rm -f malloc

.PHONY: clean

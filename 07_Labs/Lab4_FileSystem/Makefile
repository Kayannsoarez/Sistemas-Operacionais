CFLAGS = -Wall -Wextra -pthread

filesystem: main.c fs.c disk.c fs.h disk.h
	gcc $(CFLAGS) main.c fs.c disk.c -o filesystem

clean:
	rm -f filesystem

.PHONY: clean

CFLAGS = -Wall -Wextra -pthread

shell: main.c parser.c executor.c parser.h executor.h
	gcc $(CFLAGS) main.c parser.c executor.c -o shell

clean:
	rm -f shell

.PHONY: clean

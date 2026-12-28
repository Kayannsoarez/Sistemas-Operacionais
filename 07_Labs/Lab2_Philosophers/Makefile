CFLAGS = -Wall -Wextra -pthread

philosophers: main.c dinner.c dinner.h
	gcc $(CFLAGS) main.c dinner.c -o philosophers

clean:
	rm -f philosophers

.PHONY: clean

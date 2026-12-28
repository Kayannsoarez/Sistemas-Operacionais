CFLAGS = -Wall -Wextra -pthread

robot: main.c scheduler.c scheduler.h
	gcc $(CFLAGS) main.c scheduler.c -o robot

clean:
	rm -f robot

.PHONY: clean

CC = gcc
CFLAGS = -Wall -Wextra -pthread

server: main.c
	$(CC) $(CFLAGS) main.c -o server

clean:
	rm -f server
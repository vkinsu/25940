
CC = gcc
CFLAGS = -Wall -Wextra
LIBS = -lsocket -lnsl

all: server client

server: server30.c
	$(CC) $(CFLAGS) server30.c -o server $(LIBS)

client: client30.c
	$(CC) $(CFLAGS) client30.c -o client $(LIBS)

clean:
	rm -f server client

.PHONY: all clean
CC = gcc
CFLAGS = -std=gnu99 -Wall -Wextra -D__EXTENSIONS__
LIBS = -lsocket -lnsl

all: server client

server: server.c
	$(CC) $(CFLAGS) -o server server.c $(LIBS)

client: client.c
	$(CC) $(CFLAGS) -o client client.c $(LIBS)

clean:
	rm -f server client task32.sock

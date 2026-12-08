CFLAGS=-c -g -Wall
CC=gcc

all: dealer player

dealer: dealer.o
	$(CC) -o dealer dealer.o

player: player.o
	$(CC) -o player player.o

clean:
	rm -f *.o dealer player

%.o: %.c
	$(CC) $(CFLAGS) -o $@ $<
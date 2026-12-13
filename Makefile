CC ?= gcc
CFLAGS = -Wall -Wextra -pedantic -std=c99

wallet: src/main.c src/wallet.c src/wallet.h
	$(CC) $(CFLAGS) src/main.c src/wallet.c -o wallet

clean:
	rm -f wallet wallet.exe *.o

.PHONY: clean

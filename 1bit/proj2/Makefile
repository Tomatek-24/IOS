CC = gcc
CFLAGS = -std=gnu99 -Wall -Wextra -Werror -pedantic
LDFLAGS = -pthread

proj2: proj2.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

proj2.o: proj2.c
	$(CC) $(CFLAGS) -c $<

.PHONY: clean

clean:
	rm -f proj2 *.o

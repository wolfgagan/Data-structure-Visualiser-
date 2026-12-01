CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Werror -O2

CORE_SRCS := common.c queue.c circular_queue.c priority_queue.c stack.c linked_list.c doubly_linked_list.c array.c graph.c bst.c infix_postfix.c session.c
CORE_OBJS := $(CORE_SRCS:.c=.o)

all: dsa_server

dsa_server: $(CORE_OBJS) server.o
	$(CC) $(CFLAGS) -o $@ $^

dsa_tests: $(CORE_OBJS) tests.o
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c dsa.h common.h
	$(CC) $(CFLAGS) -c $< -o $@

test: dsa_tests
	./dsa_tests

clean:
	rm -f *.o dsa_server dsa_tests

.PHONY: all test clean

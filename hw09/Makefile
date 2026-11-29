CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
TEST = tests/test_ht

.PHONY: all test memcheck clean

all: $(TEST)

$(TEST): ht.c ht.h tests/test_ht.c
	$(CC) $(CPPFLAGS) $(CFLAGS) ht.c tests/test_ht.c $(LDFLAGS) -o $(TEST)

test: $(TEST)
	./$(TEST)

memcheck: $(TEST)
	valgrind --leak-check=full --show-leak-kinds=all --errors-for-leak-kinds=all --error-exitcode=1 ./$(TEST)

clean:
	$(RM) $(TEST)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic
SOURCES = main.c files.c create.c display.c search.c save.c load.c

inverted: $(SOURCES) inverted.h
	$(CC) $(CFLAGS) $(SOURCES) -o inverted

.PHONY: clean test
clean:
	rm -f inverted

test:
	python3 tests/test_project.py

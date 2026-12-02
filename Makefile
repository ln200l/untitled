CFLAGS  = -g -Wall -Wextra -Werror -std=c99 $(shell pkg-config --cflags ncursesw menuw)
LDLIBS  = $(shell pkg-config --libs ncursesw menuw)

all: main

main: _.c
	gcc _.c $(CFLAGS) -o _ $(LDLIBS)

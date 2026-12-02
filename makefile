all: main

main: _.c
	gcc _.c -o _ -lncursesw	-Wall -std=c99

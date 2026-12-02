all: main

main: _.c
	gcc _.c -g -o _ -lncursesw -lmenu -Wall -Wextra -Werror -std=c99

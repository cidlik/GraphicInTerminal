all: main

main:
	gcc -o app -lm $@.c

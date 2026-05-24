CC = clang -g
FLAGS = -I ./include -llib/SDL3 -llib/SDL3_ttf -llib/SDL3_mixer
BINARY = visualiser

all:
	$(CC) src/main.c src/button.c src/pocketfft.c $(FLAGS) -o bin/$(BINARY).exe
run:
	bin/$(BINARY)
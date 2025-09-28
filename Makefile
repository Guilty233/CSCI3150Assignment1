CC=gcc
execute=simple-execute
SimpleShell: simple-shell.o $(execute).o
		$(CC) -o SimpleShell simple-shell.o $(execute).o

simple-shell.o: simple-shell.c
		$(CC) -c -o simple-shell.o simple-shell.c

simple-execute.o: $(execute).c
		$(CC) -c -o $(execute).o $(execute).c

clean:
	rm *.o
	rm SimpleShell
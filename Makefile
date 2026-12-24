compile:
	gcc -Wall *.c *.o -O2 -o main
compile-assembly:
	as memcpy.s -o memcpy.o

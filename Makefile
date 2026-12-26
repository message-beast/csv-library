compile:
	gcc -Wall *.c *.o -O2 -o main
compile-assembly-mem:
	as memcpy.s -o memcpy.o
compile-assembly-atof:
	as atof.s -o atof.o

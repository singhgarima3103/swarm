There are two versions of programs:
(please copy all the submitted files onto a machine in the CISE graphics lab and make that directory as the current working directory)

1. To compile and run the program without cuda optimization, with texture mapping:
Type in the following:
	make
	./a.out

2. To compile and run the program with cuda optimization, please enter the following command:
	nvcc swarm.cu -L/usr/lib -lglut -lGL -lGLU -o a.out

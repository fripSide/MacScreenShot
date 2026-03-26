#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>


void screenshot() {
	system("screencapture -x -T 0 -t jpg -o libsc.jpg");
	printf("screenshot\n");
}


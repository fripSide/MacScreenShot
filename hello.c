#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

void
f (int n)
{
  printf ("Number: %d\n", n);
}

int
main (int argc,
      char * argv[])
{
  int i = 0;

  printf ("f() is at %p\n", f);

  while (1)
  {
    f (i++);
	if (i % 10 == 0) {
		system("screencapture -x -T 0 -t jpg -o hello.jpg");
		printf("screenshot\n");
	}
    sleep (1);
  }
}
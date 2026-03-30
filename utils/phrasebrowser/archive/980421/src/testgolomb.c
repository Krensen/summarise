/* Code to test Golomb coding */

#include "def.h"

void 
main(int argc, char *argv[])
{
    BITVEC	vp2;
	int b;
	int x;
	
	initvec(&vp2, BIGVECLEN );
		
	for (b=1000, x=0;x<999;x++, b--)
	{
		printf("putting: %d\n", x);
		fflush(NULL);
		putgolomb(&vp2, x, b);
	}		
	
	/* Pad out the vector prior to writing */
	padvec(&vp2);		 

	/* reset the vector and read */	
	resetvec(&vp2);

	printf("-------------\n");

	for (b=1000, x=0;x<999;x++, b--)
	{
		printf("getting: %d\n", getgolomb(&vp2, b));
		fflush(NULL);
	}	

	freevec(&vp2);
}

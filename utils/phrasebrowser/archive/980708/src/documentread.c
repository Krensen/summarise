#include "def.h"
#include "framehash.h"
#include "globals.h"
/* #define CAFEZIP   */

int documentread(char buf2[], FILE *compfp, int length)
{
	int		len, i, j, y, x, k, wildcards, last, tmp;
	
	BITVEC	*vp2;
	
	
	/* Load the sequence */
	fread(buf2, sizeof(char), length, compfp);

	buf2[length] = '\0';

	return(length-1);
}

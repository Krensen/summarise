/* HEW 960122 --- Routine to write the query into four zipped strings, to */
/* allow bytewise alignment regardless of the offset */

#include "def.h"
#define CAFEZIP  

static char nuclasbin(char, int);

int cafezipwrite(char query[], int querylen, char *queryzip[4])
{
	int j,x,y[4],z;
	int wildseed[] = {0, 0, 0, 0};	

	for(x=0;x<4;x++)
	{
		queryzip[x] = (char *) malloc(sizeof(char) * (int) ceil(querylen/4));
		queryzip[x][0] = 0;
		y[x] = 0;
	}

	for( x=0, j=0 ; j<querylen ; j++)
	{
		if (query[j] == 'U') query[j] = 'T';
		if (!isnucl(query[j]))
			query[j] = random_wild(query[j], wildseed);

		for(z=0;z<4;z++)
		{
			queryzip[z][y[z]] = queryzip[z][y[z]] | nuclasbin(query[j], (x+z)%4);
			if ((x+z)%4 == 0)
			{
				y[z]++;
				queryzip[z][y[z]] = 0;			
			}
		}
		x++;			
	}
}

char nuclasbin(char nucl, int baseno)
{
	char bits;
	
	switch(nucl)
	{
		case 'A': bits = 0x00; break;
		case 'C': bits = 0x01; break;
		case 'G': bits = 0x02; break;
		case 'T': bits = 0x03; break;
		default: exit(1);
	}		

	return((bits<<baseno*2));
}

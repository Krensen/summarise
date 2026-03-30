#include "wild.h"
#include "def.h"

char wildzip(int *, char *, int);

char **getgrams(char *gram, int wild_at, int *howwild)
{
	char **wildarray;
	*howwild = 2;
	
	if (wild_at == -1)
	{
		*howwild = 1;
		wildarray = (char **) malloc(sizeof(char *));
		wildarray[0] = (char *) malloc(sizeof(char) * GRAMLEN);
		strncpy(wildarray[0], gram, GRAMLEN);

		return(wildarray);
	}	
	
	switch (gram[wild_at])
	{
		case 'N': 
					*howwild = 4;
					wildarray = wild( gram, 4, wild_at,  "ACGT");
					break;
		case 'R':			
					wildarray = wild( gram, 2, wild_at,  "AG");
					break;
		case 'Y':
					wildarray = wild( gram, 2, wild_at,  "CT");
					break;
		case 'M':
					wildarray = wild( gram, 2, wild_at,  "AC");
					break;			
		case 'K':
					wildarray = wild( gram, 2, wild_at,  "GT");
					break;
		case 'S':
					wildarray = wild( gram, 2, wild_at,  "CG");
					break;			
		case 'W':
					wildarray = wild( gram, 2, wild_at,  "AT");
					break;
		case 'H':
					*howwild = 3;
					wildarray = wild( gram, 3, wild_at,  "ACT");
					break;
		case 'B':
					*howwild = 3;
					wildarray = wild( gram, 3, wild_at,  "CGT");
					break;
		case 'V':
					*howwild = 3;
					wildarray = wild( gram, 3, wild_at,  "ACG");
					break;			
		case 'D':
					*howwild = 3;
					wildarray = wild( gram, 3, wild_at,  "AGT");
					break;
		default:
					printf("Gram contains error: %s (%c)\n", gram, gram[wild_at]);
					exit(1);
	}
	return(wildarray);				
}

char **wild(char *gram, int wildcount, int wild_at, char *wildchars)
{
	char **wildarray;
	int x;

	wildarray = (char **) malloc(sizeof(char *) * wildcount);

#ifdef DEBUG
	printf("\nChanging: %s\n", gram);
#endif	
	for(x=0;x<wildcount;x++)
	{
		wildarray[x] = (char *) malloc(sizeof(char) * (GRAMLEN + 1));
		strncpy(wildarray[x], gram, GRAMLEN);
		wildarray[x][GRAMLEN] = '\0';
		wildarray[x][wild_at] = wildchars[x];
#ifdef DEBUG
		printf("wildgram: %s\n", wildarray[x]);
#endif		
	}
	return (wildarray);
}


/* This is used by the cafezip program */

char random_wild(char wildinput, int *wildseed)
{
	char wildchar;

	/* This switch is ordered by freq. of occurence */
	switch (wildinput)
	{
		case 'N': 
					wildchar = wildzip(wildseed, "ACGT", 4);
					break;
		case 'R':			
					wildchar = wildzip(wildseed, "AG", 2);
					break;
		case 'Y':
					wildchar = wildzip(wildseed, "CT", 2);
					break;
		case 'S':
					wildchar = wildzip(wildseed, "CG", 2);
					break;			
		case 'K':
					wildchar = wildzip(wildseed, "GT", 2);
					break;
		case 'M':
					wildchar = wildzip(wildseed, "AC", 2);
					break;			
		case 'W':
					wildchar = wildzip(wildseed, "AT", 2);
					break;
		case 'H':
					wildchar = wildzip(wildseed, "ACT", 3);
					break;
		case 'V':
					wildchar = wildzip(wildseed, "ACG", 3);
					break;			
		case 'D':
					wildchar = wildzip(wildseed, "AGT", 3);
					break;
		case 'B':
					wildchar = wildzip(wildseed, "CGT", 3);
					break;
		case 'U':
					wildchar = 'T';
					break;
		default:
					printf("String contains: %c, which isn't valid\n", wildinput);
					exit(1);
	}
	return(wildchar);				
}

/* This is used by the cafezip program */

char wildzip(int *wildseed, char *wildarray, int len)
{
	char wildchar;
	
	wildchar = wildarray[wildseed[len - 1]++];
	if (wildseed[len - 1] == len) wildseed[len - 1] = 0;
	return (wildchar);
}

int isnucl(char nucl)
{
	if(nucl == 'A' | nucl == 'C' | nucl == 'G' | nucl == 'T' | nucl == 'a' | nucl == 'c' | nucl == 'g' | nucl == 't')
		return TRUE;
	else 
		return FALSE;	
}

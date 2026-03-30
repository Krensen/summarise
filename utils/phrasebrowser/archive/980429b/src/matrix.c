#include "def.h"
#include "matrix.h"

/* #define DEBUGMATRIX */

void 
loadmatrix(char *matrixfile, int matrix[AMINOCOUNT][AMINOCOUNT], char matchmatrix[AMINOCOUNT][AMINOCOUNT])
{
	FILE 	*fp, *fopen();
	int		i, j, x, y, neg;
	char	buf[BUFLEN];
	char	readarray[AMINOCOUNT];
	char 	c;
		
    /* Reset all the matrix spots */
	/* HEW says: maybe these should be an error value */
    for(x=0;x<AMINOCOUNT;x++)
    	for(y=0;y<AMINOCOUNT;y++)
    		matrix[x][y] = 0;
		    
    if( ( fp = fopen(matrixfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open matrix %s for reading.\n", matrixfile);
		exit(1);
    }	
	
	/* load the matrixfile into the matrix array */

	/* First, get rid of any comment lines */
	while((c = fgetc(fp)) == '#')
		while((c = fgetc(fp)) != '\n');

	/* Now, read in the list of amino acids */
	/* HEW says: this ignores '*' for now */
	for(x=0;x<AMINOCOUNT;x++)
	{
		c = fgetc(fp);
		while(c == ' ')
			c = fgetc(fp);

		if (c == '\n' || c == '*')
			break;
			
		readarray[x] = c;
	}

	while(c != '\n')
		c = fgetc(fp);

	/* Ok, so the matrix is x across, it must be x down as well */
	for(i=0;i<x;i++)
	{
		c = fgetc(fp);
		if (c != readarray[i])
		{
			fprintf(stderr, "Matrix file error.\nExpected to find %c and found %c\n", readarray[i], c);
			exit(1);
		}	
		c = fgetc(fp);

		/* There should be x elements per line */
		for(y=0;y<x;y++)
		{
			neg = false;

			while(c == ' ' && c != '\n')
				c = fgetc(fp);

			if (c == '\n')
				break;
				
			j = 0;
			while(c != ' ' && c != '\n')
			{
				buf[j++] = c;
				c = fgetc(fp);
			}	

			buf[j] = '\0';

			/* Convert the character to an integer */
#ifdef DEBUGMATRIX
			printf("*%c* *%c* *%c* %i %i %i\n", readarray[i], readarray[y], c, readarray[i] - 'A', readarray[y] - 'A', atoi(buf));
			fflush(NULL);
#endif			
			matrix[readarray[i] - 'A'][readarray[y] - 'A'] = atoi(buf); /*c - '0';	 */
		}
		/* HEW: amend this later when '*' is included */
		while(c != '\n')
			c = fgetc(fp);

		if (c != '\n')
		{
			fprintf(stderr, "Matrix file error.\nExtra item %c on line %d\n", c, i);
			exit(1);
		}	
	}	

    for(x=0;x<AMINOCOUNT;x++)
    	for(y=0;y<AMINOCOUNT;y++)
    	{
			if (matrix[x][y] < 0)
	    	{
	    		matchmatrix[x][y] = '-';
	    		continue;
	    	}	
			if (matrix[x][y] > 0)
	    	{
	    		matchmatrix[x][y] = '|';
	    		continue;
	    	}	
			matchmatrix[x][y] = '.';
		}
	
    fclose(fp);
}

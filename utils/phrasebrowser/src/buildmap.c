#include "def.h"

main(int argc, char *argv[])
{
    int		ftime(), atoi(), getrusage();
    double	ceil(), log10();

    char	vocab[FILEBUF];
	char	mapfile[FILEBUF];
	char	buf[BUFLEN];
	
	int		len, i, j, y, x, k, words;
	
	double offset, lastoffset;

	FILE	*fp, *fopen(), *mapfp;

    double	seconds;

	int		endoffile;
	

restart:
	    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
	    {
			strcpy(vocab, argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }
	    
	    if( argc > 1 )
	    {
			fprintf(stderr, "Usage: buildmap -v vocab\n");
			exit(1);
	    }

	/* Start timing */

    if( (fp = fopen(vocab, "r"))  == NULL)
    {
		fprintf(stderr, "Can't open vocab file: %s.\n", vocab);
		exit(1);
    }

	sprintf(mapfile, "%s.index.m", vocab);
	if ((mapfp = fopen(mapfile, "w")) == NULL)		
	{
		fprintf(stderr, "Can't open mapfile: %s.\n", mapfile);
		exit(1);
    } 
	
	lastoffset = offset = 0;
	
	if (fgets(buf, BUFLEN, fp) == NULL)
	{	
		printf("Error reading data file\n");
		exit(1);
	}	
	
	/* Main processing loop that scans through all grams in the vocab */
	for(k=0;;k++)
    {
		len = strlen(buf);

		offset = ftell(fp);

		/* Write the offset into the mapfile */
		vbytewrite((int) offset - lastoffset, mapfp);
		lastoffset = offset;

		/* Write the length into the mapfile */
		vbytewrite(len, mapfp);

		/* Pretty brutal, but a WORD can only contain characters */
		for(j=words=0; j < len ; j++)
			if ((buf[j] < 48 || buf[j] > 57) && (buf[j] < 65 || buf[j] > 90) &&
			    (buf[j] < 97 || buf[j]  > 122))
			words++;

		vbytewrite(words, mapfp);

		if(k%1000 == 0)
			fprintf(stderr, "%d\n",k);

		if (fgets(buf, BUFLEN, fp) == NULL)
			break;
	} /* for k=0 */

	vbytewrite((int)offset - lastoffset, mapfp);
	vbytewrite(len, mapfp);
	vbytewrite(words, mapfp);

    fclose(fp);
	fclose(mapfp);

    exit(0);
}

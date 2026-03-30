/* Setup rig for PIR based relevance test */
/* (1) Removes any seq not in prindx.lis (see /mnt/kroid/pir)
   (2) Writes out any sequence that is first listed in a family containing
       multiple members in a sequentially #ed file (eg 1.query.f)
   (3) Writes out a member list for any family containing multiple members
       (eg 1.members)
*/           

/* Note: Use cafezip on the resultant db file (<vocab>.clean.f) */

#include "def.h"

/* In order of frequency of occurence to speed up loops*/

main(int argc, char *argv[])
{
    int		ftime(), atoi(), getrusage();
    double	ceil(), log10();

    char	vocab[FILEBUF];
	char	outfile[FILEBUF];
	char	indxfile[FILEBUF];
	char 	filename[FILEBUF];
	char	id[10];
	char	buf[BUFLEN];
	char	ch;
	
	int		len, i, j, y, x, k, wildcards, last, tmp;
	int		filecounter;

	FILE	*fp, *outfp, *indxfp, *tmpfp, *tmpfp2, *fopen(), *descfp, *mapfp;

    double	seconds;

	int		nucllen = 0;
	int		endoffile;
	int		idcount = 0;

	char	idarray[100000][10];
	int		famarray[100000];
	int		found;
	
#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else /* SOLARIS */
    struct rusage ru_was, ru_now;
#endif /* SOLARIS */

restart:
	    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
	    {
			strcpy(vocab, argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }

	    if( argc >= 3 && strcmp(argv[1], "-i") == 0 )
	    {
			strcpy(indxfile, argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }
	    
	    if( argc > 1 )
	    {
			fprintf(stderr, "Usage: relevance.setup -v vocab -i indx\n");
			exit(1);
	    }

	/* Start timing */
#ifdef SOLARIS
    (void) times(&tms_was);
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_was);
#endif /* SOLARIS */

    if( (fp = fopen(vocab, "r"))  == NULL)
    {
		fprintf(stderr, "Can't open vocab file: %s.\n", vocab);
		exit(1);
    }

    if( (indxfp = fopen(indxfile, "r"))  == NULL)
    {
		fprintf(stderr, "Can't open indxfile file: %s.\n", indxfile);
		exit(1);
    }

	for(k=0;;k++)
	{
		if (fgets(buf, BUFLEN, indxfp) == NULL)
			break;
		strcpy(idarray[k], buf);
		for(i=0;i<strlen(idarray[k]);i++)
			if(idarray[k][i]==' '||idarray[k][i]=='\n')
			{
				idarray[k][i]='\0';
				break;
			}	
		fgets(buf, BUFLEN, indxfp);
		famarray[k] = (int) atof(buf);
	}	

	idcount = k-1;

	fprintf(stderr,"Read %d ids from %s\n", idcount, indxfile);
	fflush(stderr);

	sprintf(outfile, "%s.clean.f", vocab);

	if( (outfp = fopen(outfile, "w")) == NULL)
	{
		fprintf(stderr, "Can't open outputfile: %s.\n", outfile);
		exit(1);
    } 
    
	
	if (fgets(buf, BUFLEN, fp) == NULL)
	{	
		printf("Error reading data file\n");
		exit(1);
	}	

	filecounter = 0;
	
	for(k=0;;k++)
    {
		len = strlen(buf);

		if (strncmp(buf, ">", 1) != 0)
		{
		   printf("Missing description for: %i\n", i);
		   exit(1);
		}

		/* Now, extract the id and check if it exists */
		strcpy(id, &buf[1]);
		id[strlen(id)-1] = '\0';

		/*yucko*/
		found = false;
		for(i=0;i<idcount;i++)
		{
/*			fprintf(stderr, "*%s**%s*\n", idarray[i], id); */
			if (strcmp(idarray[i], id) == 0)
			{
				found = true;
				break;
			}				
		}

		if (found == true)
			fputs(buf, outfp);
			
		if (found == true && famarray[i] != 0 && famarray[i+1] == 0)
		{
			
			sprintf(filename, "%d.query.f", famarray[i]);
		    if( (tmpfp = fopen(filename, "w"))  == NULL)
		    {
				fprintf(stderr, "Can't open qry file file: %s.\n", filename);
				exit(1);
		    }
			fputs(buf, tmpfp);

			sprintf(filename, "%d.members", famarray[i]);			
		    if( (tmpfp2 = fopen(filename, "w"))  == NULL)
		    {
				fprintf(stderr, "Can't open members file file: %s.\n", filename);
				exit(1);
		    }

			for(j=i;famarray[j]==0||famarray[j]==famarray[i];j++)
			{
				fputs(idarray[j], tmpfp2);
				fputs("\n", tmpfp2);
			}	

			fclose(tmpfp2);
			filecounter++;
		}

		endoffile = TRUE;

		while(fgets(buf, BUFLEN, fp) != NULL)
		{
			if (strncmp(buf, ">", 1) == 0)
			{
				endoffile = FALSE;
				break;
			}

			if (found == true)
				fputs(buf, outfp);

			if (found == true && famarray[i] != 0 && famarray[i+1] == 0)
				fputs(buf, tmpfp);
		}    

		fclose(tmpfp);

		if(k%1000 == 0)
			fprintf(stderr, "%d\n",k);

		if (endoffile == TRUE) 
			break;
	} /* for k=0 */

    fclose(fp);
	fclose(outfp);

#ifdef SOLARIS
    (void) times(&tms_now);
    seconds = ( ( tms_now.tms_utime + tms_now.tms_stime )
	    - ( tms_was.tms_utime + tms_was.tms_stime ) ) / (double) CLK_TCK;
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_now);
    seconds = ( ru_now.ru_utime.tv_sec - ru_was.ru_utime.tv_sec )
	    + 0.000001*( ru_now.ru_utime.tv_usec - ru_was.ru_utime.tv_usec );
#endif /* SOLARIS */

    exit(0);
}


#include "def.h"
#include "globals.h"

#define MERGE

static int readparams(char *, SIZER *, int *, int);
static void dumpparams(char *, SIZER *, int, int, int, int, int *);

main(int argc, char *argv[])
{
    int		ftime(), atoi(), getrusage();
    double	ceil(), log10();

	int		partial = false;
    int		stopsize = false;							/* size of stoplist */
	int		forcebuild = false;

    char	*vocab = VOCAB,
     		*indsuf = INDSUF,
    		*paramsuf = PARAMSUF,
    		*stopsuf = STOPSUF;
    char	vocparam[FILEBUF],
    		finalindex[FILEBUF],
    		stoplist[FILEBUF],
    		structindex[FILEBUF],
    		vectorindex[FILEBUF];

    double	seconds;
	SIZER	*stats;

	int		high[PYRAMID_SIZE];
	int		gramlen = GRAMLEN;

#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else /* SOLARIS */
    struct rusage ru_was, ru_now;
#endif /* SOLARIS */

restart:
	    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
	    {
			vocab = argv[2];
			argc -= 2, argv += 2;
			goto restart;
	    }

	    if( argc >= 2 && strcmp(argv[1], "-f") == 0 )
	    {
			forcebuild = true;
			argc--, argv++;
			goto restart;
	    }
    
	    if( argc > 1 )
	    {
			fprintf(stderr, "Phrase Database Tools --- Index Builder\n");
			fprintf(stderr, "Usage: phrasebuild -v vocab [-f]\n");
			fprintf(stderr, "f = Force rebuild\n");
			exit(1);
	    }

	sprintf(vocparam, "%s.%s.%s", vocab, indsuf, paramsuf);
	sprintf(finalindex, "%s.%s", vocab, indsuf);
	sprintf(structindex, "%s.%s.%s", vocab, indsuf, "s");
	sprintf(vectorindex, "%s.%s.%s", vocab, indsuf, "v");

    initcmp();

	stats = (SIZER *) malloc(sizeof(SIZER));
	
	/* Start timing */
#ifdef SOLARIS
    (void) times(&tms_was);
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_was);
#endif /* SOLARIS */

	if (forcebuild == true)
	   	unlink(vocparam); 

	/* Have we finished all the work we need to do? */
	if (readparams(vocparam, stats, high, forcebuild) == false)
	{
		free(stats);
		exit(1);
	}

	unlink(structindex);
	unlink(vectorindex);
	unlink(finalindex);

	stats = makeindex(vocab, stoplist, stopsize, indsuf, finalindex, stats, high, partial, gramlen);

	dumpparams(vocparam, stats, gramlen, stopsize, VERSION, partial, high);

#ifdef SOLARIS
    (void) times(&tms_now);
    seconds = ( ( tms_now.tms_utime + tms_now.tms_stime )
	    - ( tms_was.tms_utime + tms_was.tms_stime ) ) / (double) CLK_TCK;
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_now);
    seconds = ( ru_now.ru_utime.tv_sec - ru_was.ru_utime.tv_sec )
	    + 0.000001*( ru_now.ru_utime.tv_usec - ru_was.ru_utime.tv_usec );
#endif /* SOLARIS */

    printf("#N\tvoclen\tvocsize\tvecs\tcpu  #cafebuild\n");
    printf("%d\t%d\t%d\t%d\t%d\t%1.3f  #cafebuild\n",
	GRAMLEN, stats->vocsize, stats->base, stats->ng,
	( 1 + GRAMLEN*8*stats->ng /* grams */
	    + stats->ng*32	   /* ptrs to index entries */
	    + ( 1+stats->vocsize) * (int)(ceil(L2((double)stats->base)) + 0.01)
	) / 8,
	seconds);
	
	free(stats);
    exit(0);
}


/* Dump all the index and vocabulary parameters */
void
dumpparams(char *fname, SIZER *stats, int gramlen, int stopsize, int version, int partial, int high[PYRAMID_SIZE])
{
    FILE 	*fp, *fopen();
	int k;

    if( ( fp = fopen(fname, "w") ) == NULL )
    {
	    fprintf(stderr, "Can't open %s for writing.\n", fname);
	    exit(1);
    }
	

	if (partial == true && stats->finished == false)
	{
		fwrite(&partial, sizeof(int), 1, fp);
		fwrite(&stats->upto, sizeof(int), 1, fp);
		fwrite(&stats->offset, sizeof(int), 1, fp);
		for(k=0;k<PYRAMID_SIZE;k++)
		{
			fwrite(&high[k], sizeof(int), 1, fp);
			printf("level %d, upto %d\n", k, high[k]);
		}	
	} else
	{
		partial = false;
		fwrite(&partial, sizeof(int), 1, fp);	
	    fwrite(&stats->vocsize, sizeof(int), 1, fp);
    	fwrite(&stats->ng, sizeof(int), 1, fp);
	    fwrite(&version, sizeof(int), 1, fp);
    }
    fclose(fp);
}

int readparams(char *paramindex, SIZER *stats, int high[PYRAMID_SIZE], int forcebuild)
{
    FILE    *fp, *fopen();
    int		tmp;
    char	fname[FILEBUF];
    int 	k;
 
    if( ( fp = fopen(paramindex, "r") ) == NULL )
    {
		if (forcebuild == false) 
			printf("No parameter file, beginning build.\n");
		else
			printf("Parameter file removed, beginning build.\n");
				 
		stats->upto = stats->offset = 0;
		for(k=0;k<PYRAMID_SIZE;k++)
			high[k] = 0;
		return(true); 
    }
	
	/* Read in the partial value, is it false? */
	fread(&tmp, sizeof(int), 1, fp);
	if (tmp != true)
	{
		printf("Partial build complete\n");
		fclose(fp);
		strcpy(fname, "finished");
		if( ( fp = fopen(fname, "w") ) == NULL )
	    {
		    fprintf(stderr, "Can't open %s for writing.\n", fname);
	    	exit(1);
	    }
	    fclose(fp);
	    return(false);
	}    

	fread(&stats->upto, sizeof(int), 1, fp);
	fread(&stats->offset, sizeof(int), 1, fp);
	for(k=0;k<PYRAMID_SIZE;k++)
		fread(&high[k], sizeof(int), 1, fp);
    fclose(fp);
	return(true);
}

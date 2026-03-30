/* Hugh Williams, Mar 1995 */

/* Query front end for CAFE nucleotide search utility */

#ifndef HASHED
#define HASHED false
#endif /* HASHED */
/* #define DEBUG */
/* #define DEBUGHEAP        */
/* #define PERIODIC_HEAP_DUMP  */
/* #define DYNAMIC_STOPPING  */
/* #define FRAME_REDUCTION_EXPERIMENT      */
/* #define PRUNE_FRAMES    */
#define NEIGHBOURHOOD

#include "def.h"
#include "seqtree.h"
#include "wild.h"
#include "timeaway.h"
#include "framehash.h"
#include "matrix.h"
#include "globals.h"

#define HEAPFAC 10				/* multiplier on numans */

MATCHWORD *wds;					/* matching words */
int *seqlist;					/* The list of sequences */
int *seqlen;					/* The list of sequence lengths */
int	*heap;						/* of best matches */
int	heapsize;

char byte_array[256][4];
char	**stoplist;
BITVEC **vecs;
int	vocsize;
int maxstop = 200000;
int	numans = NUMANS;			/* number of answers */
int	noofgrams;
int	glen;
int	voccount = 0;
int	silent = false;			/* final status only */
int totalalign = false;		/* Whether to present the total alignment, or the maximum alignment */
int matrix[AMINOCOUNT][AMINOCOUNT];
int framecount = 0;			/* Total count of frame nodes [not frameoffsetnodes] */
char matchmatrix[AMINOCOUNT][AMINOCOUNT];
int	maxframes = MAXFRAMES;
int heapfac = HEAPFAC;
int unique = false;
int dumpseqs = false;

FILE *voc;					/* the vocabulary */
FILE *vectors;
FILE *descfp;				/* the descriptions */
FILE *matrixfp;				/* The PAM matrix file */

DYNSTOPNODE	*grams;

char *zipquery[4];			/* The four compressions of the query sequence */

#if HASHED
int	numaccum = NUMACCUM;			/* number of accumulators */

static void createhtable();
static void inithtable();
static int addaccum(int);
static int cmpnum(MATCHWORD *,MATCHWORD *);	/* for sort */
static int cmpgrams(char *, char *); /* for sort */
#endif /* HASHED */

static void readparams(char *);
static void loadvoc(char *, char *);
static void loadstop(char *, char **);
static void loadmap(char *, int *, int *, int *);
static char *loadquery(char *);

static int findgrams(char *,int, int); /* MAX */
static int loadindex(char *);
static int cmpmatch(int *,int *);	/* for sort */
static int cmpfilepos(int *,int *);	/* for sort */
static int cmpframescore(int *,int *);	/* for sort */

static int cmpdoccount(DYNSTOPNODE *, DYNSTOPNODE *); /* for sort */
static int cmpintscores(DYNSTOPNODE *, DYNSTOPNODE *); /* for sort */
static int stopped(char *, int);
static void findranks(int,char *, int *, int *, int *);

void main(int argc, char *argv[])
{
    int		off, ng, qlen, qcnt;
    int		j, k;
    int		getrusage(), ftime();

    int		eval = false;			/* output for ranking */
    int		manytimes = false;		/* execute each q rpt times */
    int		numgrams;			/* numbers of things */
    int		tmatch, match;			/* numbers of matches */
    int		rpt = 1;			/* tot num of iterations */
    int		repeat;				/* number of iterations left */
	int		stopsize = 0;
	int		usematrix = false;
    char	buf[BUFLEN], *rindex(); /* MAX */

    char    *paramsuf = PARAMSUF, paramindex[FILEBUF];
	char	stopfile[FILEBUF];
	char	mapfile[FILEBUF];
	char    descfile[FILEBUF];
    char	*ptr;
    char	origq[BUFLEN], query[BUFLEN];	/* query string, in alnum */
    char	*vocab = VOCAB, *indsuf = INDSUF, vocindex[FILEBUF];
    char	*matrixfile;
	char	*stopsuf = STOPSUF;
    double	milli;
	int		*maplist;
	char	tempstr[BUFLEN];
	char 	resulttext[BUFLEN];
	int		*uniquearray;
	
#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else
	    struct rusage ru_was, ru_now;
#endif	    

	/* Default processing is nucleotide */
	aminoacid = false;
	nucleotide = true;

restart:
    if( argc >= 3 && strcmp(argv[1], "-n") == 0 )
    {
		numans = atoi(argv[2]);
		argc -= 2, argv += 2;
		goto restart;
    }
    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
    {
		vocab = argv[2];
		argc -= 2, argv += 2;
		goto restart;
    }

    if( argc >= 3 && strcmp(argv[1], "-rpt") == 0 )
    {
		rpt = atoi(argv[2]);
		manytimes = true;
		argc -= 2, argv += 2;
		goto restart;
    }
    if( argc >= 2 && strcmp(argv[1], "-s") == 0 )
    {
		silent = true;
		argc--, argv++;
		goto restart;
    }
    if( argc >= 2 && strcmp(argv[1], "-t") == 0 )
    {
		totalalign = true;
		argc--, argv++;
		goto restart;
    }    
    if( argc >= 3 && strcmp(argv[1], "-x") == 0 )
	    {
			stopsize = atoi(argv[2]);
			if(stopsize <= 0 || stopsize > 100)
			{
			    fprintf(stderr, "Silly stopsize: %d.\n", stopsize);
		    	exit(1);
			}
			argc -= 2, argv += 2;
			goto restart;
	    }
    if( argc >= 3 && strcmp(argv[1], "-m") == 0 )
	{
			usematrix = true;
			matrixfile = argv[2];
			argc -= 2, argv += 2;
			goto restart;
	}

    if( argc >= 2 && strcmp(argv[1], "-a") == 0 )
    {
		aminoacid = true;
		nucleotide = false;
		argc--, argv++;
		goto restart;
    }

    if( argc >= 3 && strcmp(argv[1], "-f") == 0 )
	{
			maxframes = atoi(argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	}

    if( argc >= 3 && strcmp(argv[1], "-h") == 0 )
	{
			heapfac = atoi(argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	}

    if( argc >= 2 && strcmp(argv[1], "-o") == 0 )
    {
		unique = true;
		argc--, argv++;
		goto restart;
    }

    if( argc >= 2 && strcmp(argv[1], "-d") == 0 )
    {
		dumpseqs = true;
		argc--, argv++;
		goto restart;
    }

    
    if( argc > 1 )
    {
		fprintf(stderr, "CAFE Genomic Database Tools --- Search Engine\n");
		fprintf(stderr, "Usage: cafesrch [-a] [-s] [-rpt num]\n");
		fprintf(stderr, "                [-n num] [-v voc] [-x stopsize]\n");
		fprintf(stderr, "                [-t] -m matrixfile [-f maxframes]\n");
		fprintf(stderr, "                [-h heapfac] [-o] [-d]\n");
		fprintf(stderr, "\n");
		fprintf(stderr, "a = amino-acid query\n");
		fprintf(stderr, "s = silent (except errors)\n");
		fprintf(stderr, "rpt = repeat for timing\n");
		fprintf(stderr, "n = number of answers\n");
		fprintf(stderr, "v = sequence-file\n");
		fprintf(stderr, "x = stop-file size\n");
		fprintf(stderr, "t = total-alignments (no abandonment)\n");
		fprintf(stderr, "m = matrix file\n");
		fprintf(stderr, "f = maximum frames allowed\n");
		fprintf(stderr, "h = heap-to-answer ratio\n");
		fprintf(stderr, "o = only one answer per db sequence\n");
		fprintf(stderr, "d = coarse-search only and dump y\n");
		exit(1);
    }

	if (silent == false)
	{
		printf("CAFE Genomic Database Search Tool\n\n");
		printf("Interval length     : %d\n", GRAMLEN);
		printf("Database            : %s\n", vocab);
		printf("Data type           : %s\n", (nucleotide == true) ? "Nucleotide" : "Amino Acid");		
		printf("Matrix              : %s\n", matrixfile);	
		printf("Stopsize            : %d\n", stopsize);
		printf("Silent mode         : %s\n", (silent == true) ? "Yes" : "No");
		printf("Totalalign mode     : %s\n", (totalalign == true) ? "Yes" : "No");	
		printf("Sequences examined  : %d\n", heapfac*numans);
		printf("Maximum answers     : %d\n", numans);
		printf("Score cutoff        : %d\n", MINWEIGHT);
		printf("Max frames			: %d\n", maxframes);
		printf("One answer per seq? : %s\n", (unique == true)?"Yes\0":"No\0");
	}	

	if (usematrix == false)
	{
		fprintf(stderr, "CAFE Genomic Database Tools --- Search Engine\n");	
		fprintf(stderr, "Error: A matrix must be specified\n");
		exit(1);
	}

    sprintf(vocindex, "%s.%s", vocab, indsuf);
    sprintf(paramindex, "%s.%s.%s", vocab, indsuf, paramsuf);
	sprintf(stopfile, "%s.%s.%d", vocab, stopsuf, stopsize);
	sprintf(mapfile, "%s.%s.m", vocab, indsuf);
	sprintf(descfile, "%s.d", vocab);
	/* Initialises, amongst others, vocsize */
    readparams(paramindex);

	if (unique == true)
	{
		uniquearray = (int *) (malloc(sizeof(int)*vocsize));
		for(j=0;j<vocsize;j++)
			uniquearray[j] = FALSE;
	}
	
    heapsize = ( heapfac * numans<vocsize ) ? heapfac * numans : vocsize;
    heap = (int *) malloc(heapsize * sizeof(int));
    wds = (MATCHWORD *) malloc(vocsize * sizeof(MATCHWORD));

	stoplist = (char **) malloc(maxstop*sizeof(char*));
	maplist = (int *) malloc(vocsize * sizeof(int));
	seqlist = (int *) malloc(vocsize * sizeof(int));
	seqlen  = (int *) malloc(vocsize * sizeof(int));
	
    minithash(noofgrams);

	/* Initialise the golomb decoding hash table */
	initgolhash();
    
    /* Load all the files required --- and open others */
    loadvoc(vocab, descfile);
    loadmap(mapfile, maplist, seqlist, seqlen); 
    ng = loadindex(vocindex);
	if (stopsize != 0)
		loadstop(stopfile, stoplist);
	if (usematrix == true)
		loadmatrix(matrixfile, matrix, matchmatrix);	

	initframehash(FRAMETABLESIZE);

#ifdef SOLARIS
	TIME(tms_was);
#else
	NON_SOL_TIME(ru_now);
#endif	

    for( tmatch=qcnt=0 ; ( ptr = loadquery(buf) ) != NULL ; qcnt++ )
    {
		match = 0;

		for( k=0 ; buf[k]!='\0' ; k++ )
			origq[k] = query[k] = buf[k];
		origq[k] = query[k] = '\0';
		qlen = k;

		if( qlen == 0 )
		    goto skiplook;

		repeat = rpt - 1;	/* re-execute `rpt' many times */

doitagain:
		numgrams = findgrams(ptr, GRAMLEN, stopsize);

		if( numgrams == 0 )
		{
	    	if( !eval )
				fprintf(stderr, "Can't proceed -- no grams given\n");
		}
		else
		{
			findranks(numgrams, origq, maplist, seqlist, seqlen);

			resulttext[0] = '\0';
			for( j=0 ; j<numans && wds[heap[j]].frames != NULL ; j++ )
		    {
				off = wds[heap[j]].frames->seqno;
			    if( repeat == 0 )
			    {
					if ((unique==false || (unique == true && uniquearray[off]==false)) &&
						wds[heap[j]].frames->result != NULL &&
					    wds[heap[j]].frames->result->score > MINWEIGHT)
					{
						/* Only one answer per sequence? */
						if (unique == true)
							uniquearray[off] = true;							
						match++;
						if (silent != true)
						{
							fseek(descfp, maplist[off], 0);
							fread(tempstr, sizeof(char), maplist[off + 1] - maplist[off], descfp);
							tempstr[maplist[off + 1] - maplist[off]] = '\0';
							sprintf(&resulttext[strlen(resulttext)], "\n%d : %.55s...", wds[heap[j]].frames->result->score, tempstr);
/*					    	printf("%d [%d] %.55s ... \n", off, wds[heap[j]].frames->result->score, tempstr); */

/*							printf("\n\n%s", tempstr); */
						    printextension(wds[heap[j]].frames->result, off, silent); 
						}	
					}    
			    }
	    	}
			if (silent == false)
			{
				printf("Sorted Description Results\n");
		    	printf("%s", resulttext); 
			    if( repeat == 0 && eval )
					printf("\n");
			}		
		}

		/* Reinit the unique array if need to redo this query or another qry */
		if (unique == true)
		{
			for(j=0;j<vocsize;j++)
				uniquearray[j] = FALSE;
		}



		if( repeat > 0 )
		{
		    repeat--;
		    goto doitagain;
		}
	}
skiplook:
	tmatch += match;

#ifdef SOLARIS
	TIME(tms_now);
	milli = STOP(tms_now, tms_was);
#else
	NON_SOL_TIME(ru_now);
	milli = NON_SOL_STOP(ru_now, ru_was);
#endif	
	milli = milli / (qcnt * rpt);

	printf("\n\n\n#N\tng\tnumq\tcpu\tmatch\taccum  #vrank\n");
	printf("%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n",
	GRAMLEN, ng, qcnt, 
	milli/1000,
	tmatch, vocsize);

/* 	freeframehash(); */
    exit(0);
}

void readparams(char *paramindex)
{
    FILE        *fp, *fopen();
    int		tmp;
 
    if( ( fp = fopen(paramindex, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for reading.\n", paramindex);
		exit(1);
    }
	
	/* Partial value */
	fread(&tmp, sizeof(int), 1, fp);
	if (tmp == true)
	{
		fprintf(stderr, "Cannot search a partially built file... reindex data.\n");
		exit(1);
	}	
	
	fread(&vocsize, sizeof(int), 1, fp);
	fread(&noofgrams, sizeof(int), 1, fp);
    fread(&glen, sizeof(int), 1, fp);
    if( glen != GRAMLEN )
    {
		fprintf(stderr, "Need grams of length %d, %s is grams of length %d.\n",
			GRAMLEN, paramindex, glen);
		exit(1);
    }
    fread(&tmp, sizeof(int), 1, fp);
    fread(&tmp, sizeof(int), 1, fp);
	if (silent == false)
	    printf("Cafe version        : %d\n\n\n", tmp);
    fclose(fp);
}

int
cmpgrams(char *gram1, char *gram2)
{
	return(strcmp(gram1, gram2));
}

void
loadstop(char *stopfile, char **stoplist)
{
	FILE 	*fp, *fopen();
	int		i;
	char	buf[GRAMLEN+1];
	
    if( ( fp = fopen(stopfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for reading.\n", stopfile);
		exit(1);
    }	
	
	/* load the stoplist into the stoplist array */
    for( i=0 ; i<=maxstop && fgets(buf, GRAMLEN+1, fp) != NULL ; i++ )
    {
		buf[GRAMLEN+1] = '\0';
		stoplist[i] = malloc((GRAMLEN+1) * sizeof(char));
		strncpy(stoplist[i], buf, GRAMLEN);
    }

	if (silent == false)
		printf("Stoplist size is: %d grams\n", i);

    fclose(fp);

    if( i > maxstop )
    {
		fprintf(stderr, "Stoplist too big.\n");
		exit(1);
    }
    
	maxstop = i;
}

/* Load vocabulary */
void
loadvoc(char *vocab, char *descfile)
{
	char tempbuf[FILEBUF];
	
	sprintf(tempbuf, "%s.hz", vocab);
	
    if( ( voc = fopen(tempbuf, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for reading.\n", vocab);
		exit(1);
    }

    if( ( descfp = fopen(descfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for reading.\n", vocab);
		exit(1);
    }    

	if (nucleotide == true)
		loadbytearray(byte_array);
}

/* Load the query in */
char *
loadquery(char *buf)
{
	char tempbuf[BUFLEN];
	int len = 0;
	int i;
	
	if (gets(tempbuf) != NULL && silent == false)
	{
		if (strncmp(tempbuf, ">", 1) != 0)
			   printf("\n(Assuming query NOT in FastA format)\n");
		else
			if (silent == false)
				printf("Qry: %s (length:", tempbuf);
	}		
		
	buf[0] = '\0';

	while(gets(tempbuf) != NULL && strncmp(tempbuf, ">", 1) != 0)
	{
		len = strlen(tempbuf);
		if( tempbuf[len-1] == '\n' )
		{
			tempbuf[len-1] = '\0';
			len--;
		}			                                        
		strcpy(buf+strlen(buf), tempbuf);
	}    

	len = strlen(buf);

	if (len <= 1) 
	{
			if (silent == false)
				printf("No query supplied... shutting down\n");
			return(NULL);
	}	

	if (silent == false)
		printf(" %d)\n", len);

	for(i=0;i<len;i++)
		buf[i] = toupper(buf[i]);

	return(buf);
}


void
loadmap(char *mapfile, int *desclist, int *seqlist, int *seqlen)
{
	FILE	*fp, *fopen();
	int		temp, i, seqfileoffset = 0, descfileoffset = 0;
	
	char tempbuf[BUFLEN];
	
	if ((fp = fopen(mapfile, "r")) == NULL)
	{
		fprintf(stderr, "Can't open %s for reading.\n", mapfile);
		exit(1);
	}
	
    for( i=0 ; i<vocsize; i++)
	{
		 /* Set the description offset */
		 descfileoffset += vbyteread(fp);
		 desclist[i]= descfileoffset;  

		 /* Set the sequence offset */
		 seqfileoffset += vbyteread(fp);
		 seqlist[i]= seqfileoffset;	

		/* Get the sequence length */
		seqlen[i] = vbyteread(fp);

	}
    fclose(fp);
}

/* Load vocabulary index; sets bfac */
int
loadindex(char *vocindex)
{
    char	gram[GRAMLEN];
    int		i, j;
    MNODE	*thenode;
    FILE	*fp, *fopen();
	char 	indfile[FILEBUF];
	int		vecoffset = 0, lastvecoffset = 0;

	sprintf(indfile, "%s.s", vocindex);
    if( ( fp = fopen(indfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for reading.\n", indfile);
		exit(1);
    }

	sprintf(indfile, "%s.v", vocindex);
    if( ( vectors = fopen(indfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for reading.\n", indfile);
		exit(1);
    }

    
    for( i=0 ;; i++ )
    {
		if (fread(&j, sizeof(int), 1, fp) < 1)
		{
			/* Assume that the read has completed */
			break;
		}	

		if (j < 0 || j >=GRAMLEN)
		{
			fprintf(stderr, "\nGram is: %s Length: %d Lastvecoffset: %d\n", gram, j, lastvecoffset);
			break;
		}	

		if (fread(&gram[j], sizeof(char), GRAMLEN-j, fp) < 1)
		{
			fprintf(stderr, "Read error on gram itself --- structure\n");
			exit(1);
		}		

		gram[GRAMLEN+1] = '\0';
		
		thenode = hminsert(gram);
		thenode->score = 0; 
		
		if (fread(&vecoffset, sizeof(int), 1, fp) < 1)
		{
			fprintf(stderr, "Read error on vector offset --- structure\n");
			exit(1);		
		}

		thenode->vecoffset = vecoffset + lastvecoffset;		
		lastvecoffset = thenode->vecoffset; 

		if (fread(&(thenode->docs), sizeof(int), 1, fp) < 1)
		{
			fprintf(stderr, "Read error on number of docs --- structure\n");
			exit(1);		
		}

    }
    fclose(fp);
    return(i);
}

/* Binary search for the gram in the stoplist */
int
stopped(char *gram, int len)
{
	int l = 0; 
	int r = maxstop;
	int x;
	
	while (r > l)
	{
		x = (l+r)/2;
		if (strncmp(gram, stoplist[x], len) < 0) r = x-1; else l = x+1;
		if (strncmp(gram, stoplist[x], len) == 0) return TRUE;		
	}
	return FALSE;
}



/* Search buf for all potential grams, and returns the number found */
/* Compress the query sequence into four sequences, for later alignment */
int
findgrams(char *buf, int gramlen, int stopsize) /* MAX */
{
    int		i, j, k, len;
    int		ok;				/* have a valid gram */
    int		top;				/* last possible alpha char */
	char	gram[GRAMLEN];
	char    **wildarray;
	int		wildcards, wild_at, howwild;
	OFFSETREC	*tmpoff1;
	MNODE	*structure_node;
	int		qcount = 0;
	int		howmany;

    len = strlen(buf);
    top = len - 1;


	if (nucleotide == true)
	{
		/* THIS IS FOR NUCLEOTIDE COMPARISON */
		/* compress the query into it's four zipped representations for bytewise alignment */
		/* HEW: cafezipwrite(buf, len, zipquery); */
		/* an array for the query grams, by 2 if each gram contains a wildcard */
		grams = (DYNSTOPNODE *) malloc(sizeof(DYNSTOPNODE) * len * 2);		
		
		for(i=0 ; i<top+2-gramlen ; i++ )
		{
			wildcards = 0;
			wild_at = -1;

			for( ok=true, j=0 ; ok && j<gramlen ; j++ )
			{    
				gram[j] = buf[i+j];
				/* Check how many wildcards are in it */
				if (!isnucl(gram[j]))
				{
					wildcards++;
					wild_at = j;
				}	
			}
	
			/* Loop if there is more than one wildcard */
			if (wildcards > 1)
			{
				if (silent == false)
					printf("Too wild: %s\n", gram);
				continue;
			}	

		    /* A check to see if original gram is in the stoplist */
			if (stopsize != 0 && stopped(buf+i, gramlen) == TRUE)
			{
				if (silent == false)
					printf("Stopped: %s\n", gram);
				continue;
			}
		    
		    /* See if we've found this gram before - If there's a wildcard, do */
	    	/* right number of inserts appropriate to the wildcard */
			wildarray = getgrams(gram, wild_at, &howwild);

			for(k=0; k<howwild; k++)
			{
			    /* A check to see if permuted gram is in the stoplist */
			    /* The howwild test ensures that a double check doesn't occur */
				if (howwild > 1 && stopsize != 0 && stopped(wildarray[k], gramlen) == TRUE)
					continue;

				structure_node = hmfetch(wildarray[k]); 

				/* No point in keeping a gram if we can't search on it */
				if (structure_node == NULL)
				{
					if (silent == false)
						printf("Not indexed: %s\n", gram);
					continue; 
				}	
			
				strncpy(grams[qcount].gram, wildarray[k], GRAMLEN);
				grams[qcount].gram[GRAMLEN] = '\0'; 

			    /* Record the offset of the gram in the next available posn */
				tmpoff1 = (OFFSETREC *) malloc(sizeof(OFFSETREC));
			    tmpoff1->next = NULL;
				tmpoff1->offset = i;		
			
				grams[qcount].offset = tmpoff1;
				grams[qcount].mnode  = structure_node; 

				/* Record the identity score of the interval */ 
				if (grams[qcount].mnode->score == 0)
					for(j=0;j<GRAMLEN;j++)
						grams[qcount].mnode->score+=matrix[gram[j] - 'A'][gram[j] - 'A'];

				/* clean up */
				free(wildarray[k]);
				qcount++;
			} /* for (k=0... */
			free(wildarray);
		} /* for (i=0... */
	} else /* if nucleotide */
	{
		/* THIS IS FOR AMINO ACID COMPARISON */
		grams = (DYNSTOPNODE *) malloc(sizeof(DYNSTOPNODE) * len);
		for(i=0 ; i<top+2-gramlen ; i++ )
		{
			for( j=0 ; j<gramlen ; j++ )
			{
				gram[j] = buf[i+j];
				if (gram[j] == 'x' || gram[j] =='X')
					break;
			}
			
			if (j<gramlen) /* Did we abort? */		
			{
				if (silent == false)
					printf("Contains 'x', stopping\n");
				continue;
			}		
						
		    /* A check to see if original gram is in the stoplist */
			if (stopsize != 0 && stopped(gram, gramlen) == TRUE)
			{
				if (silent == false)
					printf("Stopped: %s\n", gram);
				continue;
			}
		
			structure_node = hmfetch(gram); 

			/* No point in keeping a gram if we can't search on it */
			if (structure_node == NULL)
			{
				if (silent == false)
					printf("Not indexed: %s\n", gram);
				continue;
			}
			
			strncpy(grams[qcount].gram, gram, GRAMLEN);
			grams[qcount].gram[GRAMLEN] = '\0';
			


			/* Record the offset of the gram in the next available posn */
			tmpoff1 = (OFFSETREC *) malloc(sizeof(OFFSETREC));
			tmpoff1->next = NULL;
			tmpoff1->offset = i;		
			
			grams[qcount].offset = tmpoff1;
			grams[qcount].mnode  = structure_node; 

			/* Record the identity score of the interval */ 
			if (grams[qcount].mnode->score == 0)
				for(j=0;j<GRAMLEN;j++)
					grams[qcount].mnode->score+=matrix[gram[j] - 'A'][gram[j] - 'A'];

			qcount++;
		} /* for i=0 */
	}	/* if nucleotide */

#ifdef DYNAMIC_STOPPING
	/* Now sort the grams into order based on number of docs containing the grams */
	sort(grams, qcount, sizeof(DYNSTOPNODE), cmpdoccount);	 

	/* Work out how many vectors we'll need */
	/* Use L4 for 10 intervals */
	howmany = ceil(len / (L4(len)));     
#else
/* Sort Option #1 - Sort by frequency of occurence */
	sort(grams, qcount, sizeof(DYNSTOPNODE), cmpdoccount);	  
	howmany = qcount;     
/* Sort Option #2 - Sort by identity-scores of intervals (a-a only, else default to doccounts) */
/*	if (nucleotide != true)
		sort(grams, qcount, sizeof(DYNSTOPNODE), cmpintscores);	 
	else
		sort(grams, qcount, sizeof(DYNSTOPNODE), cmpdoccount);		
*/
#endif

	/* howmany can't be more than the number of valid intervals */
	howmany = (howmany > qcount ? qcount : howmany);
	
	if (silent == false)
		printf("There were %d intervals, of which %d were ok.\nWe decided to use %d\n", top+2-gramlen, qcount, howmany);

    return(howmany);
}

/* Get the vectors for all the grams in the query string */
int getvectors(int count)
{
	ONODE	*thenode; 
	int veccount = 0, x;

	sinittree();
	
	for(x=0;x<count;x++)
	{

		thenode = stinsert(grams[x].gram); 
		
		if (thenode->count == 0)
		{
			/* Get the offset, then load the vector in */
		    vecs[veccount] = getmhvec(grams[x].mnode, vectors);  
			vecs[veccount]->gram = grams[x].mnode;
	    	veccount++;	
	    	thenode->count = 1;
			grams[x].offset->next = NULL;
	    	thenode->endoff = thenode->headoff = grams[x].offset;
		} else
		{
			grams[x].offset->next = NULL;
			thenode->endoff->next = grams[x].offset;
			thenode->endoff = grams[x].offset;

			/* Record the number of grams like this */
			thenode->count++;
		}		
	}
	if (silent == false)
		printf("Got %d vectors.\n", veccount);

    return(veccount);		/* forget about unused grams */
}


/* Find all words matching grams; returns the number of matches */
void
findranks(int numgrams, char *query, int *maplist, int *seqlist, int *seqlen) /* MAX */
{
    BITVEC	*vp;					/* bitvectors */
    int		i, j, k, l, ret;
    char	*ptr;
    int		lim;					/* of words */
    int		curr = 0;				/* ptr to wds */
    int		tmp, count, offset;
    char	tempbuf[BUFLEN];
    double	milli;
	int		querylen, subjlen;
	float	idf;
	int		*qry_offsets, qry_offset_count, qry_offset;
	OFFSETREC *gram_node;
	ONODE *qrynode;
	FRAMENODE *head;
	int		low, high;
	int		b_seqno, b_offset;
	char	tempstr[BUFLEN];
	int		actualsubjlen;

	int		period;
    
#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else /* SOLARIS */
    struct rusage ru_was, ru_now;
#endif /* SOLARIS */

	int		*uniquearray;
	if (dumpseqs == true)
	{
		uniquearray = (int *) (malloc(sizeof(int)*vocsize));
		for(j=0;j<vocsize;j++)
			uniquearray[j] = FALSE;
	}		

	querylen = strlen(query);
/*	maxframes = 150000+pow(querylen, 1.79)+5*querylen; /* Approx curve fit for 5/9ths of predicted frames --- see ~s/cafe/aa/bin/framestats */
	qry_offsets = (int *) malloc(sizeof(int) * querylen);

    lim = vocsize;

#ifdef SOLARIS
	TIME(tms_was);
#else
	NON_SOL_TIME(ru_was);
#endif	
	vecs = (BITVEC **) malloc(sizeof(BITVEC *) * numgrams);
	numgrams = getvectors(numgrams);
#ifdef SOLARIS
	TIME(tms_now);
	milli = STOP(tms_now, tms_was);
#else
	NON_SOL_TIME(ru_now);
	milli = NON_SOL_STOP(ru_now, ru_was);
#endif	


	if (silent == false)
	{
		printf("Maxframes calculated/set as %d.\n", maxframes);
		printf("Vector read took %1.3f cpu sec.\n", milli/1000.0);
	}	

#ifdef SOLARIS
	TIME(tms_was);
#else
	NON_SOL_TIME(ru_was);
#endif	

    for( i=0 ; i<lim ; i++ )
    {
		wds[i].num = i;
		wds[i].frames = NULL;
    }


	
    for( i=0 ; i<numgrams && framecount < maxframes * 5; i++ ) 
/*	for( i=0 ; i<numgrams ; i++ ) */
    {
		resetvec(vp=vecs[i]);

		/* Getting the count and offsets here is probably pretty fucking stupid */
/*		idf = log10((float) vocsize/vp->gram->docs); */
		
		/* Load all the offsets of this gram into the qry_offsets array */
		/* HEW: No need to fetch gram, since vp->gram is a ptr to the query gram??? */

		qrynode = stfetch(vp->gram->gram);
		gram_node = qrynode->headoff;
		qry_offset = qrynode->headoff->offset;

		/* HEW says maybe there's no need to copy this --- use the linked list */
		/* for the frameinsert() call??? */
		for (j=0;j<querylen;j++)
		{
			qry_offsets[j] = qry_offset;
			if ((*gram_node).next != NULL)
			{
				gram_node = gram_node->next;
				qry_offset = (*gram_node).offset;
			} else break;
		} 

		qry_offset_count = j;

#ifdef DEBUG
		printf("Got %d query offsets for the gram %s\n", j+1, vp->gram->gram); 
#endif		
				
		/* Calculate b_seqno for the Golomb decompression */
		b_seqno = (int) (0.69 * ((double) vocsize / (double) vp->gram->docs)); 

		/* HEW bugfix */
		if (b_seqno < 1) b_seqno = 1;
		
		/* for each document in the vector (ret == seqno) */
		for(ret=0, l=0; l<vp->gram->docs;  l++)
		{
			ret+=getgolomb(vp, b_seqno);
#ifdef DEBUG
			printf("ret: %d using b_seqno: %d (voc: %d docs: %d)\n", ret, b_seqno, vocsize, vp->gram->docs);
			fflush(NULL);
#endif			
			/* count == number of offsets */
		    count = getgamma(vp);

#ifdef DEBUG
			printf("count: %d\n", count);
			fflush(NULL);
#endif			
	
			offset = -1;

			/* Calculate b_offset for Golomb decompression */
			b_offset = (int) (0.69 * ((double)seqlen[ret] / (double) count));
			
			/* Get all the offsets for this gram in this sequence */
		    for(j=0; j<count; j++)
		    {
				/* Get the offset */
 	    	 	tmp = getgolomb(vp, b_offset);

				offset += tmp;
#ifdef DEBUG
				printf("offset: %d diff: %d using b_offset: %d (seqlen: %d, count: %d)\n", offset, tmp, b_offset, seqlen[ret], count);
				if (offset > seqlen[ret])
				{
					printf("seqlen less than offset!!!\n");
					exit(1);
				}	
				fflush(NULL);
#endif			
				for(k=0;k<=qry_offset_count;k++)
					frameinsert(qry_offsets[k], offset, ret, vp->gram->gram, querylen, seqlen[ret], maxframes, vp->gram->score);
		    }		
		}
    }	/* for(i); */

#ifdef SOLARIS
	TIME(tms_now);
	milli = STOP(tms_now, tms_was);
#else
	NON_SOL_TIME(ru_now);
	milli = NON_SOL_STOP(ru_now, ru_was);
#endif	

	if (silent == false)
		printf("Frame setup took %1.3f cpu sec.\n", milli/1000.0);

#ifdef SOLARIS
	TIME(tms_was);
#else
	NON_SOL_TIME(ru_was);
#endif	
		
#ifdef NEIGHBOURHOOD
	frameneighbourhood();
#endif	

#ifdef SOLARIS
	TIME(tms_now);
	milli = STOP(tms_now, tms_was);
#else
	NON_SOL_TIME(ru_now);
	milli = NON_SOL_STOP(ru_now, ru_was);
#endif	

	if (silent == false)
		printf("Frame neighbourhood checking took %1.3f cpu sec.\n", milli/1000.0);

#ifdef SOLARIS
	TIME(tms_was);
#else
	NON_SOL_TIME(ru_was);
#endif	

#ifdef FRAMEPRINT
	frameprint();     
	exit(1);     
#endif


	free(qry_offsets);

    /* All wgts MUST be positive at this stage */


	/* build heap of highest weights */
    if( framecount<heapsize )
		heapsize = framecount;

	if (silent == false)
		printf("Heapsize now: %d (heapfac*NUMANS) framecount: %d\n", heapsize, framecount);
	
    for( i=0 ; i<heapsize ; i++ )
		heap[i] = i;

    heapsize = buildheap(heapsize, wds);
    
	if (dumpseqs == true)
	{
		if (silent == false)
			printf("start of unsorted heapprint\n");

	    for( i=0 ; i<heapsize ; i++ )
    	{
			if (uniquearray[wds[heap[i]].frames->seqno] == true) continue;
			uniquearray[wds[heap[i]].frames->seqno] = true;
	/*    	printf("\n%d %f", wds[heap[i]].frames->seqno, wds[heap[i]].frames->framescore);  */
	    	fseek(descfp, maplist[wds[heap[i]].frames->seqno], 0);
			fread(tempstr, sizeof(char), maplist[wds[heap[i]].frames->seqno + 1] - maplist[wds[heap[i]].frames->seqno], descfp);
	/*		tempstr[maplist[wds[heap[i]].frames->seqno + 1] - maplist[wds[heap[i]].frames->seqno] + 1] = '\0'; */
			for(j=0;j<strlen(tempstr);j++)
				if (tempstr[j] == '\n')
					tempstr[j] = '\0';
			tempstr[j] = '\0';		
			printf("%s\n", tempstr);							
			curr = heap[i];
			head = wds[curr].frames;
			subjlen = cafezipread_q(tempbuf, voc, byte_array, head, &low, &high, querylen, TRUE);
			l = strlen(tempbuf);
			for(j=0;j<l;j+=50)
			{
				for(k=0;k<50&&j+k<l;k++)
					printf("%c", tempbuf[j+k]);
				printf("\n");
			}		
		}
		exit(1); 
	} /* if dumpseqs */

	/* Sort the accesses to the data into order for speed reasons */
	sort(heap, heapsize, sizeof(int), cmpfilepos);

#ifdef SOLARIS
	TIME(tms_now);
	milli = STOP(tms_now, tms_was);
#else
	NON_SOL_TIME(ru_now);
	milli = NON_SOL_STOP(ru_now, ru_was);
#endif	

	if (silent == false)
		printf("Heap build, sort and setup took %1.3f cpu sec.\n", milli/1000.0);

#ifdef SOLARIS
	TIME(tms_was);
#else
	NON_SOL_TIME(ru_was);
#endif	

#ifdef DEBUGHEAP 
    for( i=0 ; i<heapsize ; i++ )
    	printf("%d %f %d %d\n", wds[heap[i]].frames->seqno, wds[heap[i]].frames->framescore,
    	wds[heap[i]].frames->coverage, wds[heap[i]].frames->length);
	printf("End of sorted heap print\n");
#endif 
		
    for( i=0 ; i<heapsize ; i++ )
    {
		curr = heap[i];
#ifdef DEBUG
		printf("\n\nDoing seq: %d\n", curr);
		fflush(NULL);
#endif
		head = wds[curr].frames;
		
		if( head != NULL )
		{
			/* Read in the compressed sequence */
			subjlen = cafezipread_q(tempbuf, voc, byte_array, head, &low, &high, querylen, FALSE, &actualsubjlen);

#ifdef DEBUG
			printf("len: %d low: %d high: %d seq: %s\n", subjlen, low, high, tempbuf);
#endif					

			if (subjlen == 0)
			{
				fprintf(stderr, "Unexpectedly matched with a zero length sequence: %d ... aborting\n", head->seqno);
				exit(1);
			}	

		    head->result = 
		      	(RESULT *) localalign(query, tempbuf, head, head->seqno,
		                        querylen, subjlen, totalalign, silent, low,
		                        high, actualsubjlen); 
		} else
		{
			fprintf(stderr,"Frame %d vanished off the face of the earth.\n", curr);
			exit(1);
		}
    }

#ifdef SOLARIS
	TIME(tms_now);
	milli = STOP(tms_now, tms_was);
#else
	NON_SOL_TIME(ru_now);
	milli = NON_SOL_STOP(ru_now, ru_was);
#endif	
	
	if (silent == false)
		printf("Alignment took %1.3f cpu sec.\n", milli/1000.0);

#ifdef HEAPDEBUG
    for( i=0 ; i<heapsize ; i++ )
    	printf("%d %f\n", wds[heap[i]].frames->seqno, wds[heap[i]].frames->score);
#endif

	/* sort heap */
    sort(heap, heapsize, sizeof(int), cmpmatch);

#ifdef HEAPDEBUG
	printf("sorted...\n");
    for( i=0 ; i<heapsize ; i++ )
    	printf("%d %f\n", wds[heap[i]].frames->seqno, wds[heap[i]].frames->result->score);
#endif
    
	/* Clean up the vectors, we don't need them anymore */
    for(j=0;j<numgrams;j++)
    {
    	freevec(vecs[j]);
    	free(vecs[j]);
    }

	/* Free the BITVEC **vecs */
	free(vecs);
	    
	/* Throw the gram tree away */
    sfreetree(grams);	
}

int cmpdoccount(DYNSTOPNODE *v1, DYNSTOPNODE *v2)
{
	return(v1->mnode->docs - v2->mnode->docs);
}

int cmpintscores(DYNSTOPNODE *v1, DYNSTOPNODE *v2)
{
	return(v2->mnode->score - v1->mnode->score);
}

int
cmpmatch(int *w1, int *w2)
{
    return( (wds[*w1].frames->result == NULL ) ? 1 :
        ( wds[*w2].frames->result == NULL) ? -1 :  
        ( wds[*w2].frames->result->score>wds[*w1].frames->result->score ) ? 1 :
	    ( wds[*w2].frames->result->score<wds[*w1].frames->result->score ) ? -1 :
	    ( wds[*w2].frames->seqno>wds[*w1].frames->seqno ) ? 1 :
	    ( wds[*w2].frames->seqno<wds[*w1].frames->seqno ) ? -1 : 0 );
}

int
cmpframescore(int *w1, int *w2)
{
    return( ( wds[*w2].frames->framescore>wds[*w1].frames->framescore ) ? -1 :
	    ( wds[*w2].frames->framescore<wds[*w1].frames->framescore ) ? 1 : 0 );
}

int
cmpfilepos(int *w1, int *w2)
{
    return( ( wds[*w2].frames->seqno>wds[*w1].frames->seqno ) ? -1 :
	    ( wds[*w2].frames->seqno<wds[*w1].frames->seqno ) ? 1 : 0 );
}


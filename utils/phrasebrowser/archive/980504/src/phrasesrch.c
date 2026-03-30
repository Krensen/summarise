/* PhraseSrch phrase searching tools
 * Copyright (C) 1998 to Hugh Williams
 * Based (many years ago) on the VRANK pattern matching suite
 * Courtesy of Justin Zobel
 * 
 * This proword is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 * 
 * This proword is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * See Copyright.txt for further details. */


/* Query front end for ranking words in vocabulary. */
/* Usage is phrasesrch  [-s] [-rpt num]
            		    [-a num] [-n num] [-v vocab]
    -s: silent; show final stats only and errors;
    -rpt num: do each query num times over, to improve accuracy of timing
    -a num: override default number of accumulators (NUMACCUM)
    -n num: override default number of answers (NUMANS)
    -v vocab: override default vocabulary (VOCAB)
*/

#include "def.h"

/* If HASHED set, uses a limited accumulator scheme like that in FTR.
   Otherwise use an array of accumulators. */
#ifndef HASHED
#define HASHED false
#endif /* HASHED */

/* #define DEBUG */
#define DEBUGVEC

#if HASHED
#define NUMACCUM	1000			/* how many accumulators */
#endif /* HASHED */

#define HEAPFAC		100			/* multiplier on numans */
#define HEAPFRAC	10			/* divisor on vocsize */

static char queryoptions[7] = " \n+*=-\0";


typedef struct matchdocrec
{
	int		docno;
	int		offset;
	struct matchdocrec *next;
} MATCH;

int	bfac;					/* blocking factor */
MATCHWORD *wds;					/* matching words */
int	*heap;					/* of best matches */
int	heapsize;
FILE	*voc, *structure, *vectors;					/* the vocabulary */
int	vocsize;
int	numans = NUMANS;			/* number of answers */
int	noofwords;
int	glen;
char **words;
int *show;
int *seqlist;					/* The list of sequences */
int *seqlen;					/* The list of sequence lengths */
int *docwords;					/* The list of document lengths in words */

#if HASHED
int	numaccum = NUMACCUM;			/* number of accumulators */

static void createhtable();
static void inithtable();
static int addaccum(int);
#endif /* HASHED */

static void readparams(char *);
static void loadvoc(char *);
static int loadindex(char *);
static void loadvector(BITVEC *, long);
static void loadmap(char *, int *, int *, int *);
static int cmpvec(BITVEC **,BITVEC **);		/* for sort */
static int cmpmatch(int *,int *);	/* for sort */
static int cmpnum(MATCHWORD *,MATCHWORD *);	/* for sort */
static void prettyprintdocs(BITVEC*, int, char*);

main(int argc, char *argv[])
{
    int		off, ng, qlen, qcnt;
    int		i, j, k;
    int		getrusage(), ftime();
    int		silent = false;			/* final status only */
    int		eval = false;			/* output for ranking */
    int		comb = false;			/* output for combining */
    int		manytimes = false;		/* execute each q rpt times */
    int		numwords;			/* numbers of things */
    int		tmatch, match;			/* numbers of matches */
    int		rpt = 1;			/* tot num of iterations */
    int		repeat;				/* number of iterations left */
    char	buf[BUFLEN], *rindex(); /* MAX */
    char    *paramsuf = PARAMSUF, paramindex[BUFLEN];
    char	*ptr, buf2[BUFLEN];
    char	origq[BUFLEN], query[BUFLEN];	/* query string, in alnum */
    char	*vocab = VOCAB, *indsuf = INDSUF, vocindex[BUFLEN];
    double	milli;
	char	mapfile[FILEBUF];
#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else /* SOLARIS */
    struct rusage ru_was, ru_now;
#endif /* SOLARIS */

restart:
#if HASHED
    if( argc >= 3 && strcmp(argv[1], "-a") == 0 )
    {
		numaccum = atoi(argv[2]);
		argc -= 2, argv += 2;
		goto restart;
	}
#endif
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
    if( argc >= 2 )
    {
		fprintf(stderr, "Usage: phrasesrch [-s] [-rpt num]\n");
		fprintf(stderr, "                  [-a num] [-n num] [-v voc]\n");
		exit(1);
    }


    sprintf(vocindex, "%s.%s", vocab, indsuf);
    sprintf(paramindex, "%s.%s.%s", vocab, indsuf, paramsuf);
	sprintf(mapfile, "%s.%s.m", vocab, indsuf);
    readparams(paramindex);



    heapsize = HEAPFAC*numans;
    if( heapsize>vocsize )
		heapsize = vocsize;
    else if( heapsize<vocsize/HEAPFRAC )
		heapsize = vocsize/HEAPFRAC;
    
    heap = (int *) malloc(heapsize * sizeof(int));
#if HASHED
    if( numaccum < heapsize )
	numaccum = heapsize;
    wds = (MATCHWORD *) malloc(numaccum * sizeof(MATCHWORD));
    createhtable();
#else /* HASHED */
    wds = (MATCHWORD *) malloc(vocsize * sizeof(MATCHWORD));
#endif /*HASHED */

#ifdef SOLARIS
    (void) times(&tms_was);
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_was);
#endif /* SOLARIS */

	seqlist = (int *) malloc(vocsize * sizeof(int));
	seqlen  = (int *) malloc(vocsize * sizeof(int));
	docwords = (int *) malloc(vocsize * sizeof(int));

	initgolhash();
    loadvoc(vocab);
	loadmap(mapfile, seqlist, seqlen, docwords);
	minithash();
    ng = loadindex(vocindex);	/* sets bfac, dophonetic */

#ifdef SOLARIS
    (void) times(&tms_now);
    milli = 1000.0 * ( ( tms_now.tms_utime + tms_now.tms_stime )
	    - ( tms_was.tms_utime + tms_was.tms_stime ) ) / (double) CLK_TCK;
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_now);
    milli = 1000.0 * ( ru_now.ru_utime.tv_sec - ru_was.ru_utime.tv_sec )
	    + 0.001*( ru_now.ru_utime.tv_usec - ru_was.ru_utime.tv_usec );
#endif /* SOLARIS */

    if( !silent && !eval && !comb )
		printf("ps> ");
#ifdef SOLARIS
    (void) times(&tms_was);
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_was);
#endif /* SOLARIS */

    for( tmatch=qcnt=0 ; ( ptr = gets(buf) ) != NULL ; qcnt++ )
    {
		match = 0;

		for( k=j=0 ; buf[j]!='\0' ; j++ )
/*		    if( validchar(buf[j]) )
		    {
*/				origq[k] = buf[j];
				k++;
/*		    } */

		origq[k] = '\0';
		qlen = j;

		for( k=j=0 ; ptr[j]!='\0' ; j++ )
/*		    if( validchar(ptr[j]) )
		    {
*/				query[k] = ptr[j];
				k++;
/*		    } */
		query[k] = '\0';
		qlen = k;

		if( qlen == 0 )
		    goto skiplook;

		repeat = rpt - 1;	/* re-execute `rpt' many times */

doitagain:
		numwords = findwords(ptr);

		if( numwords == 0 )
		{
		    if( !eval && !comb )
			fprintf(stderr, "Can't proceed -- no words given\n");
		}
		else
		{
			findranks(numwords, query);
		    if( repeat == 0 && eval )
				printf("%s", origq);
		    /* probable BUG --should stop when wgt <=0 */
			/* HEW hack */
			goto skiplook;
		    for( j=0 ; j<numans && wds[heap[j]].num != -1 ; j++ )
		    {
				off = wds[heap[j]].num;
			    if( repeat == 0 && wds[heap[j]].wgt>0 ) /* BUG untested */
			    {
					match++;
					if( eval )
					    printf(" %s", voc[off]);
					else if( comb )
					    printf("%s %1.3f\n", voc[off], wds[heap[j]].wgt);
					else if( !silent )
					    printf("%-15s [%1.2f]\n",voc[off],wds[heap[j]].wgt);
			    }
		    }
		    if( repeat == 0 && eval )
				printf("\n");
		}

		if( repeat > 0 )
		{
		    repeat--;
		    goto doitagain;
		}

skiplook:
		tmatch += match;

		if( !silent && !eval && !comb )
		    printf("ps> ");
	}
#ifdef SOLARIS
    (void) times(&tms_now);
    milli = 1000.0 * ( ( tms_now.tms_utime + tms_now.tms_stime )
	    - ( tms_was.tms_utime + tms_was.tms_stime ) ) /
	    ( (double) CLK_TCK*qcnt*rpt );
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_now);
    milli = ( 1000.0*( ru_now.ru_utime.tv_sec - ru_was.ru_utime.tv_sec )
	  + 0.001*( ru_now.ru_utime.tv_usec-ru_was.ru_utime.tv_usec )
	)/( qcnt*rpt );
#endif /* SOLARIS */

    if( !eval && !comb )
    {
		fprintf(stderr,"#N\tng\tnumq\tblock\tcpu\tmatch\taccum  #vrank\n");
#if HASHED
		fprintf(stderr,"%d\t%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n",
			    GRAMLEN, ng, qcnt, bfac, 
			    milli, tmatch, numaccum);
#else /* HASHED */
		fprintf(stderr,"%d\t%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n",
			    GRAMLEN, ng, qcnt, bfac, 
			    milli, tmatch, vocsize);
#endif /* HASHED */
    }
    
    /* freemem(); */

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
	fread(&noofwords, sizeof(int), 1, fp);
    fread(&tmp, sizeof(int), 1, fp);
	printf("Phrasesrch version        : %d\n\n\n", tmp);
    fclose(fp);
}


/* Load vocabulary */
void
loadvoc(char *vocab)
{
	char tempbuf[FILEBUF];
	
	sprintf(tempbuf, "%s", vocab);
	
    if( ( voc = fopen(tempbuf, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open database: %s for reading.\n", vocab);
		exit(1);
    }
}

void
loadmap(char *mapfile, int *doclist, int *doclen, int *docwords)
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
		 /* Set the sequence offset */
		 seqfileoffset += vbyteread(fp);
		 seqlist[i]= seqfileoffset;	

		/* Get the sequence length */
		seqlen[i] = vbyteread(fp);

		/* Get the numnber of words in the document */
		docwords[i] = vbyteread(fp);
	}
    fclose(fp);
}


/* Load vocabulary index */
int
loadindex(char *vocindex)
{
    char	word[GRAMLEN], nextword[GRAMLEN];
    int		i, j, k, l;
    MNODE	*thenode;
    FILE	*fopen();
	char 	indfile[FILEBUF];
	int		vecoffset = 0, lastvecoffset = 0;
	int		cool = FALSE;
	char	buf[BUFLEN];

	sprintf(indfile, "%s.s", vocindex);
    if( ( structure = fopen(indfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open structure file: %s for reading.\n", indfile);
		exit(1);
    }

	sprintf(indfile, "%s.v", vocindex);
    if( ( vectors = fopen(indfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open vector file: %s for reading.\n", indfile);
		exit(1);
    }

	printf("Structure file loading... "); 
    
	/* i counts the word/nextword combinations (ie. structure file entries) */
    for( i=0 ;; i++ )
    {
		if (cool == FALSE)
		{
			if ((j = vbyteread(structure)) == -1)
			{
				/* Assume that the read has completed */
				printf("Complete.\n");
				break;
			}	

			if (j != 0)
			{
				fprintf(stderr, "\nExpecting a new word separator (0), got: %d\n", j);
				exit(1);
			}	
		} else
			cool = FALSE;

		k = vbyteread(structure);
		if (k < 0 || k > GRAMLEN)
		{
			fprintf(stderr, "\nWord number %d of length %d (!) (last word was: %s)\n", i, k, word);
			fread(buf, sizeof(char), k, structure);
			fprintf(stderr, "*%s*\n", buf);
			exit(1);
		}	

		j = vbyteread(structure);
		if (j < 0 || j > GRAMLEN)
		{
			fprintf(stderr, "\nFront coded word of length %d (!)\n", j);
			exit(1);
		}	

		if (fread(&word[k-j], sizeof(char), j, structure) < 1)
		{
			fprintf(stderr, "Read error on word itself --- structure\n");
			exit(1);
		}		

		word[k] = '\0';

#ifdef DEBUG2
		printf("length: %d read: %d word: *%s*\n", k, j, &word[0]);
		fflush(NULL);
#endif		

#ifdef DEBUG
		printf("Inserting: *%s* *%s*\n", word, nextword);
		fflush(NULL);
#endif
		thenode = hminsert(word);
		thenode->nextwordoffset = ftell(structure);

		/* Now move through each of the nextwords (kind of a do-nothing thing!) */
		for (k=0;;k++,i++)
		{
			/* nextword count */
			if ((j = vbyteread(structure)) == -1)
			{
				/* Assume that the read has completed */
				break;
			}

			/* new word (not a nextword?)? */
			if (j == 0)
			{
				cool = TRUE;
				break;
			}

			/* Length of nextword */
			l = vbyteread(structure);
			if (l < 0 || l > GRAMLEN)
			{
				fprintf(stderr, "\nNextword of length %d (!)\n", l);
				exit(1);
			}	

			/* Front code length of nextword */
			j = vbyteread(structure);
			if (j < 0 || j > GRAMLEN)
			{
				fprintf(stderr, "\nFront coded nextword of length %d (!)\n", j);
				exit(1);
			}	

			/* the nextword */
			if (fread(&nextword[l-j], sizeof(char), j, structure) < 1)
			{
				fprintf(stderr, "Read error on nextword itself --- structure\n");
				exit(1);
			}		

			nextword[l] = '\0';

#ifdef DEBUG2
			printf("length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on vector offset --- structure\n");
				exit(1);		
			}

			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on number of docs --- structure\n");
				exit(1);		
			}
#ifdef DEBUG
			printf("doc count: %d\n", l);
			fflush(NULL);
#endif			
		}
		
		/* This records the number of nextwords */
		thenode->docs = k;
    }

	/* Return the number of words/nextword combinations */
    return(i);
}

int
loadnextwords(long nextwordoffset, char **nextwords, long *vecoffsets, int *nextworddoccount)
{
		int i,j,k,l;
		char nextword[GRAMLEN];
		long vecoffset = 0, lastvecoffset = 0;
		
		if (fseek(structure, nextwordoffset, SEEK_SET) == -1)
		{
			fprintf(stderr, "Error seeking to %d in structure file\n", nextwordoffset);
			exit(1);
		}	
		
		/* Now move through each of the nextwords (kind of a do-nothing thing!) */
		for (k=0;;k++)
		{
			/* nextword count */
			if ((j = vbyteread(structure)) == -1)
			{
				/* Assume that the read has completed */
				break;
			}

			/* new word (not a nextword?)? */
			if (j == 0)
				break;

			/* Length of nextword */
			l = vbyteread(structure);
			if (l < 0 || l > GRAMLEN)
			{
				fprintf(stderr, "\nNextword of length %d (!)\n", l);
				exit(1);
			}	

			/* Front code length of nextword */
			j = vbyteread(structure);
			if (j < 0 || j > GRAMLEN)
			{
				fprintf(stderr, "\nFront coded nextword of length %d (!)\n", j);
				exit(1);
			}	

			/* the nextword */
			if (fread(&nextword[l-j], sizeof(char), j, structure) < 1)
			{
				fprintf(stderr, "Read error on nextword itself --- structure\n");
				exit(1);
			}		

			nextword[l] = '\0';

			nextwords[k] = (char *) malloc(sizeof(char)*l);
			strcpy(nextwords[k], nextword);

#ifdef DEBUG2
			printf("length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on vector offset --- structure\n");
				exit(1);		
			}


			vecoffsets[k] = vecoffset + lastvecoffset;	
			lastvecoffset = vecoffsets[k];

			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on number of docs --- structure\n");
				exit(1);		
			}

			nextworddoccount[k] = l;
			

#ifdef DEBUG
			printf("doc count: %d\n", nextworddoccount[k]);
			fflush(NULL);
#endif			
		}
}

long
checknextword(long fileoffset, char *theword, int *nextworddoccount)
{
		int i,j,k,l;
		char nextword[GRAMLEN];
		long vecoffset = 0, lastvecoffset = 0;
		
		if (fseek(structure, nextwordoffset, SEEK_SET) == -1)
		{
			fprintf(stderr, "Error seeking to %d in structure file\n", nextwordoffset);
			exit(1);
		}	
		
		/* Now move through each of the nextwords, looking for "theword" */
		for (k=0;;k++)
		{
			/* nextword count */
			if ((j = vbyteread(structure)) == -1)
			{
				/* Assume that the read has completed */
				break;
			}

			/* new word (not a nextword?)? */
			if (j == 0)
				break;

			/* Length of nextword */
			l = vbyteread(structure);
			if (l < 0 || l > GRAMLEN)
			{
				fprintf(stderr, "\nNextword of length %d (!)\n", l);
				exit(1);
			}	

			/* Front code length of nextword */
			j = vbyteread(structure);
			if (j < 0 || j > GRAMLEN)
			{
				fprintf(stderr, "\nFront coded nextword of length %d (!)\n", j);
				exit(1);
			}	

			/* the nextword */
			if (fread(&nextword[l-j], sizeof(char), j, structure) < 1)
			{
				fprintf(stderr, "Read error on nextword itself --- structure\n");
				exit(1);
			}		

			nextword[l] = '\0';

#ifdef DEBUG2
			printf("length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on vector offset --- structure\n");
				exit(1);		
			}


			vecoffset += lastvecoffset;	
			lastvecoffset = vecoffset;

			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on number of docs --- structure\n");
				exit(1);		
			}

			*nextworddoccount = l;

			if (strcmp(nextword, theword) == 0)
				/* found theword in the nextword list */
				return(vecoffset);				

#ifdef DEBUG
			printf("doc count: %d\n", nextworddoccount[k]);
			fflush(NULL);
#endif			
		}
}

/* Search buf for all words, and returns the number found.
   Words are returned in appearance order */
int
findwords(char *buf)
{
    int		i, j, k, num, len;
    int		ok;				/* have a valid word */
    int		top;				/* last possible alpha char */
	int		last;

    len = strlen(buf);
    num = 0; 
    top = len - 1;
    last = 0;

	words = (char **) malloc (sizeof(char*) * len);
	show  = (int *) malloc (sizeof(int) * len);

	/* Look for words */
	for(i=0; i<=len; i++)
	{
#ifdef DEBUG
		fprintf(stderr, "i: %d buf[i]: %c buflen: %d\n", i, buf[i], len);
		fflush(NULL);
#endif
		if ((strchr(queryoptions, buf[i]) != NULL) || i == len) 
		{
			words[num] = (char *) malloc(sizeof(char) * GRAMLEN);
			strncpy(words[num], buf+last, i-last);
			words[num][i-last] = '\0';
			show[num] = FALSE;
			while ((strchr(queryoptions, buf[i]) != NULL) && i<len)
			{
				if (buf[i] == '+')
					show[num] = SHOWWORDS;
				if (buf[i] == '-')
					show[num] = SHOWLISTS;
				if (buf[i] == '=')
					show[num] = SHOWDOCS;
				i++;
			}		
				
			last = i;
#ifdef DEBUG
			fprintf(stderr,"newword: %s\n", words[num]);
			fflush(NULL);
#endif
			num++;
		}
	}
#ifdef DEBUG
	fprintf(stderr,"num: %d\n", num);
	fflush(NULL);
#endif
    return(num);
}

void
loadvector(BITVEC *vp, long fileoffset)
{

    if (fseek(vectors, fileoffset, SEEK_SET) == -1)
    {
        printf("Error seeking in vector file at offset: %d\n", fileoffset);
        exit(1);
    }

    initvec(vp, INITVECLEN);

    if( vbytereadvec(vp, vectors) < 0 )
    {
        fprintf(stderr, "Vectors file abnormally terminated.\n");
        exit(1);
    }   
}

void 
prettyprintvector(BITVEC *vp, int docs)
{
		int b_seqno, b_offset;
		int ret, l, count, offset, tmp, j;

		resetvec(vp);  

		/* Calculate b_seqno for the Golomb decompression */
		b_seqno = (int) (0.69 * ((double) vocsize / (double) docs)); 

		/* HEW bugfix */
		if (b_seqno < 1) b_seqno = 1;
		
		/* for each document in the vector (ret == seqno) */
		for(ret=0, l=0; l<docs;  l++)
		{
			ret+=getgolomb(vp, b_seqno);
			printf(" %d ", ret);

			/* count == number of offsets */
		    count = getgamma(vp);

			printf("[%d:", count);
	
			offset = -1;

			/* Calculate b_offset for Golomb decompression */
			b_offset = (int) (0.69 * ((double)seqlen[ret] / (double) count));
			
			/* Get all the offsets for this gram in this sequence */
		    for(j=0; j<count; j++)
		    {
				/* Get the offset */
 	    	 	tmp = getgolomb(vp, b_offset);

				offset += tmp;
				printf(" %d", offset);
		    }		
		printf("]" );
		fflush(NULL);
		}
}

int
mergevector(BITVEC *vp, MATCH *relevantdocs, int nwdoccount)
{
	int b_seqno, b_offset;
	int ret, l, count, offset, tmp, j;
	MATCH *lastnode;
	int firsttime = FALSE;
	int matchingdocs = 0;
	int quit = FALSE;

	resetvec(vp);  

	/* Calculate b_seqno for the Golomb decompression */
	b_seqno = (int) (0.69 * ((double) vocsize / (double) nwdoccount)); 

	/* HEW bugfix */
	if (b_seqno < 1) b_seqno = 1;

	if (relevantdocs == NULL)
		firsttime = TRUE;
	else
		thenode = lastnode = relevantdocs;		

	/* for each document in the vector (ret == seqno) */
	for(ret=0, l=0; l<nwdoccount && quit == FALSE;  l++)
	{
		ret += getgolomb(vp, b_seqno);

		/* Is this the first word in the query? */
		if (firsttime != TRUE)
		{
			/* Now move through the relevantdocs list until we find (or miss) this doc # */		
			/* HEW: optimisation: we can throw away non-matching nodes at this point */

			while(thenode != NULL && thenode->docno < ret)
			{
				if (thenode == relevantdocs)
					relevantdocs = thenode->next;
				else
				{
					lastnode->next = thenode->next;
					free(thenode);
				}							
				lastnode = thenode;
				thenode = thenode->next;
			}

			/* If thenode is NULL, then no documents are going to match */
			if (thenode == NULL)
			{
				quit = TRUE;
				break;
			}	

			/* count == number of offsets */
			count = getgamma(vp);

			offset = -1;

			/* Calculate b_offset for Golomb decompression */
			b_offset = (int) (0.69 * ((double)seqlen[ret] / (double) count));
			
			/* Get all the offsets for this gram in this sequence */
			for(j=0; j<count; j++)
			{
				/* Get the offset */
 	    		tmp = getgolomb(vp, b_offset);

				offset += tmp;
				while (thenode != NULL && thenode->docno == ret && thenode->offset < (offset - 1))
				{
					if (thenode == relevantdocs)
						relevantdocs = thenode->next;
					else
					{
						lastnode->next = thenode->next;
						free(thenode);
					}							
					lastnode = thenode;
					thenode = thenode->next;
				}
						
				if (thenode	== NULL)
				{
					quit = TRUE;
					break;
				}
					
				/* Is this a matching node? */
				if (thenode->docno == ret && thenode->offset == offset - 1)
				{
					thenode->offset = offset;
					matchingdocs++;							
				}	
	
				/* Now, move on to the next node */
				thenode = thenode->next;		
			}
		} else
		/* This is the first query, so insert everything */
		{
			/* count == number of offsets */
			count = getgamma(vp);

			offset = -1;

			/* Calculate b_offset for Golomb decompression */
			b_offset = (int) (0.69 * ((double)seqlen[ret] / (double) count));
			
			/* Get all the offsets for this gram in this sequence */
			for(j=0; j<count; j++)
			{
				/* Get the offset */
 	    		tmp = getgolomb(vp, b_offset);

				offset += tmp;
				newnode = (MATCH *) malloc(sizeof(MATCH));
				newnode->next = NULL;
				newnode->docno = ret;
				newnode->offset = offset;
				if (relevantdocs == NULL)
				{
					relevantdocs = newnode;
					lastnode = relevantdocs;
				}	
				lastnode->next = newnode;	
				lastnode = newnode;	
			}		
		}			
	}
	return(matchingdocs);
}

void
prettyprintdocs(BITVEC *vp, int docs, char *answers)
{
		int b_seqno, b_offset;
		int ret, count, offset, tmp;
		int i, j, k, l;
		char buf[BUFLEN], buf2[BUFLEN];
		int highlight, stop;


		resetvec(vp);  

		/* Calculate b_seqno for the Golomb decompression */
		b_seqno = (int) (0.69 * ((double) vocsize / (double) docs)); 

		/* HEW bugfix */
		if (b_seqno < 1) b_seqno = 1;
		
		/* for each document in the vector (ret == docno) */
		for(ret=0, l=0; l<docs;  l++)
		{
			ret += getgolomb(vp, b_seqno);
/*			printf("%d: ", ret); */

			/* Find the document in the vocab */
			/* This is a hack, we should sort the document list first */
			fseek(voc, seqlist[ret-1], SEEK_SET);

			/* Read in the document */
			fread(buf, sizeof(char), seqlen[ret], voc);

			buf[seqlen[ret]] = '\0';

			/* count == number of offsets */
		    count = getgamma(vp);

			offset = -1;

			/* Calculate b_offset for Golomb decompression */
			b_offset = (int) (0.69 * ((double)seqlen[ret] / (double) count));
			
			/* Get all the offsets for this gram in this sequence and hack them into bold */
			
			/* Get the offset */
 	    	offset += getgolomb(vp, b_offset);
			
			/* Hack-a-rama to highlight matching words */
			highlight = FALSE;
			stop = FALSE;
			for(k=i=j=0;k<seqlen[ret];k++)
			{
				if (k == offset)
					highlight = TRUE;
				
				if (highlight == FALSE)
					buf2[i++] = buf[k];
				else
				{
					while(buf[k] != ' ' && buf[k] != '\0' && buf[k] != '\n' && k < seqlen[ret])
					{
						buf2[i++] = buf[k];
						buf2[i++] = '\b';
						buf2[i++] = buf[k++];
					}
					if (k < seqlen[ret]) 
						buf2[i++] = buf[k];
					highlight = FALSE;
					if (++j < count)
						offset += getgolomb(vp, b_offset);
				}	
		    }		
			buf2[i] = '\0';
			strcpy(buf, buf2);
			strcat(answers, buf);
		}
}


/* Find all words matching words; returns the number of matches */
int
findranks(int numwords, char *query) /* MAX */
{
	BITVEC	**vp; 				/* bitvectors */
    MNODE	*thenode;			/* for curr. word */
    int		i, j, k, ret;
    char	buf2[BUFLEN], *ptr;
    char	word[GRAMLEN];
    int		lim;				/* of words */
    int		qlen;
    int		curr = 0;			/* ptr to wds */
    float	maxwgt, minwgt;			/* max, min in heap */
    int		lendiff;
	char	***nextwordarray;	/* an array of nextwords for each word */
	long	**nextwordvectors; 	/* an array of vector offsets for each nextword for each word*/
	int		**nextworddoccount;		/* an array of counters for each nextword for each word */
	char	answers[BUFLEN];
	FILE 	*output = NULL;
	
#if HASHED
    int		runout = false;			/* whether slots left */
#endif /* HASHED */

#if HASHED
    lim = numaccum;
    inithtable();
#else /* HASHED */
    lim = vocsize;
#endif /* HASHED */

	nextwordarray = (char***) malloc(sizeof(char**)*numwords);
	nextwordvectors = (long**) malloc(sizeof(long*)*numwords);
	nextworddoccount = (int**) malloc(sizeof(int*)*numwords);
	vp = (BITVEC**) malloc(sizeof(BITVEC*)*numwords);

	/* Get all vectors */
    for( j=i=0 ; i<numwords ; i++ ) /* for each word */
    {
		strcpy(word, words[i]);
		thenode = hmfetch(word);
		if (i+1 < numwords)
		{
			strcpy(nextword, words[i+1];
			thenextnode = hmfetch(nextword);
		}
		else
		{		
			nextword = NULL;
			thenextnode = NULL;
		}

		if (thenode != NULL)
		{	
			printf("Nextwords for \"%s\": %d\n", word, thenode->docs);

			/* Does the user want us to go and get ALL the nextwords? */
			if (show[i] > 0)
			{
				/* thenode->docs is really not a reflection of the fact that thenode->docs
				   is actually the NUMBER OF NEXTWORDS for "word" */
				nextwordarray[i] = (char**) malloc(sizeof(char*) * thenode->docs);
				nextwordvectors[i] = (long*) malloc(sizeof(long) * thenode->docs);
				nextworddoccount[i] = (int*) malloc(sizeof(int) * thenode->docs);
				vp[i] = (BITVEC*) malloc(sizeof(BITVEC) * thenode->docs); 
				loadnextwords(thenode->nextwordoffset, nextwordarray[i], nextwordvectors[i], nextworddoccount[i]);
				switch (show[i])
				{
					case SHOWWORDS:
						printf("Nextwords: ");
						for(k=0;k<thenode->docs;k++)
						{
							printf("%s (%d) ", nextwordarray[i][k], nextworddoccount[i][k]);
							if (k != 0 && k % 5 == 0)
								printf("\n");
						}		
						printf("\n");
						break;
					case SHOWLISTS:
						for(k=0;k<thenode->docs;k++)
						{
							printf("%s (%d) ", nextwordarray[i][k], nextworddoccount[i][k]);
							loadvector(&vp[i][k], nextwordvectors[i][k]);
							prettyprintvector(&vp[i][k], nextworddoccount[i][k]); 
							printf("\n");
						}		
						printf("\n");
						break;
					case SHOWDOCS:
						answers[0] = '\0';
						for(k=0;k<thenode->docs;k++)
						{
							loadvector(&vp[i][k], nextwordvectors[i][k]);
							prettyprintdocs(&vp[i][k], nextworddoccount[i][k], answers);  
						}		
					    output = popen("less", "w");
						fprintf(output, "%s", answers);
					    pclose(output);
						break;	
					default:
						printf("Query evaluation mechanism not supported\n");
				}		

				if (thenextnode == NULL) /* made it to the end of the list of query terms? */
				{
					/* Ok, so we've ACTUALLY made it to the the end of the query terms */
					evaluatevectors(vp);
				}
		
				if (thenextnode != NULL) /* there is a next word */
				{
					vp[i] = (BITVEC*) malloc(sizeof(BITVEC));

					loadspecificnextword(thenode->nextwordoffset, vp[i], nextword);
				}
			} /* if (thenode != NULL) */
		}
		else
			printf("No nextwords for \"%s\"\n", word);
    } /* for each query term */
    numwords = j;		/* forget about unused words */
    return;
}

/* Find all phrases and process as directed */
int
findranks(int numwords, char *query) /* MAX */
{
	BITVEC	*vp; 				/* bitvectors */
    MNODE	*thenode;			/* for curr. word */
    int		i, j, k, ret;
    char	buf2[BUFLEN], *ptr;
    char	word[GRAMLEN];
    int		lim;				/* of words */
    int		qlen;
    int		curr = 0;			/* ptr to wds */
    float	maxwgt, minwgt;			/* max, min in heap */
    int		lendiff;
	char	**nextwordarray;	/* an array of nextwords for each word */
	long	*nextwordvectors; 	/* an array of vector offsets for each nextword for each word*/
	int		*nextworddoccount;		/* an array of counters for each nextword for each word */
	char	answers[BUFLEN];
	FILE 	*output = NULL;
	MATCH	*relevantdocstruct; /* A linked list of matching docs and offsets */
	
#if HASHED
    int		runout = false;			/* whether slots left */
#endif /* HASHED */

#if HASHED
    lim = numaccum;
    inithtable();
#else /* HASHED */
    lim = vocsize;
#endif /* HASHED */


	relevantdocstruct = NULL;
	
	/* Get all vectors */
    for( j=i=0 ; i<numwords ; i++ ) /* for each word */
    {
		strcpy(word, words[i]);
		thenode = hmfetch(word);

		/* This word has no nextwords (may not be in vocab, or may not have nextwords) */
		if (thenode == NULL)
		{
			printf("\"%s\" has no nextwords.\n", word);
			/* If this isn't the first word of all, there may still be matching phrases */
			if (i != 0)
				prettyprint(show[i], relevantdocstruct);

			/* No further processing is possible */
			break;
		}

		/* thenode must not be NULL to have got this far */

		/* Now, is there another word in the phrase (or is this the last word? */
		if (i+1 < numwords)					
		/* So, there can only be one nextword */
		{
			/* Is t<i+1> a nextword for t<i> (ie. is it in the list?) */
			/* Load the nextworddoccount for vector decoding (b needs this) */
			if ((vectoroffset = checknextword(thenode->nextwordoffset, words[i+1], &nwdoccount)) != -1)
			/* Yes, t<i+1> is a nextword for t<i> */
			{
				/* Retrieve the vector for t<i> (ie. the nextword locations) */
				/* Merge the vector with any valid existing document/offsets */
				/* Note: they only merge if SAME document and stored offset */
				/*       is one less than the current offset, or i=1 */
				tempvp = (BITVEC*) malloc(sizeof(BITVEC)); 
				loadvector(tempvp, vectoroffset);

				tempint = matchingdocs;
				if ((matchingdocs = mergevector(tempvp, relevantdocstruct, nwdoccount)) == 0)
				{
					printf("The query phrase does not occur in the collection.\n");
					printf("(adding the word \"%s\" reduced the matches from %d to 0)\n", word[i+1], tempint);					
					freevec(tempvp);
					free(tempvp);	
					/* No further processing is possible */
					break;
				} else
					printf("Added \"%s\". Matching collection phrases: %d\n", word[i+1], matchingdocs);	
				freevec(tempvp);
				free(tempvp);
			} else
			/* No, t<i+1> is NOT a nextword for t<i> */
			{
				printf("The query phrase does not occur in the collection.\n");
				printf("(the word \"%s\" never occurs after \"%s\")\n", word[i+1], word[i]);

				/* No further processing is possible */
				break;
			}	

		} else
		/* This is the last word in the phrase... resolve the query */
		/* This may result in more than one nextword */
		{
			/* Initialise some structures to store the nextword info */
			/* OH:  thenode->docs is really not a reflection of the fact that thenode->docs
					is actually the NUMBER OF NEXTWORDS for "word" */
			/* Load the last vector(s) for the term t<i> */
			nextwordarray = (char**) malloc(sizeof(char*) * thenode->docs);
			nextwordvectors = (long*) malloc(sizeof(long) * thenode->docs);
			nextworddoccount = (int*) malloc(sizeof(int) * thenode->docs);
			vp = (BITVEC*) malloc(sizeof(BITVEC) * thenode->docs); 

			loadnextwords(thenode->nextwordoffset, nextwordarray, nextwordvectors, nextworddoccount);
			for(k=0;k<thenode->docs;k++)
			{
				loadvector(&vp[k], nextwordvectors[k]);
				mergevector(&vp[k], relevantdocstruct, nextworddoccount[k]);
			}		

			/* Now print out the results as instructed */
			prettyprint(show[i], relevantdocstruct);
		}
    } /* for each query term */
}




int
diff(int i1, int i2)
{
    return( ( i1>i2 ) ? i1-i2 : i2-i1 );
}


#if HASHED
int	*htable;
int	numwds;

void
createhtable()
{
    htable = (int *) malloc(numaccum * 2 * sizeof(int));
}


void
inithtable()
{
    int		i;

    numwds = 0;
    for( i=0 ; i<numaccum * 2 ; i++ )
	htable[i] = -1;		/* mark node as unused */
}


/* Returns address of accumulator for wdnum, of -1 if none */
int
addaccum(int wdnum)
{
    int		hval, curr;

    hval = ( wdnum * 17 ) % numaccum;
    curr = htable[hval];
    if( curr == -1 )
    {
	if( numwds < numaccum-1 )
	{
	    htable[hval] = numwds;
	    curr = numwds;
	    wds[curr].num = wdnum;
	    wds[curr].next = -1;
	    numwds++;
	}
    }
    else
    {
	while( wds[curr].num != wdnum && wds[curr].next != -1 )
	    curr = wds[curr].next;
	if( wds[curr].num != wdnum && numwds < numaccum-1 )
	{
	    wds[curr].next = numwds;
	    curr = numwds;
	    wds[curr].num = wdnum;
	    wds[curr].next = -1;
	    numwds++;
	}
    }
    return(curr);
}
#endif /* HASHED */


int
cmpvec(BITVEC **v1, BITVEC **v2)
{
    return( veclen(*v1) - veclen(*v2) );
}


int
cmpmatch(int *w1, int *w2)
{
    return( ( wds[*w2].wgt>wds[*w1].wgt ) ? 1 :
	    ( wds[*w2].wgt<wds[*w1].wgt ) ? -1 :
	    ( wds[*w2].num>wds[*w1].num ) ? 1 :
	    ( wds[*w2].num<wds[*w1].num ) ? -1 : 0 );
}


int
cmpnum(MATCHWORD *w1, MATCHWORD *w2)
{
    return( w1->num-w1->num );
}



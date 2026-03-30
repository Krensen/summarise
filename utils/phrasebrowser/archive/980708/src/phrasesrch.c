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
#include "cgic.h"

/* If HASHED set, uses a limited accumulator scheme like that in FTR.
   Otherwise use an array of accumulators. */
#ifndef HASHED
#define HASHED false
#endif /* HASHED */

/* #define DEBUG */
/* #define DEBUGNODES   */

#if HASHED
#define NUMACCUM	1000			/* how many accumulators */
#endif /* HASHED */

#define HEAPFAC		100			/* multiplier on numans */
#define HEAPFRAC	10			/* divisor on vocsize */

/* #define KNOCK  */


static char queryoptions[7] = " \n+*=-\0";


typedef struct matchdocrec
{
	int		docno;
	int		offset;
	int		mark;
	struct matchdocrec *next;
} MATCH;

int	bfac;					/* blocking factor */
int	*heap;					/* of best matches */
int	heapsize;
FILE	*voc, *structure, *vectors;					/* the vocabulary */
int	vocsize;
int	numans = NUMANS;			/* number of answers */
int	noofwords;
int	glen;
char **words;
int *show;
long *seqlist;					/* The list of sequences */
int *seqlen;					/* The list of sequence lengths */
int *docwords;					/* The list of document lengths in words */
MATCH	*relevantdocstruct; 	/* A linked list of matching docs and offsets */
char	origq[FILEBUF], query[FILEBUF];	/* query string, in alnum */

static void readparams(char *);
static void loadvoc(char *);
static int loadindex(char *);
static void loadvector(BITVEC *, long);
static void loadmap(char *);
static int cmpvec(BITVEC **,BITVEC **);		/* for sort */
static int cmpmatch(int *,int *);	/* for sort */
static void prettyprintdocs(BITVEC*, int, char*);
static void prettyprint(int, int, char **, int);

int cgiMain()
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

    char	vocab[FILEBUF], *indsuf = INDSUF, vocindex[BUFLEN];
    double	milli;
	char	mapfile[FILEBUF];
#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else /* SOLARIS */
    struct rusage ru_was, ru_now;
#endif /* SOLARIS */

	/* Come up with a header */
	cgiHeaderContentType("text/html");
	fprintf(cgiOut, "<HTML><HEAD>\n");
	fprintf(cgiOut, "<TITLE>PhraseBrowser Results</TITLE></HEAD>\n");
	fprintf(cgiOut, "<body bgcolor=\"white\">\n");
	fprintf(cgiOut, "<table cellpadding=5>\n");
	fprintf(cgiOut, "<tr>\n");
	fprintf(cgiOut, "<td valign=top>\n");
	fprintf(cgiOut, "<p align=center>\n");
	fprintf(cgiOut, "<a href=\"http://www.rmit.edu.au\"><img src=\"../logo_rmit.gif\" alt=\"rmit\" width=141 height=46 border=0></a>\n");
	fprintf(cgiOut, "</p>\n");
	fprintf(cgiOut, "</td>\n");
	fprintf(cgiOut, "<td valign=top><font size=7>Multimedia Database Systems - PhraseBrowser</font>\n");
	fprintf(cgiOut, "<hr size=2>\n");
	fprintf(cgiOut, "</td>\n");
	fprintf(cgiOut, "</tr>\n");
	fprintf(cgiOut, "</table>\n");
	fprintf(cgiOut, "<BODY><H1>PhraseBrowser</H1>\n");


	cgiFormStringNoNewlines("query", query, 128);
	fprintf(cgiOut, "<b>Query: %s</b><BR>\n", query);


	fprintf(cgiOut, "<form method=\"POST\" action=\"phrasecli\">\n");
	fprintf(cgiOut, "<p>\n");
	cgiFormStringNoNewlines("vocab", origq, 128);
	fprintf(cgiOut, "<b>Vocab:</b><input type=\"text\" name=\"vocab\" value=\"%s\">\n", origq);
	sprintf(vocab,"/trec/z/hugh/");
	strcat(vocab,origq);
	fprintf(cgiOut, "<p>\n");
	fprintf(cgiOut, "<select name=\"query\">\n");
/*	fprintf(cgiOut, "Your query<input type=\"text\" name=\"query\">\n"); */
	

/*    if( argc >= 2 && strcmp(argv[1], "-s") == 0 )
    {
		silent = true;
		argc--, argv++;
		goto restart;
    }
*/    
    if(strlen(vocab) == 0)
    {
		fprintf(cgiOut, "<i>Usage: phrasesrch [-s] [-v voc]</i><br>");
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
    
#ifdef SOLARIS
    (void) times(&tms_was);
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_was);
#endif /* SOLARIS */

	seqlist = (long *) malloc(vocsize * sizeof(double));
	seqlen  = (int *) malloc(vocsize * sizeof(int));
	docwords = (int *) malloc(vocsize * sizeof(int));

	initgolhash();
    loadvoc(vocab);
	loadmap(mapfile);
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

#ifdef SOLARIS
    (void) times(&tms_was);
#else /* SOLARIS */
    (void) getrusage(RUSAGE_SELF, &ru_was);
#endif /* SOLARIS */

	qcnt=tmatch=0;
	ptr = query;
	match = 0;

	qlen = strlen(query);
	query[qlen] = '\0';
		
	if( qlen == 0 )
		goto skiplook;

	repeat = rpt - 1;	/* re-execute `rpt' many times */

doitagain:
	numwords = findwords(ptr);

	if( numwords == 0 )
	{
		if( !eval && !comb )
		fprintf(stderr, "<b>Can't proceed -- no query given</b><br>");
	}
	else
	{
		findranks(numwords, query);
		for(k=0;k<numwords;k++)
			free(words[k]);
		free(words);
		free(show);	
	}

	if( repeat > 0 )
	{
		repeat--;
		goto doitagain;
	}

skiplook:
	tmatch += match;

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

	fprintf(cgiOut, "<p>\n");
	fprintf(cgiOut, "<input type=\"submit\" name=\"submit1\" value=\"Submit Request\">\n");
	fprintf(cgiOut, "<input type=\"reset\" value=\"Reset Request\">\n");
	fprintf(cgiOut, "</form>\n");

    if( !eval && !comb )
    {
		fprintf(cgiOut,"<pre>#N\tng\tnumq\tblock\tcpu\tmatch\taccum  #vrank\n");
#if HASHED
		fprintf(cgiOut,"%d\t%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n</pre>",
			    GRAMLEN, ng, qcnt, bfac, 
			    milli, tmatch, numaccum);
#else /* HASHED */
		fprintf(cgiOut,"%d\t%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n</pre>",
			    GRAMLEN, ng, qcnt, bfac, 
			    milli, tmatch, vocsize);
#endif /* HASHED */
    }
    
    /* freemem(); */

	fprintf(cgiOut, "</BODY></HTML>\n");
	return 0;
}


void readparams(char *paramindex)
{
    FILE        *fp, *fopen();
    int		tmp;
 
    if( ( fp = fopen(paramindex, "r") ) == NULL )
    {
		fprintf(cgiOut, "Can't open %s for reading.\n", paramindex);
		exit(1);
    }
	
	/* Partial value */
	fread(&tmp, sizeof(int), 1, fp);
	if (tmp == true)
	{
		fprintf(cgiOut, "Cannot search a partially built file... reindex data.\n");
		exit(1);
	}	
	
	fread(&vocsize, sizeof(int), 1, fp);
	fread(&noofwords, sizeof(int), 1, fp);
    fread(&tmp, sizeof(int), 1, fp);
/*	fprintf(cgiOut, "Phrasesrch version        : %d\n\n\n", tmp); */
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
		fprintf(cgiOut, "Can't open database: %s for reading.\n", vocab);
		exit(1);
    }
}

void
loadmap(char *mapfile)
{
	FILE	*fp, *fopen();
	int		temp, i;
	long seqfileoffset = 0;
	
	char tempbuf[BUFLEN];
	
	if ((fp = fopen(mapfile, "r")) == NULL)
	{
		fprintf(cgiOut, "Can't open %s for reading.\n", mapfile);
		exit(1);
	}
	
    for( i=0 ; i<vocsize; i++)
	{
		 /* Set the sequence offset */
		 seqfileoffset += (long) vbyteread(fp);
		 seqlist[i] = seqfileoffset;	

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
		fprintf(cgiOut, "Can't open structure file: %s for reading.\n", indfile);
		exit(1);
    }

	sprintf(indfile, "%s.v", vocindex);
    if( ( vectors = fopen(indfile, "r") ) == NULL )
    {
		fprintf(cgiOut, "Can't open vector file: %s for reading.\n", indfile);
		exit(1);
    }

	/* i counts the word/nextword combinations (ie. structure file entries) */
    for( i=0 ;; i++ )
    {
		if (cool == FALSE)
		{
			if ((j = vbyteread(structure)) == -1)
			{
				/* Assume that the read has completed */
				break;
			}	

			if (j != 0)
			{
				fprintf(cgiOut, "\nExpecting a new word separator (0), got: %d\n", j);
				exit(1);
			}	
		} else
			cool = FALSE;

		k = vbyteread(structure);
		if (k < 0 || k > GRAMLEN)
		{
			fprintf(cgiOut, "\nWord number %d of length %d (!) (last word was: %s)\n", i, k, word);
			fread(buf, sizeof(char), k, structure);
			fprintf(cgiOut, "*%s*\n", buf);
			exit(1);
		}	

		j = vbyteread(structure);
		if (j < 0 || j > GRAMLEN)
		{
			fprintf(cgiOut, "\nFront coded word of length %d (!)\n", j);
			exit(1);
		}	

		if (fread(&word[k-j], sizeof(char), j, structure) < 1)
		{
			fprintf(cgiOut, "Read error on word itself --- structure\n");
			exit(1);
		}		

		word[k] = '\0';

#ifdef DEBUG2
		fprintf(cgiOut,"length: %d read: %d word: *%s*\n", k, j, &word[0]);
		fflush(NULL);
#endif		

#ifdef DEBUG
		fprintf(cgiOut,"Inserting: *%s* *%s*\n", word, nextword);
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
				fprintf(cgiOut, "\nNextword of length %d (!)\n", l);
				exit(1);
			}	

			/* Front code length of nextword */
			j = vbyteread(structure);
			if (j < 0 || j > GRAMLEN)
			{
				fprintf(cgiOut, "\nFront coded nextword of length %d (!)\n", j);
				exit(1);
			}	

			/* the nextword */
			if (fread(&nextword[l-j], sizeof(char), j, structure) < 1)
			{
				fprintf(cgiOut, "Read error on nextword itself --- structure\n");
				exit(1);
			}		

			nextword[l] = '\0';

#ifdef DEBUG2
			fprintf(cgiOut,"length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = vbyteread(structure)) == -1)
			{
				fprintf(cgiOut, "Read error on vector offset --- structure\n");
				exit(1);		
			}

			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(cgiOut, "Read error on number of docs --- structure\n");
				exit(1);		
			}
#ifdef DEBUG
			fprintf(cgiOut,"doc count: %d\n", l);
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
			fprintf(cgiOut, "Error seeking to %d in structure file\n", nextwordoffset);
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
				fprintf(cgiOut, "\nNextword of length %d (!)\n", l);
				exit(1);
			}	

			/* Front code length of nextword */
			j = vbyteread(structure);
			if (j < 0 || j > GRAMLEN)
			{
				fprintf(cgiOut, "\nFront coded nextword of length %d (!)\n", j);
				exit(1);
			}	

			/* the nextword */
			if (fread(&nextword[l-j], sizeof(char), j, structure) < 1)
			{
				fprintf(cgiOut, "Read error on nextword itself --- structure\n");
				exit(1);
			}		

			nextword[l] = '\0';

			nextwords[k] = (char *) malloc(sizeof(char)*l+1);
			strcpy(nextwords[k], nextword);

#ifdef DEBUG2
			fprintf(cgiOut,"length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = (long) vbyteread(structure)) == -1)
			{
				fprintf(cgiOut, "Read error on vector offset --- structure\n");
				exit(1);		
			}

			vecoffsets[k] = vecoffset + lastvecoffset;	
			lastvecoffset = vecoffsets[k];
#ifdef KNOCK
			fprintf(cgiOut,"%s %d \n", nextword, lastvecoffset);
#endif
			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(cgiOut, "Read error on number of docs --- structure\n");
				exit(1);		
			}

			nextworddoccount[k] = l;
			

#ifdef DEBUG
			fprintf(cgiOut,"doc count: %d\n", nextworddoccount[k]);
			fflush(NULL);
#endif			
		}
}

long
checknextword(long fileoffset, char *theword, int *nextworddoccount)
{
		int i,j,k,l,x;
		char nextword[GRAMLEN];
		long vecoffset = 0, lastvecoffset = 0;
		
		if (fseek(structure, fileoffset, SEEK_SET) == -1)
		{
			fprintf(cgiOut, "Error seeking to %d in structure file\n", fileoffset);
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
				fprintf(cgiOut, "\nNextword of length %d (!)\n", l);
				exit(1);
			}	

			/* Front code length of nextword */
			j = vbyteread(structure);
			if (j < 0 || j > GRAMLEN)
			{
				fprintf(cgiOut, "\nFront coded nextword of length %d (!)\n", j);
				exit(1);
			}	

			/* the nextword */
			if (fread(&nextword[l-j], sizeof(char), j, structure) < 1)
			{
				fprintf(cgiOut, "Read error on nextword itself --- structure\n");
				exit(1);
			}		

			nextword[l] = '\0';

#ifdef DEBUG2
			fprintf(cgiOut,"length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = vbyteread(structure)) == -1)
			{
				fprintf(cgiOut, "Read error on vector offset --- structure\n");
				exit(1);		
			}


			vecoffset += lastvecoffset;	
			lastvecoffset = vecoffset;

			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(cgiOut, "Read error on number of docs --- structure\n");
				exit(1);		
			}

			*nextworddoccount = l;

			x = strcmp(nextword, theword);

			if (x == 0)
				/* found theword in the nextword list */
				return(vecoffset);
				
			if (x > 0)
				/* We've gone past the nextword */
				return(-1);					

#ifdef DEBUG
			fprintf(cgiOut,"doc count: %d\n", nextworddoccount[k]);
			fflush(NULL);
#endif			
		}
		return(-1);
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

	words = (char **) malloc (sizeof(char*) * len);
	show  = (int *) malloc (sizeof(int) * len);

    if ((len = strlen(buf)) == 0)
    	return(0);

    num = 0; 
    top = len - 1;
    last = 0;

	/* Look for words */
	for(i=0; i<=len; i++)
	{
#ifdef DEBUG
		fprintf(cgiOut, "i: %d buf[i]: %c buflen: %d\n", i, buf[i], len);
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
			fprintf(cgiOut,"newword: %s\n", words[num]);
			fflush(NULL);
#endif
			num++;
		}
	}

	sprintf(origq, "\0");
	for(i=0;i<num;i++)
	{
		strcat(origq, words[i]);
		strcat(origq, " ");
	}

#ifdef DEBUG
	fprintf(cgiOut,"num: %d\n", num);
	fflush(NULL);
#endif
    return(num);
}

void
loadvector(BITVEC *vp, long fileoffset)
{

    if (fseek(vectors, fileoffset, SEEK_SET) == -1)
    {
        fprintf(cgiOut,"Error seeking in vector file at offset: %d\n", fileoffset);
        exit(1);
    }

    if( vbytereadvec(vp, vectors) < 0 )
    {
        fprintf(cgiOut, "Vectors file abnormally terminated at offset: %d.\n", fileoffset);
        exit(1);
    }   
}

int
addtolist(BITVEC *vp, int nwdoccount)
{
	int b_seqno, b_offset;
	int ret, l, count, offset, tmp, j;
	MATCH *lastnode, *thenode, *previousnode;
	static MATCH *newnode;
#ifdef DEBUGNODES
	MATCH *tempmatchnode;
#endif	
	int firsttime = FALSE;
	int matchingdocs = 0;
	int quit = FALSE;
	int addedword = FALSE;

	resetvec(vp);  

	/* Calculate b_seqno for the Golomb decompression */
	b_seqno = (int) (0.69 * ((double) vocsize / (double) nwdoccount)); 

	/* HEW bugfix */
	if (b_seqno < 1) b_seqno = 1;

	previousnode = thenode = lastnode = NULL;			

	/* Move through the list of relevant docs to the end */
	for(thenode = relevantdocstruct;thenode != NULL && thenode->next != NULL; thenode = thenode->next)
		;
	
	/* Store the lastnode in the list for appending (it can be NULL) */
	lastnode = thenode;

	/* for each document in the vector (ret == seqno) */
	for(ret=0, l=0; l<nwdoccount && quit == FALSE;  l++)
	{
		ret += getgolomb(vp, b_seqno);


		/* count == number of offsets */
		count = getgamma(vp);

		offset = -1;

		/* Calculate b_offset for Golomb decompression */
		b_offset = (int) (0.69 * ((double)docwords[ret] / (double) count));
			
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
			newnode->mark = TRUE;
			/* Are there no relevant documents? */
			if (relevantdocstruct == NULL)
				relevantdocstruct = newnode;
			else 	
				lastnode->next = newnode;	
			lastnode = newnode;	
			matchingdocs++;
#ifdef DEBUGNODES
			fprintf(cgiOut,"Inserted: %d %d\n", ret, offset);
#endif				
		}			
	}

#ifdef DEBUGNODES
	fprintf(cgiOut,"-------------\n");
	tempmatchnode = relevantdocstruct;
	while(tempmatchnode != NULL)
	{
		fprintf(cgiOut,"%d %d\n", tempmatchnode->docno, tempmatchnode->offset);
		tempmatchnode = tempmatchnode->next;
	}	
	fprintf(cgiOut,"matching docs: %d\n", matchingdocs);
#endif
	return(matchingdocs);
}


int
mergevectortolist(BITVEC *vp, int nwdoccount, int lastwordpos)
{
	int b_seqno, b_offset;
	int ret, l, count, offset, tmp, j;
	MATCH *lastnode, *thenode, *previousnode;
	static MATCH *newnode;
#ifdef DEBUGNODES
	MATCH *tempmatchnode;
#endif	
	int firsttime = FALSE;
	int matchingdocs = 0;
	int quit = FALSE;

	resetvec(vp);  

	/* Calculate b_seqno for the Golomb decompression */
	b_seqno = (int) (0.69 * ((double) vocsize / (double) nwdoccount)); 

	/* HEW bugfix */
	if (b_seqno < 1) b_seqno = 1;

	/* Are there some relevant docs (ie. this isn't the first ever insertion)? */
	if (relevantdocstruct != NULL)
		/* point thenode to the fron to the list */
		previousnode = thenode = relevantdocstruct;
	else
		/* point thenode to NULL */
		previousnode = thenode = NULL;			

	/* for each document in the vector (ret == seqno) */
	for(ret=0, l=0; l<nwdoccount && quit == FALSE;  l++)
	{
		ret += getgolomb(vp, b_seqno);

		/* Now move through the relevantdocstruct list until we find (or miss) this doc # */		
		/* HEW: optimisation: we can throw away non-matching nodes at this point */

		while(thenode != NULL && thenode->docno < ret)
		{
			/* Is it the first node in the list? */
			if (thenode == relevantdocstruct )
			{
				/* Make the second node in the list the first node in the list */
				/* Move the previous node as well... */
				if (thenode->next != NULL)
					relevantdocstruct = previousnode = thenode->next;
				else
					relevantdocstruct = previousnode = NULL;
#ifdef KNOCK
				fprintf(cgiOut,"a knocked off: %d, %d\n", thenode->docno, thenode->offset);
#endif
				free(thenode);

				if (relevantdocstruct != NULL)
					thenode = relevantdocstruct;
				else
					thenode = NULL;
				continue;					
			}	

			/* Point the previous node to "thenode"s next node (ie. bypass this node) */
			if (previousnode != NULL && thenode->next != NULL)
				previousnode->next = thenode->next;
						
			if (previousnode != thenode)
			{	/* Now get rid of thenode */	
#ifdef KNOCK
				fprintf(cgiOut,"b knocked off: %d, %d\n", thenode->docno, thenode->offset);
#endif
				if (previousnode->next == thenode)
					previousnode->next = NULL;
				free(thenode);
				thenode = NULL;

			} else
				previousnode->next = NULL;	

			/* Previousnode doesn't move (it's still the previous node) */
			/* But, there's a new "thenode"... (as long as one exists) */
			if (previousnode != NULL && previousnode->next != NULL)
				thenode = previousnode->next;
			else
				thenode = NULL;	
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
		b_offset = (int) (0.69 * ((double)docwords[ret] / (double) count));
			
		/* Get all the offsets for this gram in this sequence */
		for(j=0; j<count; j++)
		{
			/* Get the offset */
 	    	tmp = getgolomb(vp, b_offset);

			offset += tmp;
			previousnode = thenode;
			while (thenode != NULL && thenode->docno == ret && thenode->offset < (offset - lastwordpos))
			{
				/* Is it the first node in the list? */
 				if (thenode == relevantdocstruct )
				{
					/* Make the second node in the list the first node in the list */
					if (thenode->next != NULL)
						relevantdocstruct = previousnode = thenode->next;
		            else
                    	relevantdocstruct = previousnode = NULL;
                                    
#ifdef KNOCK
					fprintf(cgiOut,"c knocked off: %d, %d\n", thenode->docno, thenode->offset);
#endif
					free(thenode);

					if (relevantdocstruct != NULL)
						thenode = relevantdocstruct;
					else
						thenode = NULL;
					continue;					
				}	

				/* Point the previous node to "thenode"s next node (ie. bypass this node) */
				if (previousnode != NULL && thenode->next != NULL)
						previousnode->next = thenode->next;
						
				if (previousnode != thenode)
				{	/* Now get rid of thenode */	
#ifdef KNOCK
					fprintf(cgiOut,"d knocked off: %d, %d\n", thenode->docno, thenode->offset);
#endif
					if (previousnode->next == thenode)
						previousnode->next = NULL;
					free(thenode);					
				}	

				/* Previousnode doesn't move (it's still the previous node) */
				/* But, there's a new "thenode"... (as long as one exists) */
				if (previousnode != NULL && previousnode->next != NULL)
					thenode = previousnode->next;
				else
					thenode = NULL;	
			}

			if (thenode	== NULL)
			{
				quit = TRUE;
				break;
			}
					
			/* Is this a matching node? */

			if (thenode->docno == ret && thenode->offset == offset - lastwordpos)
			{
				matchingdocs++;	
				thenode->offset = offset;
				thenode->mark = TRUE;							
#ifdef KNOCK
				fprintf(cgiOut,"keeping: %d, %d\n", thenode->docno, thenode->offset);		 
#endif
				/* Now, move on to the next node */
				thenode = thenode->next;
			}	
		}			
	}

	return(matchingdocs);
}

int
findfollowingwordsinlist(BITVEC *vp, int nwdoccount, int lastwordpos)
{
	int b_seqno, b_offset;
	int ret, l, count, offset, tmp, j;
	MATCH *lastnode, *thenode, *previousnode;
	static MATCH *newnode;
#ifdef DEBUGNODES
	MATCH *tempmatchnode;
#endif	
	int firsttime = FALSE;
	int matchingdocs = 0;
	int quit = FALSE;

	resetvec(vp);  

	/* Calculate b_seqno for the Golomb decompression */
	b_seqno = (int) (0.69 * ((double) vocsize / (double) nwdoccount)); 

	/* HEW bugfix */
	if (b_seqno < 1) b_seqno = 1;

	/* Are there some relevant docs (ie. this isn't the first ever insertion)? */
	if (relevantdocstruct != NULL)
		thenode = relevantdocstruct;
	else
		return(0);
		
	/* for each document in the vector (ret == seqno) */
	for(ret=0, l=0; l<nwdoccount && quit == FALSE;  l++)
	{
		ret += getgolomb(vp, b_seqno);

		while(thenode != NULL && thenode->docno < ret)
			thenode = thenode->next;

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
		b_offset = (int) (0.69 * ((double)docwords[ret] / (double) count));
			
		/* Get all the offsets for this gram in this sequence */
		for(j=0; j<count; j++)
		{
			/* Get the offset */
 	    	tmp = getgolomb(vp, b_offset);

			offset += tmp;
			while (thenode != NULL && thenode->docno == ret && thenode->offset < (offset - lastwordpos))
				thenode = thenode->next;

			if (thenode	== NULL)
			{
				quit = TRUE;
				break;
			}
					
			/* Is this a matching node? */

			if (thenode->docno == ret && thenode->offset == offset - lastwordpos)
				return(1);
		}			
	}
	return(0);
}

void
prettyprint(int show, int matchingdocs, char **followingwords, int nextwords)
{
	MATCH *tmpnode;
	char buf[BUFLEN];
	int x,y;
		
	if (nextwords != -1)
		fprintf(cgiOut,"<p><b>Final result:</b> %d following words with %d matching occurrences.<br>", nextwords, matchingdocs);
	else
		fprintf(cgiOut,"<p><b>Final result:</b> %d matching occurrences (following word count not requested).<br>", matchingdocs);
	tmpnode = relevantdocstruct;

	if (show == SHOWDOCS || show == SHOWLISTS)
	{
		while(tmpnode != NULL)
		{
			if (tmpnode->mark == TRUE)   
			{

				switch(show)
				{
					 case SHOWDOCS:
						/* Find the document in the vocab */
						/* This is a hack, we should sort the document list first */
						fseek(voc, seqlist[(tmpnode->docno) - 1], SEEK_SET);

						/* Read in the document */
						fread(buf, sizeof(char), seqlen[(tmpnode->docno)], voc);

						buf[seqlen[(tmpnode->docno)]] = '\0';

						fprintf(cgiOut,"<br><i>(%d, %d)</i><br>%s<br>", tmpnode->docno, tmpnode->offset, buf);
						break;
					case SHOWLISTS:
						fprintf(cgiOut,"<br>(%d, %d)\n", tmpnode->docno, tmpnode->offset);					
						break;
				}		
			}
			tmpnode = tmpnode->next;			
		}
	}
	
	if (show == SHOWWORDS)
	{
		fprintf(cgiOut,"\n");
		for(x=0,y=0;x<nextwords-1;x++,y++)
		{
			fprintf(cgiOut,"<OPTION>%s %s +\n",origq, followingwords[x]);
/*			fprintf(cgiOut,"%s, ", followingwords[x]); 
			if (y==5)
			{	
				fprintf(cgiOut,"<br>");
				y=0;
			}
*/
		}	
		if (nextwords > 0)
			fprintf(cgiOut,"<OPTION>%s %s +\n</SELECT>",origq, followingwords[x]);
/*			fprintf(cgiOut,"%s.<p>", followingwords[nextwords-1]);			 */
		
	}
}

/* Find all phrases and process as directed */
int
findranks(int numwords, char *query) /* MAX */
{
	BITVEC	*vp, *tempvp; 				/* bitvectors */
    MNODE	*thenode;			/* for curr. word */
    int		i, j, k, ret, tempint;
    char	buf2[BUFLEN], *ptr;
    char	word[GRAMLEN];
    int		lim;				/* of words */
    int		qlen;
    int		curr = 0;			/* ptr to wds */
    float	maxwgt, minwgt;			/* max, min in heap */
    int		lendiff;
	char	**nextwordarray;	/* an array of possible nextwords for each word */
	char	**followingwords;	/* an array of actual words following for each word */
	long	*nextwordvectors; 	/* an array of vector offsets for each nextword for each word*/
	int		*nextworddoccount;		/* an array of counters for each nextword for each word */
	char	answers[BUFLEN];
	FILE 	*output = NULL;

	MATCH	*tempmatchnode;
	long	vectoroffset;
	int		nwdoccount;
	int		matchingdocs = 0;
	int		lastword; /* position in query of the last query term processed */	
	int		followingwordindex = 0; /* index into the followingwords array */

	int		quit;
	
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
	quit = FALSE;
	
	/* Special case for one word queries */
	if (numwords == 1)
	{
		thenode = hmfetch(words[0]);

		/* This word has no nextwords (may not be in vocab, or may not have nextwords) */
		if (thenode == NULL)
		{
			fprintf(cgiOut,"<p>\"%s\" has no nextwords.<br>", words[0]);
			/* No further processing is possible */
			return;
		}
	
		/* Initialise some structures to store the nextword info */
		/* OH:  thenode->docs is really not a reflection of the fact that thenode->docs
				is actually the NUMBER OF NEXTWORDS for "word" */
		/* Load the last vector(s) for the term t<i> */
		/* All the nextwords that follow this word */
		nextwordarray = (char**) malloc(sizeof(char*) * thenode->docs);
		nextwordvectors = (long*) malloc(sizeof(long) * thenode->docs);
		nextworddoccount = (int*) malloc(sizeof(int) * thenode->docs);
		vp = (BITVEC*) malloc(sizeof(BITVEC) * thenode->docs); 
	
		loadnextwords(thenode->nextwordoffset, nextwordarray, nextwordvectors, nextworddoccount);
	
		if (show[0] == SHOWDOCS)
			for(k=0;k<thenode->docs;k++)
			{
				loadvector(&vp[k], nextwordvectors[k]);
				matchingdocs += addtolist(&vp[k], nextworddoccount[k]);
			}		
		else	
			for(k=0;k<thenode->docs;k++)
				matchingdocs += nextworddoccount[k];
	
		/* Now print out the results as instructed */
		prettyprint(show[0], matchingdocs, nextwordarray, thenode->docs);
				
		/* and clean up for the next query */
		for(k=0;k<thenode->docs;k++)
		{
			free(nextwordarray[k]);
			if (show[0] == SHOWDOCS)
				freevec(&vp[k]);
		}
		free(nextwordarray);
		free(nextwordvectors);
		free(nextworddoccount);
		free(vp);
				
		while(relevantdocstruct != NULL)
		{
			tempmatchnode = relevantdocstruct->next;
			free(relevantdocstruct);
			relevantdocstruct = tempmatchnode;
		}					
	}
	else /* more than a one word query */
	{
    	for( lastword=j=i=0 ; i<numwords-1 ; i+=2 ) /* for each query term */
	    {
			strcpy(word, words[i]);
			thenode = hmfetch(word);

			fprintf(cgiOut,"Working on \"%s\" and \"%s\"<br>", word, words[i+1]);

			/* This word has no nextwords (may not be in vocab, or may not have nextwords) */
			if (thenode == NULL)
			{
				fprintf(cgiOut,"\"%s\" has no nextwords.<br>", word);
				/* If this isn't the first word of all, there may still be matching phrases */
				if (i != 0)
					prettyprint(show[i], matchingdocs, NULL, 0);
	
				/* No further processing is possible */
				break;
			}
	
/*			if (thenode->docs > 100000)
				continue;
*/	
			/* thenode must not be NULL to have got this far */
	
			/* So, there can only be one nextword */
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
				tempmatchnode = relevantdocstruct;
				while(tempmatchnode != NULL)
				{
					tempmatchnode->mark = FALSE;
					tempmatchnode = tempmatchnode->next;
				}	
	
				if (i > 0) 
					matchingdocs = mergevectortolist(tempvp, nwdoccount, i - lastword);
				else
					matchingdocs = addtolist(tempvp, nwdoccount);
						
				if (matchingdocs == 0)
				{
					fprintf(cgiOut,"<b>The query phrase does not occur in the collection.</b><br>");
					fprintf(cgiOut,"(adding the word \"%s\" reduced the matches from %d to 0)<br>", words[i+1], tempint);					
					freevec(tempvp);
					free(tempvp);	
					/* No further processing is possible */
					quit = TRUE;
					break;
				} else
					fprintf(cgiOut,"Added \"%s\". Matching collection occurrences: %d<br>", words[i+1], matchingdocs);	
				freevec(tempvp);
				free(tempvp);
			} else
			/* No, t<i+1> is NOT a nextword for t<i> */
			{
				fprintf(cgiOut,"The query phrase does not occur in the collection.<br>");
				fprintf(cgiOut,"(the word \"%s\" never occurs after \"%s\")<br>", words[i+1], words[i]);
	
				/* No further processing is possible */
				quit = TRUE;
				break;
			}	
			lastword = i;
			/* Is there an odd number of words? If so, don't allow the pair skip on the last pair */
			if (i == (numwords - 3)) i--;
			
	    } /* for each query term */

		if (quit == FALSE)
		{
			/* Record the offset difference between this current word and the last word processed */
			lastword = numwords - i + 1;

			/* Now, set the word to be processed to the last word in the query */
			i = numwords - 1;

			strcpy(word, words[i]);
			thenode = hmfetch(word);

			/* This word has no nextwords (may not be in vocab, or may not have nextwords) */
			if (thenode == NULL)
			{
				fprintf(cgiOut,"\"%s\" has no nextwords.<br>", word);
				/* This isn't the first word of all, so there may still be matching phrases */
				prettyprint(show[i], matchingdocs, NULL, 0);
	
				/* No further processing is possible */
				quit = TRUE;
			}
	
			/* We continue processing if there are nextwords for the last query term */
			if (quit == FALSE)
			{
				/* thenode must not be NULL to have got this far */
				
				/* This is the last word in the phrase... resolve the query */
				/* This may result in more than one nextword */
				/* Initialise some structures to store the nextword info */
				/* OH:  thenode->docs is really not a reflection of the fact that thenode->docs
					is actually the NUMBER OF NEXTWORDS for "word" */
				/* Load the last vector(s) for the term t<i> */
				/* All the nextwords that follow this word (as in, not necessarily in the phrase */
				nextwordarray = (char**) malloc(sizeof(char*) * thenode->docs);
				/* The nextwords that actually follow this word (as in, in the phrase) */
				followingwords = (char**) malloc(sizeof(char*) * thenode->docs);
				nextwordvectors = (long*) malloc(sizeof(long) * thenode->docs);
				nextworddoccount = (int*) malloc(sizeof(int) * thenode->docs);
				vp = (BITVEC*) malloc(sizeof(BITVEC) * thenode->docs); 
	
				loadnextwords(thenode->nextwordoffset, nextwordarray, nextwordvectors, nextworddoccount);
	
				if (show[i] == SHOWWORDS)
					for(k=0;k<thenode->docs;k++)
					{
						loadvector(&vp[k], nextwordvectors[k]);

						if (findfollowingwordsinlist(&vp[k], nextworddoccount[k], lastword) == TRUE)
						{
							followingwords[followingwordindex] = (char *) malloc(sizeof(char)*strlen(nextwordarray[k])+1);
							strcpy(followingwords[followingwordindex++], nextwordarray[k]);						
						}
					}		
	
				/* Don't alter the matchingdocs count, but admit we don't know how many followingwords */
				if (show[i] != SHOWWORDS)
					followingwordindex = -1;
	
#ifdef DEBUGNODES
				fprintf(cgiOut,"final list<br>");
				tempmatchnode = relevantdocstruct;
				while(tempmatchnode != NULL)
				{
					fprintf(cgiOut,"%d %d<br>", tempmatchnode->docno, tempmatchnode->offset);
					tempmatchnode = tempmatchnode->next;
				}	
#endif

				/* Now print out the results as instructed */
				prettyprint(show[i], matchingdocs, followingwords, followingwordindex);
					
				/* and clean up for the next query */
				for(k=0;k<thenode->docs;k++)
				{
					free(nextwordarray[k]);
					if (show[i] == SHOWWORDS)
						freevec(&vp[k]);
				}
				free(nextwordarray);
				free(nextwordvectors);
				free(nextworddoccount);
				free(vp);
			} /* if (quit == FALSE) #2*/	
		} /* if (quit == false) #1 */

		while(relevantdocstruct != NULL)
		{
			tempmatchnode = relevantdocstruct->next;
			free(relevantdocstruct);
			relevantdocstruct = tempmatchnode;
		}					
	} /* One word query ? */	    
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



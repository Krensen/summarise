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
#include	"rudp.h"
#define NOSOCKETS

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

/* Stuff for sockets */
int			sockfd, clilen;
struct sockaddr_in	cli_addr;


static void readparams(char *);
static void loadvoc(char *);
static int loadindex(char *);
static void loadvector(BITVEC *, long);
static void loadmap(char *);
static int cmpvec(BITVEC **,BITVEC **);		/* for sort */
static int cmpmatch(int *,int *);	/* for sort */
static void prettyprintdocs(BITVEC*, int, char*);
static void prettyprint(int, int, char **, int, int, char *);
static void outhtml(char *);
static void outmsg(char*, char *);
static void connectsocket(int *);
static int waitfor(char *, char *, int, int);

int main()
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
    char	*ptr, buf2[BUFLEN], buf3[BUFLEN];
	char 	tmpbuf[BUFLEN];

    char	vocab[FILEBUF], *indsuf = INDSUF, vocindex[BUFLEN];
    double	milli;
	char	mapfile[FILEBUF];
#ifdef SOLARIS
    struct tms	tms_was, tms_now;
#else /* SOLARIS */
    struct rusage ru_was, ru_now;
#endif /* SOLARIS */

	/* Stuff for sockets */
	int x;
	char			*s;

	int			n;

	/*
	 * Open a UDP socket (an Internet datagram socket).
	 */

	connectsocket(&sockfd);

	waitfor("vocab", vocab,  sockfd, TRUE);
  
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

	waitfor("query", buf2,  sockfd, TRUE);
	waitfor("textquery", buf,  sockfd, FALSE);	
	waitfor("shortquery", buf3,  sockfd, FALSE);	

	/* Has the user entered a new query? If not, use the textquery instead */
	if (buf3[1] != '+' && buf3[1] != '=')
		strcpy(buf, buf2);

	/* Has the user entered a new query? If not, use the textquery instead */
	if (buf2[1] != '+' && buf2[1] != '=')
		strcpy(buf, buf2);

    for( tmatch=qcnt=0 ; ; qcnt++ )
    {
		sprintf(buf2, "Searching: %s<br>\n", vocab);
		outhtml(buf2);
		sprintf(buf2, "Your phrase: %s<br>\n", buf);
		outhtml(buf2);		
		
		match = 0;

		strcpy(origq, buf);
		qlen = strlen(origq);

		if( qlen == 0 )
		    goto skiplook;

		repeat = rpt - 1;	/* re-execute `rpt' many times */

		numwords = findwords(buf);

		if( numwords == 0 )
		{
		    if( !eval && !comb )
			sprintf(tmpbuf, "Can't proceed -- no words given<br>");
			outhtml(tmpbuf);
		}
		else
		{
			findranks(numwords, origq);
		    if( repeat == 0 && eval )
				printf("%s", origq);
			for(k=0;k<numwords;k++)
				free(words[k]);
			free(words);
			free(show);	
		}

skiplook:

		/* Signal that we've finished */
		sprintf(tmpbuf, "xxx\n");
		outmsg("halt", tmpbuf);

		/* Ok, get ready for the next query */
		tmatch += match;

		buf[0] = origq[0] = '\0';

		waitfor("query", buf2,  sockfd, TRUE);
		waitfor("textquery", buf,  sockfd, FALSE);	
		waitfor("shortquery", buf3,  sockfd, FALSE);	


		fprintf(stderr, "%s*%s*%s\n", buf2,buf,buf3);

		/* Has the user entered a new query? If not, use the textquery instead */
		if (buf3[0] != '\0' && buf3[1] != '+' && buf3[1] != '=')
			strcpy(buf, buf2);

		/* Has the user entered a new query? If not, use the textquery instead */
		if (buf2[0] != '\0' && buf2[1] != '+' && buf2[1] != '=')
			strcpy(buf, buf2);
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
		fprintf(stderr,"<pre>#N\tng\tnumq\tblock\tcpu\tmatch\taccum  #vrank\n");
#if HASHED
		fprintf(stderr,"%d\t%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n</pre>",
			    GRAMLEN, ng, qcnt, bfac, 
			    milli, tmatch, numaccum);
#else /* HASHED */
		fprintf(stderr,"%d\t%d\t%d\t%d\t%1.3f\t%d\t%d  #vrank\n</pre>",
			    GRAMLEN, ng, qcnt, bfac, 
			    milli, tmatch, vocsize);
#endif /* HASHED */
    }
    
    /* freemem(); */
	return 0;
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
	fprintf(stderr, "Phrasesrch version        : %d\n\n\n", tmp);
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
loadmap(char *mapfile)
{
	FILE	*fp, *fopen();
	int		temp, i;
	long seqfileoffset = 0;
	
	char tempbuf[BUFLEN];
	
	if ((fp = fopen(mapfile, "r")) == NULL)
	{
		fprintf(stderr, "Can't open %s for reading.\n", mapfile);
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
		fprintf(stderr, "Can't open structure file: %s for reading.\n", indfile);
		exit(1);
    }

	sprintf(indfile, "%s.v", vocindex);
    if( ( vectors = fopen(indfile, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open vector file: %s for reading.\n", indfile);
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
		fprintf(stderr,"length: %d read: %d word: *%s*\n", k, j, &word[0]);
		fflush(NULL);
#endif		

#ifdef DEBUG
		fprintf(stderr,"Inserting: *%s* *%s*\n", word, nextword);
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
			fprintf(stderr,"length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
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
			fprintf(stderr,"doc count: %d\n", l);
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

			nextwords[k] = (char *) malloc(sizeof(char)*l+1);
			strcpy(nextwords[k], nextword);

#ifdef DEBUG2
			fprintf(stderr,"length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
			fflush(NULL);
#endif		

			/* vector offset */
			if ((vecoffset = (long) vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on vector offset --- structure\n");
				exit(1);		
			}

			vecoffsets[k] = vecoffset + lastvecoffset;	
			lastvecoffset = vecoffsets[k];
#ifdef KNOCK
			fprintf(stderr,"%s %d \n", nextword, lastvecoffset);
#endif
			if ((l = vbyteread(structure)) == -1)
			{
				fprintf(stderr, "Read error on number of docs --- structure\n");
				exit(1);		
			}

			nextworddoccount[k] = l;
			

#ifdef DEBUG
			fprintf(stderr,"doc count: %d\n", nextworddoccount[k]);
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
			fprintf(stderr, "Error seeking to %d in structure file\n", fileoffset);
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
			fprintf(stderr,"length: %d read: %d word: *%s*\n", l, j, &nextword[0]);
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

			x = strcmp(nextword, theword);

			if (x == 0)
				/* found theword in the nextword list */
				return(vecoffset);
				
			if (x > 0)
				/* We've gone past the nextword */
				return(-1);					

#ifdef DEBUG
			fprintf(stderr,"doc count: %d\n", nextworddoccount[k]);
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

/*	sprintf(origq, "\0");
	for(i=0;i<num;i++)
	{
		strcat(origq, words[i]);
		strcat(origq, " ");
	}
*/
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
        fprintf(stderr,"Error seeking in vector file at offset: %d\n", fileoffset);
        exit(1);
    }

    if( vbytereadvec(vp, vectors) < 0 )
    {
        fprintf(stderr, "Vectors file abnormally terminated at offset: %d.\n", fileoffset);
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
			fprintf(stderr,"Inserted: %d %d\n", ret, offset);
#endif				
		}			
	}

#ifdef DEBUGNODES
	fprintf(stderr,"-------------\n");
	tempmatchnode = relevantdocstruct;
	while(tempmatchnode != NULL)
	{
		fprintf(stderr,"%d %d\n", tempmatchnode->docno, tempmatchnode->offset);
		tempmatchnode = tempmatchnode->next;
	}	
	fprintf(stderr,"matching docs: %d\n", matchingdocs);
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
				fprintf(stderr,"a knocked off: %d, %d\n", thenode->docno, thenode->offset);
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
				fprintf(stderr,"b knocked off: %d, %d\n", thenode->docno, thenode->offset);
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
					fprintf(stderr,"c knocked off: %d, %d\n", thenode->docno, thenode->offset);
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
					fprintf(stderr,"d knocked off: %d, %d\n", thenode->docno, thenode->offset);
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
				fprintf(stderr,"keeping: %d, %d\n", thenode->docno, thenode->offset);		 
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
prettyprint(int show, int matchingdocs, char **followingwords, int nextwords, int querywordcount, char *query)
{
	MATCH *tmpnode;
	char buf[BUFLEN], tmpbuf[BUFLEN], tmpbuf2[BUFLEN];
	int x,y;
	char querywords[BUFLEN];
		
	if (nextwords != -1)
		sprintf(tmpbuf,"<p><b>Final result:</b> %d following words with %d matching occurrences.<br>\n", nextwords, matchingdocs);
	else
		sprintf(tmpbuf,"<p><b>Final result:</b> %d matching occurrences (following word count not requested).<br>\n", matchingdocs);

	outhtml(tmpbuf);
	tmpnode = relevantdocstruct;

	/* Build up the query, without any operators */
	querywords[0] = '\0';
	for(x=0;x<querywordcount;x++)
	{
		strcat(querywords, words[x]);
		strcat(querywords, " ");
	}	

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

						sprintf(tmpbuf,"\n<br><i>(%d, %d)</i><br>%s\n", tmpnode->docno, tmpnode->offset, buf);
						outhtml(tmpbuf);
						break;
					case SHOWLISTS:
						sprintf(tmpbuf,"\n(%d, %d)<br>\n", tmpnode->docno, tmpnode->offset);					
						outhtml(tmpbuf);
						break;
				}		
			}
			tmpnode = tmpnode->next;			
		}
	}
	
	if (show == SHOWWORDS)
	{
		sprintf(tmpbuf, "<form method=\"POST\" action=\"phrasecli\">\n"); outhtml(tmpbuf);
		sprintf(tmpbuf, "Current query:\n"); outhtml(tmpbuf);
		sprintf(tmpbuf, "<input type=\"text\" name=\"textquery\" value=\"%s\">\n", querywords); outhtml(tmpbuf);
		
		/* Offer all shortened queries if there is more than one word in the query */
		if (querywordcount > 1)
		{
			sprintf(tmpbuf, "<hr size=4>\n"); outhtml(tmpbuf);		
			sprintf(tmpbuf,"<br>\n"); outhtml(tmpbuf);
			sprintf(tmpbuf, "Shortened query:<br>\n"); outhtml(tmpbuf);		
			sprintf(tmpbuf, "<select name=\"shortquery\">\n"); outhtml(tmpbuf);		
			sprintf(tmpbuf, "<OPTION value=\"\" DEFAULT>(none)\n"); outhtml(tmpbuf);
			for(x=0;x<querywordcount;x++)
			{
				sprintf(tmpbuf2, "\0");			
				sprintf(tmpbuf, "<OPTION value=\"");
				for(y=0;y<x;y++)
				{
					strcat(tmpbuf, words[y]);
					strcat(tmpbuf2, words[y]);
					strcat(tmpbuf,  " ");
					strcat(tmpbuf2,  " ");					
				}
				strcat(tmpbuf, "\">");
				strcat(tmpbuf, tmpbuf2);
				strcat(tmpbuf, "\n");
				outhtml(tmpbuf);
			}	
			sprintf(tmpbuf,"</SELECT>\n"); outhtml(tmpbuf);
		} else
		{
			sprintf(tmpbuf, "<input type=\"hidden\" name=\"shortquery\" value=\"\">\n"); outhtml(tmpbuf);
		}	

		/* Offer all the nextwords if there are any */
		if (nextwords > 0)
		{
			sprintf(tmpbuf, "<hr size=4>\n"); outhtml(tmpbuf);		
			sprintf(tmpbuf, "<br>Add the following word to the query:<br>\n"); outhtml(tmpbuf);
			sprintf(tmpbuf, "<select name=\"query\">\n"); outhtml(tmpbuf);		
			sprintf(tmpbuf, "<OPTION value=\"\" DEFAULT>(none)\n"); outhtml(tmpbuf);
			for(x=0,y=0;x<nextwords-1;x++,y++)
			{
				sprintf(tmpbuf,"<OPTION value=\"%s%s \">%s \n", querywords, followingwords[x], followingwords[x]);
				outhtml(tmpbuf);
			}	
			if (nextwords > 0)
			{
				sprintf(tmpbuf,"<OPTION value=\"%s%s \">%s</SELECT>\n", querywords, followingwords[x], followingwords[x]);
				outhtml(tmpbuf);
			}	
		}

		/* Offer different evaluation options */		

		sprintf(tmpbuf, "<hr size=4>\n"); 
		outhtml(tmpbuf);				
		sprintf(tmpbuf, "<br><b>Search type: </b>\n"); 
		outhtml(tmpbuf);
		sprintf(tmpbuf, "<br><input type=\"radio\" name=\"searchtype\" value=\"+\" checked>Nextwords\n");
		outhtml(tmpbuf);
		sprintf(tmpbuf, "<input type=\"radio\" name=\"searchtype\" value=\"=\">Documents\n");
		outhtml(tmpbuf);		
		sprintf(tmpbuf, "<input type=\"radio\" name=\"searchtype\" value=\"\">None\n");
		outhtml(tmpbuf);

		sprintf(tmpbuf, "<p>\n");
		outhtml(tmpbuf);
		sprintf(tmpbuf, "<input type=\"submit\" name=\"submit1\" value=\"Submit Request\">\n");
		outhtml(tmpbuf);
		sprintf(tmpbuf, "<input type=\"reset\" value=\"Reset Request\">\n");
		outhtml(tmpbuf);
		sprintf(tmpbuf, "</form>\n");
		outhtml(tmpbuf);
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

	char	tmpbuf[BUFLEN];
	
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
			sprintf(tmpbuf,"<p>\"%s\" has no nextwords.\n", words[0]);
			outhtml(tmpbuf);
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
		prettyprint(show[0], matchingdocs, nextwordarray, thenode->docs, numwords, query);
				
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

/*			fprintf(stderr,"Working on \"%s\" and \"%s\"\n", word, words[i+1]); */

			/* This word has no nextwords (may not be in vocab, or may not have nextwords) */
			if (thenode == NULL)
			{
				sprintf(tmpbuf,"\"%s\" has no nextwords.<br>\n", word);
				outhtml(tmpbuf);
				/* If this isn't the first word of all, there may still be matching phrases */
				if (i != 0)
					prettyprint(show[i], matchingdocs, NULL, 0, numwords, query);
	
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
					sprintf(tmpbuf,"<b>The query phrase does not occur in the collection.</b><br>\n");
					outhtml(tmpbuf);
					sprintf(tmpbuf,"(adding the word \"%s\" reduced the matches from %d to 0)<br>\n", words[i+1], tempint);					
					outhtml(tmpbuf);
					freevec(tempvp);
					free(tempvp);	
					/* No further processing is possible */
					quit = TRUE;
					break;
				} else
				{
					sprintf(tmpbuf,"Added \"%s\". Matching collection occurrences: %d<br>\n", words[i+1], matchingdocs);	
					outhtml(tmpbuf);
				}
				freevec(tempvp);
				free(tempvp);
			} else
			/* No, t<i+1> is NOT a nextword for t<i> */
			{
				sprintf(tmpbuf,"The query phrase does not occur in the collection.<br>\n");
				outhtml(tmpbuf);
				sprintf(tmpbuf,"(the word \"%s\" never occurs after \"%s\")<br>\n", words[i+1], words[i]);
				outhtml(tmpbuf);
	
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
				sprintf(tmpbuf,"\"%s\" has no nextwords.<br>\n", word);
				outhtml(tmpbuf);
				/* This isn't the first word of all, so there may still be matching phrases */
				prettyprint(show[i], matchingdocs, NULL, 0, numwords, query);
	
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
				fprintf(stderr,"final list\n");
				tempmatchnode = relevantdocstruct;
				while(tempmatchnode != NULL)
				{
					fprintf(stderr,"%d %d\n", tempmatchnode->docno, tempmatchnode->offset);
					tempmatchnode = tempmatchnode->next;
				}	
#endif

				/* Now print out the results as instructed */
				prettyprint(show[i], matchingdocs, followingwords, followingwordindex, numwords, query);
					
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

void
outhtml(char *string)
{
	int i, clilen;
	char buf[BUFLEN];

	strcpy(buf, "html\0");
	strcat(buf, string);
	i = strlen(buf);
	buf[i] = '\0';
	
#ifndef NOSOCKETS
	clilen = sizeof(cli_addr);
	sendto(sockfd, buf, i, 0, (struct sockaddr *) &cli_addr, clilen);
#else
	outmsg("html", string);
#endif	
}

void
outmsg(char *tag, char *string)
{
	int i, clilen;
	char buf[BUFLEN];

#ifndef NOSOCKETS
	sprintf(buf, "%s%s\0", tag, string);
	clilen = sizeof(cli_addr);
	i = strlen(buf);
	buf[i] = '\0';
	sendto(sockfd, buf, i, 0, (struct sockaddr *) &cli_addr, clilen);
#else
	sprintf(buf, "%s%s\0", tag, string);
	i = strlen(buf);
	buf[i] = '\0';
	printf("%s", buf); 
#endif		
}

void
connectsocket(int *sockfd)
{
#ifndef NOSOCKETS
	struct sockaddr_in	serv_addr;
	
	if ( ((*sockfd) = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
		fprintf(stderr, "Can't open datagram socket");

	/*
	 * Find out what port we should be listening on, then bind
	 * our local address so that the client can send to us.
	 */

	bzero((char *) &serv_addr, sizeof(serv_addr));
	serv_addr.sin_family      = AF_INET;
	serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	serv_addr.sin_port        = htons(50000);

	if (bind((*sockfd), (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0)
		fprintf(stderr, "Can't bind local address on port 50000");
#else
	outmsg("note", "SOCKETS not being used\n");
#endif	
}

int
waitfor(char *tag, char *var, int sockfd, int forever)
{
	int clilen, n;
	char buf[FILEBUF];
	int die = FALSE;

	buf[0] = var[0] = '\0';
	clilen = sizeof(cli_addr);

	printf("(waiting for TAG: %s)\n", tag);

	while (strncmp(buf, tag, strlen(tag)) != 0 && die == FALSE)
	{	
#ifndef NOSOCKETS
		n = recvfrom(sockfd, &buf[0], FILEBUF, 0,
			(struct sockaddr *) &cli_addr, &clilen);
#else
		gets(&buf[0]);
		n = strlen(buf);
#endif		
		if (n < 0)
		{
			fprintf(stderr, "recvfrom error");
			exit(1);
		}
		buf[n] = '\0';

		if (strncmp(buf, tag, strlen(tag)) != 0)
		{
			fprintf(stderr, "Error: can't find %s (got %s) ", tag, buf);
			if (forever == TRUE)
				fprintf(stderr, "trying again\n");
			else
			{
				fprintf(stderr, "giving up...\n");	
				die = TRUE;
			}	
		}	
	}		

	/* Copy the data, without the tag */
	if (die == FALSE)
	{
		strcpy(var, &buf[strlen(tag)]);
		var[n-strlen(tag)] = '\0';
	} else
		sprintf(var, "\0");
	
	return(TRUE);
}

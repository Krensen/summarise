#include "def.h"
#include "seqtree.h"
#include "globals.h"
#define  DISPLAY	1000
/* #define  DEBUG     */
/* #define DEBUGMAP */
static void loadmap(char *, int *, int *);

int howbig = 0;
int seqlen[MAXVOC];					/* The list of document lengths */
int docwords[MAXVOC];				/* The list of document word counts */

static char punctuation[34] = " .,<>/?;:'\"[]{}~`!@#$%^&*()-_=+|\0";
static char midwordpunctuation[4] = "'-_+";
static char endwordpunctuation[14] = " .?!;:()[]{},\"";
static char endsentencepunctuation[3] = ".?!";

void
getaword(char *buf, char *word, int *index, int buflen)
{
		int k,j;
		
		k = *index;

		/* If it's an ewnd of sentence char, abort without recording a word */
		if (strchr(endsentencepunctuation, buf[k]) != NULL)
		{
			word[0] = '\0';
			(*index)++;
			return;
		}

		for(j=0; k < buflen && j < GRAMLEN - 1; k++)
		{				
				if (strchr(endwordpunctuation, buf[k]) != NULL)
					break;
				if (strchr(midwordpunctuation, buf[k]) == NULL)
					word[j++] = buf[k];
		}

		while(strchr(endsentencepunctuation, buf[k]) == NULL && 
		(buf[k] < 65 || (buf[k] > 90 && buf[k] < 97) || buf[k]  > 122)  && k < buflen)
				k++;

		word[j] = '\0';

#ifdef DEBUG
		printf("*%d %d %s %s *\n", j, k, word, buf);
#endif		
		*index = k;
}

/* returns the number of words in the index and the number of documents */
SIZER 
*makeindex(char *vocab, char *stopfile, int stopsize, char *indsuf, char *finalindex, 
		   SIZER *stats, int high[PYRAMID_SIZE], int partial, int gramlen)
{
	char 	buf2[BUFLEN],								/* Working buffer for vocab strings  	*/
			word[BUFLEN],								/* Working buffer for a word		 	*/
			nextword[BUFLEN],							/* Working buffer for next word		 	*/
			wordpair[BUFLEN];			
	char	*fgets();		
	char	*ptr;										/* Pointer into buf2				 	*/
	int		i, j, k, l, x, y;
    int		base;										/* posn of start of current word 		*/	
	ONODE	*thenode;									/* Node for a tree insertion of gram 	*/
    int		len;										/* length of cur. word, inc. ^, $    	*/
    int		noofgrams, 									/* Count of grams in current string  	*/
    		found;						
    int 	indfile = 0;								/* Count of the number of temp files    */
    FILE	*fp,										/* For the vocab file					*/
			*stopfp,									/* For the stopfile						*/
    		*fopen();
	OFFSETREC		*tmpoff1;							/* Working vars for offset records		*/

	char	vocindex[FILEBUF];
	char	tempbuf[FILEBUF];
	char	mapfile[FILEBUF];
	int		display = 0;
	int		since_merge = 0;
	int		abort = false;
	int		startofnext;								/* Byte offset of current nextword - NOT USED */
	int		wordnumber;									/* Word number of current nextword */
	
	inittree();
	sinittree();

	/* Set up the map file name */
	sprintf(mapfile, "%s.%s.m", vocab, indsuf);
	
	/* Now load the mapfile to get the document lengths in */
	loadmap(mapfile, seqlen, docwords);

	/* Set up the next temp file that's required --- will always be base level */
	sprintf(vocindex, "%s.0.%d.%s", vocab, high[0], indsuf);
	
	sprintf(tempbuf, "%s", vocab);
    if( ( fp = fopen(tempbuf, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open data file: %s\n", tempbuf);
		exit(1);
    }

	/* Now seek to where we're up to */
	fseek(fp, stats->offset, SEEK_SET);

	/* Main processing loop that scans through all grams in the vocab */
    for( base=0, i=stats->upto ; 
    	abort == false && i<MAXVOC && (len = documentread(buf2, fp, seqlen[i])) != -1; 
        i++ )
    {
		if (display == DISPLAY)
		{
			printf("Marker: %i\n", i);
			display = 0;
		}					

		if (len == 0)
		{
			printf("Marker: %i is zero length\n", i);
			continue;
		}		

		display++;
		since_merge++;

#ifdef DEBUG
    	printf("Up to string: %i And memory is %d bytes\n", i, howbig / 8);
		printf("String is len %d and is *%s*\n", len, buf2);
		fflush(NULL);
#endif

		noofgrams = -1;
		
		sfreetree();
			
		sinittree();

		/* This is the first word in this document */
		wordnumber = k = 0;
		
		/* Move to first WORD in the indexable document and ignore non-alpha */
		for(k=0; (buf2[k] < 65 || (buf2[k] > 90 && buf2[k] < 97) || buf2[k]  > 122)  && k < len; k++)
			;

		getaword(&buf2[0], &word[0], &k, len);

		if (strlen(word) == 0) continue;

#ifdef DEBUG
		printf("word: *%s*\n", word);
		fflush(NULL);
#endif		

		for(; k < len;)
		{
			startofnext = k;

			getaword(&buf2[0], &nextword[0], &k, len);

			if (strlen(nextword) == 0)
				word[0] = '\0';
			
			if (strlen(word) > 0)
			{
				wordnumber++;

				thenode = stinsert(word, nextword); 
#ifdef DEBUG
				printf("thenode word: *%s* nextword: *%s*\n", thenode->gram, thenode->nextword);
				fflush(NULL);
#endif		
				/* Record the offset of the next word in the next available posn and the word */
				tmpoff1 = (OFFSETREC *) malloc(sizeof(OFFSETREC));
				tmpoff1->next = NULL;
				tmpoff1->offset = wordnumber;		
				
				/* Is this the first ever offset? - Bit ugly, but it'll do the job */
				if (thenode->endoff == NULL && thenode->headoff == NULL)
				    thenode->endoff = thenode->headoff = tmpoff1;
				else
				{	
#ifdef DEBUG
					printf("there's another of these pairs\n");
					fflush(NULL);
#endif		
					thenode->endoff->next = tmpoff1;
					thenode->endoff = tmpoff1;
				}    

				/* Record the number of grams like this */
				thenode->count++;
			
				/* Copy nextword into word */
				strcpy(word, nextword);
#ifdef DEBUG
				printf("word: *%s*\n", word);
				fflush(NULL);
#endif		
			} else
			{
				strcpy(word, nextword);
				continue;
			}	

		} /* for (nextword loop) */

		howbig += spitouttree(i, len);

		/* Have we used enough memory already? */
		/* If so, write out a tree */
		if (howbig > MAXSIZE || since_merge > MAXCOUNT)
		{
			printf("Merger: %d at size: %d\n", i, howbig);
			cleanuptree();
			dumptree(vocindex);
			freetree();
			inittree();

			/* Increment the bottom level counter */
			high[0]++;		    		    	

		    for (k=0;k<PYRAMID_SIZE;k++)
			    if (high[k] >= PYRAMID_WIDTH)
				{
					/* The pyramid is too wide at the base, merge into next level */
					domerge(PARTIAL, k, PYRAMID_WIDTH, k+1, high[k+1],
					        finalindex, indsuf, i, vocab);	
					/* Reset the level again */
					high[k] = 0;
	
					/* And increment the higher level... */
					high[k+1]++;	
				}
				
			/* Have we overloaded the pyramid? */
			if (high[PYRAMID_SIZE-1] == PYRAMID_WIDTH)
			{
				fprintf(stderr, "Merge pyramid size exceeded, increase temp file size.\n");
				exit(1);
			}	

		    howbig = since_merge = 0;
		    
		    if (partial == true)
		    	abort = true;

		    sprintf(vocindex, "%s.0.%d.%s", vocab, high[0], indsuf);

		}
    	base += ( GRAMLEN > 1 ) ? len : len + 1;
    }
    
    if( i >= MAXVOC )
    {
		fprintf(stderr, "Vocabulary too big.\n");
		exit(1);
    }
	

	if (partial == true && abort == true)
	{
		stats->upto = i;
		stats->offset = ftell(fp);
		stats->finished = false;
	} else
	{	
		/* Write out the final temp file */
		cleanuptree();
		dumptree(vocindex);
		freetree();
		/* HEW: a bug fix on leaving tempfiles around */
		high[0]++;

		/* Now we need to merge all the temp files together */
		stats->ng = mergeindex(finalindex, indsuf, high, i, vocab);
		stats->finished = true;
	}
	
	stats->vocsize = i;
	stats->base = base;

    fclose(fp);
    
	if (stopsize != 0)
		fclose(stopfp);

	return(stats);
}

void
loadmap(char *mapfile, int *seqlist, int *docwords)
{
	FILE	*fp, *fopen();
	int		temp, i;
	
	char tempbuf[BUFLEN];
	
	if ((fp = fopen(mapfile, "r")) == NULL)
	{
		fprintf(stderr, "Can't open %s for reading.\n", mapfile);
		exit(1);
	}
	
    for( i=0 ;; i++)
	{
		 if (vbyteread(fp) == -1) break;

		 /* now, read the sequence length */
		 seqlen[i] = vbyteread(fp);
		 
		 docwords[i] = vbyteread(fp);
#ifdef DEBUGMAP
		 printf("%d: %d, %d\n", i, seqlen[i], docwords[i]);
#endif
	}
    fclose(fp);
}

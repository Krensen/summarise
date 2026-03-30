/* HEW 08/12/95 */

/* Hash frametable for maintaining frames */
/* See framehash.h for a description of the structures */

#include "def.h"
#include "framehash.h"
#include "matrix.h"
#include <sys/types.h>
#include <unistd.h>
/* #define FRAMEDEBUG     */
/* #define DONT_BUILD_SEGMENTS */
/* #define HEAPDEBUG  */
/* #define NOTHINGFANCY */

#define framehash(i, j) (abs(((i % FRAMETABLESIZE) + j) % FRAMETABLESIZE))
#define WINDOWSIZE 10

/* static int framehash(int,int); */
static void freeframeoffsets(FRAMEOFFSETNODE *);
static void freeframenodes(FRAMENODE *);

static FRAMENODE  **frametable;
static int frametablesize=0;

static FRAMENODE *newframenode();
static FRAMEOFFSETNODE *newframeoffsetnode();

extern int matrix[AMINOCOUNT][AMINOCOUNT];
extern int *heap;
extern MATCHWORD *wds;
extern int framecount;

int nextfreeframenode = 0;
int nextfreeframeoffsetnode = 0;

FRAMENODE freeframelist[MAXFREEFRAMES];
FRAMEOFFSETNODE freeframeoffsetlist[MAXFREEOFFSETFRAMES];

/* Initialise the hash frametable for the normal case*/
void
initframehash(int tabsize)
{
    int		i;

    frametablesize = tabsize;
    frametable = (FRAMENODE **) malloc(sizeof(FRAMENODE *) * frametablesize);

    for( i=0 ; i<frametablesize ; i++ )
		frametable[i] = NULL;
}

/* Insert offsets into chained hash frametable. */
FRAMENODE *
frameinsert(int qryoffset, int subjoffset, int docno, char *gram, int qlen, int slen, int maxframes, int interval_score)
{
    FRAMENODE	*tmp;
    FRAMEOFFSETNODE *tmp2;
	FRAMEOFFSETNODE *tmp_left, *tmp_right, *tmp_left_prev, *tmp_right_prev, *tmp_last;
    int		hval;
    int     offset;
    int		length_low, length_high, coverage_low, coverage_high;
    int		count = 1;
    int		x;
	int 	skip;
	int		offset_l, offset_r;
#ifdef ALIGNSCORES
	char	dummy;
	int 	oldscore;
#endif	

	offset = (qryoffset - subjoffset);

#ifdef FRAMEDEBUG
	printf("Looking for %d, offset %d\n", docno, offset);
#endif
	hval = framehash(docno, offset);

	/* Check if this offset has been inserted into this slot before */
	tmp = frametable[hval];
	while (tmp != NULL)
	{
		/* Yes, it has */
		if (tmp->offset == offset && tmp->seqno == docno)
			break;
		tmp = tmp->next;
	}

	/* If we've never had this offset before, put it in the slot chain */
	if (tmp == NULL)
	{
		/* Have we exceeded the number of new frames that can be created? */
		if (framecount >= maxframes) return (tmp); 
		framecount++;		
#ifdef COUNTFRAMES
		return(tmp);
#endif
		/* Create a new node for this offset/qry/subj offsets */
    	tmp = newframenode();
		tmp->seqno = docno;
		tmp->offset = offset;
#ifdef FRAMEDEBUG
		printf("Created node gram: %s docno: %d offset %d\n", gram, docno, offset); 
#endif
		/* Is there already something in this slot? */
		if (frametable[hval] == NULL)
			tmp->next = NULL;
		else 
			tmp->next = frametable[hval];
		frametable[hval] = tmp;		
#ifndef NOTHINGFANCY
	    tmp->coverage = GRAMLEN;
	    tmp->length = GRAMLEN;
		tmp->length_low = subjoffset;
		tmp->length_high = subjoffset + GRAMLEN - 1;
#endif
/*		tmp->framescore = 1; */
		tmp->framescore = (float) interval_score; 
/*		tmp->framescore = (float) GRAMLEN; */
/*		tmp->inheap = false; */

		/* Build a frameoffsetnode to hold the offsets and matchlen */
    	tmp2 = newframeoffsetnode();
		tmp2->subjoffset = subjoffset; 
		tmp2->matchlen = GRAMLEN;
		tmp2->nextoffset = NULL;
		tmp->nextoffset = tmp2;
	} else 
#ifdef COUNTFRAMES
	return(tmp);
#endif	
	/* otherwise, chain this one off the existing node */
	{
#ifdef NOTHINGFANCY
		tmp->framescore += interval_score;
		return(tmp);
#endif				

#ifdef FRAMEDEBUG
		printf("found %d, offset %d\n", tmp->seqno, tmp->offset);
#endif
		/* go through all the offsets and see how much ground this   */
		/* gram covers (ie. the bits that don't overlap with others) */
		/* Also, work out how much total length in the sequence the  */
		/* grams cover */
		/* Finally, work out the amount of gaps between grams (length - coverage) */
		
		length_low  = coverage_low  = subjoffset;
		length_high = coverage_high = subjoffset + GRAMLEN;

		tmp_left = tmp_right = tmp_left_prev = tmp_right_prev = tmp_last = NULL;
		tmp2 = tmp->nextoffset;

#ifdef FRAMEDEBUG
		printf("The new interval runs from %d to %d (subj)\n", subjoffset, subjoffset+GRAMLEN);
#endif		
		/* There are four cases that can occur here:
		(1) The interval overlaps only at the left end of an existing FRAMEOFFSETNODE 
		(2) The interval overlaps only at the right end of an existing FRAMEOFFSETNODE 
		(3) The interval overlaps at both ends of two existing FRAMEOFFSETNODEs, 
		    but none-the-less has coverage of it's own
		(4) The interval is just part of another FRAMEOFFSETNODE and thus adds nothing */

		while (tmp2 != NULL)
		{
			offset_l = tmp2->subjoffset;
			offset_r = offset_l + tmp2->matchlen;
#ifdef FRAMEDEBUG
		printf("--This node runs from %d to %d (subj)\n", offset_l, offset_r);
#endif		
			count++;

			/* Check case (4) - Abort insert if true, there's nothing new here */
			if (subjoffset > offset_l &&
			    subjoffset + GRAMLEN < offset_r)
			{
#ifdef FRAMEDEBUG
				printf("  So, this adds nothing ...\n");
#endif		
			    return(tmp);
			}
			
			/* Check case (1) */
			if (offset_l > subjoffset &&
				offset_l <= subjoffset + GRAMLEN + 1) /* so it can butt on the end */
			{
#ifdef FRAMEDEBUG
				printf("  So, they overlap (setting tmp_right) ...\n");
#endif		
				if (offset_l > coverage_low && 
				    offset_l < coverage_high)
				    coverage_high = offset_l;
				/* Yes, this is meant to be right! */
			    tmp_right = tmp2;
			    tmp_right_prev = tmp_last;
			}			    
			/* Check case (2) */
			if (offset_r >= subjoffset - 1 && 
			   offset_r < subjoffset + GRAMLEN)
			{
#ifdef FRAMEDEBUG
				printf("  So, they overlap... (setting tmp_left)\n");
#endif		
				if (offset_r > coverage_low && 
				   offset_r < coverage_high)
				    coverage_low = offset_r;			   
			    tmp_left = tmp2;
			    tmp_left_prev = tmp_last;
			}   
			if (offset_l < length_low)
				length_low = offset_l;
			if ((offset_l + GRAMLEN) > length_high)
				length_high = offset_r + 1;
			tmp_last = tmp2;
			tmp2 = tmp2->nextoffset;		
		}

#ifndef DONT_BUILD_SEGMENTS
		/* Does our new gram overlap BOTH ENDS with two others in the same frame? - Case (3)*/
		if (tmp_right != NULL && tmp_left != NULL)
		{
#ifdef FRAMEDEBUG
			printf("Overlaps both ends\n");
			fflush(NULL);
#endif			
			/* Ok, let's add "right" onto "left" and throw away "right" */
			
			/* First, adjust the matchlen of the "left" */
			tmp_left->matchlen = tmp_right->subjoffset + tmp_right->matchlen - tmp_left->subjoffset;			
			
			/* Now, throw away the "right" */
			if (tmp_right_prev == NULL)
				tmp->nextoffset = tmp_right->nextoffset;
			else
				tmp_right_prev->nextoffset = tmp_right->nextoffset;

			/* free(tmp_right);			 */
		}		

		/* Does our new gram overlap ONLY on the left side? */
		if (tmp_left != NULL && tmp_right == NULL)
		{
#ifdef FRAMEDEBUG
			printf("Overlaps at left end, adjusting matchlen to %d (subj+GRAMLEN: %d, tmp_left->subjoffset: %d)\n", subjoffset + GRAMLEN - tmp_left->subjoffset, subjoffset + GRAMLEN, tmp_left->subjoffset);
			fflush(NULL);
#endif			
			/* Ok, let's add to the left side and make no other changes */

			/* First, adjust the matchlen of the "left" */
			tmp_left->matchlen = subjoffset + GRAMLEN - tmp_left->subjoffset;						
		}

		/* Does out new gram overlap ONLY on the right side? */
		if (tmp_right != NULL && tmp_left == NULL)
		{
#ifdef FRAMEDEBUG
			printf("Overlaps at right end\n");
			fflush(NULL);
#endif			
			/* Right, let's change the right side and do nothing else */
			tmp_right->matchlen = tmp_right->subjoffset + tmp_right->matchlen - subjoffset;
			tmp_right->subjoffset = subjoffset;
		}


		/* Does it NOT overlap at all? */
		if (tmp_left == NULL && tmp_right == NULL)
		{
#ifdef FRAMEDEBUG
			printf("DOESN'T overlap\n");
			fflush(NULL);
#endif			

#endif /* DONT_BUILD_SEGMENTS */
			/* Create a new node for this offset/qry/subj offsets */
    		tmp2 = newframeoffsetnode();
			tmp2->subjoffset = subjoffset;
			tmp2->matchlen = GRAMLEN;
			tmp2->nextoffset = NULL;
			tmp2->nextoffset = tmp->nextoffset;
			tmp->nextoffset = tmp2;
		}

		/* Adjust the coverage and lengths according to the weight this new */
		/* gram adds to this particular offset -- coverage is +1, since a coverage */
		/* of 3345 to 3345 is a coverage of one, not zero! */
#ifdef FRAMEDEBUG
		printf("The coverage of this new interval was %d (high: %d, low: %d)\n", coverage_high - coverage_low, coverage_high, coverage_low);
		fflush(stdout);
#endif		

		tmp->length = (length_high - length_low);

/* Don't use scores  */
/*		tmp->coverage += (coverage_high - coverage_low);   */
/* Use scores - approximation of the interval contribution */
/*		tmp->coverage += (coverage_high - coverage_low) / GRAMLEN * interval_score;  */

/* Use scores - exact calculation */
		for (x=coverage_low-subjoffset;x<(coverage_high-subjoffset);x++)
			tmp->coverage += matrix[gram[x] - 'A'][gram[x] - 'A'];		 

/* Scheme #1 */
/*		tmp->framescore += (float) ((coverage_high - coverage_low) * (float) interval_score);  */
		
/* Scheme #2 buggy */
/*		tmp->framescore = ((float) tmp->coverage * interval_score) - 
		                  ((float) tmp->length - (float) tmp->coverage); 
*/

/* Scheme #2 */
		tmp->framescore = ((float) 20.0 * tmp->coverage) 
						- ((float) tmp->length - (float) tmp->coverage);  

/* Scheme #3 */
/*		 tmp->framescore = (float) tmp->coverage;  */

/* Scheme #4 */
/*		tmp->framescore = (float) tmp->length;  */

/* Normalise */
		tmp->framescore = tmp->framescore * 21.21/(LN(qlen) * LN(slen));    

/*		tmp->framescore++; */

#ifdef FRAMEDEBUG
		printf("Length now %d (high: %d, low: %d), coverage %d and framescore %f\n", tmp->length, length_high, length_low, tmp->coverage, tmp->framescore);
#endif				

	}    
    return(tmp);
}

void freeframehash(void)
{
    int i;
        
    for(i=0 ; i < frametablesize ; i++)
	{
		freeframenodes(frametable[i]);
        free(frametable[i]);
    }
    free(frametable);
}

void freeframeoffsets(FRAMEOFFSETNODE *node)
{
	if (node != NULL)
	{
		freeframeoffsets(node->nextoffset);
		free(node);
	}
}

void freeframenodes(FRAMENODE *node)
{
	if (node != NULL)
	{
		freeframeoffsets(node->nextoffset);
		freeframenodes(node->next);
		free(node);
	}
}

void
frameprint()
{
	int i;
	FRAMENODE *tmp;
	FRAMEOFFSETNODE *tmp2;
	int count, count2, length;
	int offsetnodes[1024];
	int nodes[1024];
	int scores[2048];
	
	for(i=0;i<1024;i++)
		offsetnodes[i] = 0;
		
	for(i=0;i<1024;i++)
		nodes[i] = 0;	

	for(i=0;i<2048;i++)
		scores[i] = 0;	

	for(i=0;i<FRAMETABLESIZE;i++)
	{
		count = count2 = 0;
		if (frametable[i] != NULL)
		{
			scores[(int) floor(frametable[i]->framescore)]++;
			count = 1;
			tmp2 = frametable[i]->nextoffset;

			count2 = 1;
			while (tmp2 != NULL)
			{
				tmp2 = tmp2->nextoffset;
				count2++;
			}	

			offsetnodes[count2]++;

			count2 = 0;
			tmp = frametable[i]->next;
			while(tmp != NULL)
			{
				scores[(int) floor(tmp->framescore)]++;
				tmp2 = tmp->nextoffset;
				while (tmp2 != NULL)
				{
					tmp2 = tmp2->nextoffset;
					count2++;
				}	
				tmp = tmp->next;
				count++;
			}
			
			offsetnodes[count2]++;
		}
		nodes[count]++;
	}

	printf("Offsetnodes\n");
	for(i=0;i<1024;i++)
		printf("%d\n", offsetnodes[i]);
		
	printf("Nodes\n");
	for(i=0;i<1024;i++)
		printf("%d\n", nodes[i]);
		
	printf("Framescores\n");
	for(i=0;i<2048;i++)
		printf("%d\n", scores[i]);		
}

/* These routines build a heap of the top $n$ scoring frames */
/* Note that the wds[] structure works as follows:
	(1)	wds[x] is the $x$th set of frames (ie. not a seqno)
	(2) wds[x].frames is a ptr to the frames for the $x$th set of frames

What is heapified is the value of x from wds[x], but this heapify is based
on the wds[x].frames->framescore field calculated in framehash() above 

So, the result is a heap of size heapsize with the top heapsize elements
based on the frame scores...
*/

int
heapframe(int heapsize, MATCHWORD *wds, int i, int x, FRAMENODE *tmp)
{
	while(tmp != NULL)
	{
		if( wds[heap[0]].frames->framescore < tmp->framescore )
		{
#ifdef HEAPDEBUG
			printf("heaping: %d seq: %d offset: %d framescore: %f\n", x, tmp->seqno, tmp->offset, tmp->framescore); 
#endif
			heap[0] = x;
			wds[x++].frames = tmp;
	    	heapify(0, heapsize);
		}
		tmp = tmp->next;
	}

	for(;i<FRAMETABLESIZE;i++)
	{
		if (frametable[i] != NULL)
		{
			if( wds[heap[0]].frames->framescore < frametable[i]->framescore )
			{
#ifdef HEAPDEBUG
				printf("heaping: %d seq: %d offset: %d framescore: %f\n", x, frametable[i]->seqno, frametable[i]->offset,
				       frametable[i]->framescore); 
#endif
			    heap[0] = x;
			    wds[x++].frames = frametable[i];
	    		heapify(0, heapsize);
			}

			tmp = frametable[i]->next;
			while(tmp != NULL)
			{
				if( wds[heap[0]].frames->framescore < tmp->framescore )
				{
#ifdef HEAPDEBUG
					printf("heaping: %d seq: %d offset: %d framescore: %f\n", x, tmp->seqno, tmp->offset, tmp->framescore); 
#endif
				    heap[0] = x;
				    wds[x++].frames = tmp;
	    			heapify(0, heapsize);
				}
				tmp = tmp->next;
			}
		}
	}
	/* return the size of the heap */
	return((x < heapsize) ? x : heapsize);
}

/* This function fills up the heap for starters, then heapframe is called */
/* to attempt to heap the rest of the frames */
int
buildheap(int hsize, MATCHWORD *wds)
{
    int		i = 0, j = 0, k = 0;
    int in_a_list = false;
	FRAMENODE *tmp;
	
	while (i<hsize && j<FRAMETABLESIZE)	
	{
		if (frametable[j] != NULL)
		{
			wds[i++].frames = frametable[j];
			tmp = frametable[j]->next;
			while(tmp != NULL && i < hsize)
			{
				wds[i++].frames = tmp;
				tmp = tmp->next;
				if (i >= hsize)
					in_a_list = true;

			}
		}
		j++;	
	}

	if (i < hsize)
		hsize = i;

    for( k=hsize ; k>=0 ; k-- )
		heapify(k, hsize);

	if (in_a_list == true)		
		hsize = heapframe(hsize, wds, j, i, tmp);
	else
		hsize = heapframe(hsize, wds, j, i, NULL);				

	return(hsize);
} 

void
heapify(int pos, int hsize)
{
    int		l, r, smallest, tmp;

    l = 2*pos + 1;
    r = 2*pos + 2;
    
    if( l<hsize && wds[heap[l]].frames->framescore < wds[heap[pos]].frames->framescore )
		smallest = l;
    else
		smallest = pos;
    
    if( r<hsize && wds[heap[r]].frames->framescore < wds[heap[smallest]].frames->framescore )
		smallest = r;
    
    if( smallest != pos )
    {
		tmp = heap[pos];
		heap[pos] = heap[smallest];
		heap[smallest] = tmp;
		heapify(smallest, hsize);
    }
}




int
frameneighbourhood()
{
	FRAMENODE *tmp, *tmp2, *tmp3, *tmp4;
	int offset, docno, i, j;

	for(i=0;i<FRAMETABLESIZE;i++)
	{
		tmp = frametable[i];		
		while (tmp != NULL)
		{
			offset = tmp->offset;
			docno = tmp->seqno;

			/* There's no need to check the current node, since it cannot be 
			   the same sequence at a different offset */
			for (j=i+1;j<i+WINDOWSIZE&&j<FRAMETABLESIZE;j++)
			{
				tmp2 = frametable[j];
				while (tmp2 != NULL)
				{
					/* Same seqno and within an offset of WINDOWSIZE */
					if (tmp2->seqno == docno && abs(tmp2->offset - offset) < WINDOWSIZE)
					{
						/* Yep, so add distant_score^(1/distance) to the score */
						tmp2->framescore += pow(tmp->framescore, (1/(float) (j-i)));
						tmp->framescore += pow(tmp2->framescore, (1/(float) (j-i)));						
						if (j-i>tmp2->rightwidth) 
							tmp2->rightwidth = j-i;
						if (j-i>tmp->leftwidth)	
							tmp->leftwidth = j-i;
#ifdef DEBUG_NEIGHBOURHOOD
						printf("Adjusted seqno: %d, offset: %d by %f using seqno:%d, offset:%d\n", tmp2->seqno, tmp2->offset,   pow(tmp->framescore, (1/(float) (j-i))), tmp->seqno, tmp->offset);
#endif
					}
					tmp2 = tmp2->next;
				}
			}
		tmp = tmp->next;
		}
	}		
}




/*
frameprint()
{
	int i;
	FRAMENODE *tmp;
	FRAMEOFFSETNODE *tmp2;
	int count, count1, length;
	int offsetnodes[16384];
	int nodes[2048];
	
	for(i=0;i<FRAMETABLESIZE;i++)
	{
		count = count1 = 0;
		if (frametable[i] != NULL)
		{
			count = 1;
 			printf("slot : %d seq: %d off: %d matchlen: %d\n", i, frametable[i]->seqno, frametable[i]->offset, frametable[i]->matchlen);
			printf("interval at qry: %d subj: %d\n", frametable[i]->qryoffset, frametable[i]->subjoffset);
			fflush(NULL);
			tmp2 = frametable[i]->nextoffset;

			offsetnodes = 0;
			while (tmp2 != NULL)
			{
				printf("interval at qry: %d subj: %d matchlen: %d\n", tmp2->qryoffset, tmp2->subjoffset, tmp2->matchlen);
				fflush(NULL);
				tmp2 = tmp2->nextoffset;
				offsetnodes++;
			}	

			tmp = frametable[i]->next;
			while(tmp != NULL)
			{
				printf("seq: %d off: %d matchlen: %d\n", tmp->seqno, tmp->offset, tmp->matchlen);			 
				printf("interval at qry: %d subj: %d\n", tmp->qryoffset, tmp->subjoffset);
				fflush(NULL);
				tmp2 = tmp->nextoffset;
				while (tmp2 != NULL)
				{
					printf("interval at qry: %d subj: %d matchlen: %d\n", tmp2->qryoffset, tmp2->subjoffset, tmp2->matchlen);
					fflush(NULL);
					tmp2 = tmp2->nextoffset;
					offsetnodes++;
				}	
				tmp = tmp->next;
				count++;
			}
		}
		length += count;
	}
	printf("Av FRAMENODE len %f\n", (float) offsetnodes / (float) FRAMETABLESIZE);
	printf("Av OFFSETNODES len %f\n", (float) length / (float) FRAMETABLESIZE);
}

*/

FRAMENODE *newframenode()
{
	if (nextfreeframenode > MAXFREEFRAMES)
	{
		fprintf(stderr, "Ran out of free framenodes\n");
		exit(1);
	}	
#ifdef FREENODEDEBUG
	fprintf(stderr, "node: %d\n", nextfreeframenode);
#endif
	freeframelist[nextfreeframenode].leftwidth = freeframelist[nextfreeframenode].rightwidth = BANDWIDTH;
	freeframelist[nextfreeframenode].result = NULL;
	return (&freeframelist[nextfreeframenode++]);
}

FRAMEOFFSETNODE *newframeoffsetnode()
{
	if (nextfreeframeoffsetnode > MAXFREEOFFSETFRAMES)
	{
		fprintf(stderr, "Ran out of free frameoffsetnodes\n");
		exit(1);
	}	
#ifdef FREENODEDEBUG
	fprintf(stderr, "offset: %d\n", nextfreeframeoffsetnode);
#endif
	return (&freeframeoffsetlist[nextfreeframeoffsetnode++]);
}



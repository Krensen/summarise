#include "def.h"
#include "framehash.h"
#include "globals.h"

/* #define DECODEWILD */
/* #define DEBUG  */

extern MATCHWORD *wds;
extern int *seqlist;

int cafezipread_q(char buf2[], FILE *compfp, char byte_array[256][4], FRAMENODE *head,
				  int *low, int *high, int querylen, int readall, int *actualsubjlen)
{
	int		len, i, j, y, x, k, wildcards, last, tmp;
	char	*comparray;
	int wildarray[12][8192];
	int		readlength = 0;

	char	wildchar;
	int		wildcount, offset;

#ifdef DECODEWILD
	BITVEC	vp2;
#endif

	if (nucleotide == true)
	{
		/* First, find the lower bound of the subject sequence that is needed */
		/* The >> 2 << 2 rounds low down to the nearest four bases */
		if (readall == FALSE)
			*low = ((0 - head->offset) >> 2 << 2 < 0) ? 0 : (0 - head->offset) >> 2 << 2;
		else
			*low = 0;	
		
		/* Find the sequence we are interested in */
		fseek(compfp, seqlist[head->seqno], 0);

		k=0;
	
		/* Read the count as an int */
		y = vbyteread(compfp); 
		
		(*actualsubjlen) = y;
		
		/* End of file??? */
		if (y == 0)
			return(-1);

		if (readall == FALSE)
			(*high) = (querylen - head->offset > y) ? y : querylen - head->offset;
		else
			*high = y;	
	
		/* Find the sequence we are interested in */
		fseek(compfp, ((*low) >> 2), SEEK_CUR);

		comparray = (char *) malloc (sizeof(char) * (((*high)-(*low)+3) >> 2)); 

		fread(comparray, sizeof(char), ((*high)-(*low)+3) >> 2, compfp);

		/* JZ's byte wise decoding scheme */
		for(j=0,i=0; j<((*high)-(*low)); j+=4, i++)
			memcpy(&buf2[j], byte_array[(unsigned char) comparray[i]], 4);
				
		buf2[j+1] = '\0';
		buf2[j] = '\n';
		readlength = j;

#ifdef DEBUG
		printf("seq: %d low: %d high: %d\n*%s*", head->seqno, *low, *high, buf2);
#endif

		free(comparray);

#ifdef DECODEWILD
		initvec(&vp2, BIGVECLEN);
		i = rereadvec(&vp2, compfp);

		/* Now we need to read something for each wildcard */	
		/* Note we don't save vectors with no useful info in them */
		if (i > 11)
		{
			for(i=0;i<11;i++)
			{
				wildchar = wildies[i];
				wildcount = getgamma(&vp2);
				last = -1;
				for(j=1;j<wildcount;j++)
				{
					offset = getdelta(&vp2);
					last += offset;
					buf2[last] = wildchar;				
				}					
			}
		}
		freevec(&vp2);	
#endif	
		return(readlength);
	}
	else /* amino-acid */
	{
		/* Find the sequence we are interested in */
		fseek(compfp, seqlist[head->seqno], 0);
	    /* Read the count as an int */
    	y = vbyteread(compfp);
        
        (*actualsubjlen) = y;
        
	    /* End of file??? */
    	if (y == -1)
    		return(-1);

		if (readall == FALSE)
		{
			*low = ((0 - head->offset) < 0) ? 0 : (0 - head->offset);
			(*high) = (querylen - head->offset  > y) ? y : querylen - head->offset;
		} else
		{
			*low = 0;
			*high = y;
		}	

		/* Find the sequence we are interested in */
		fseek(compfp, (*low), SEEK_CUR);
		fread(buf2, sizeof(char), (*high)-(*low), compfp);

		buf2[(*high)-(*low)] = '\0';
		if ((*low) >= (*high))
		{
			printf("seq: %d low: %d high: %d\n*%s*", head->seqno, *low, *high, buf2);
			fflush(NULL);
			exit(1);
		}	
		return((*high)-(*low));
	}	
}

char binasnucl(char compbyte, int baseno)
{
	char bits = 0x03;
	
	bits &= (compbyte>>baseno*2);
	
	switch(bits)
	{
		case 0x00: return('A');
		case 0x01: return('C');
		case 0x02: return('G');
		case 0x03: return('T');
		default: printf("Error reading compressed data: %d\n", bits); exit(1);
	}
}

void loadbytearray(char byte_array[256][4])
{
	int x,y;
	
	/* I've put it outside the timing loop, as it may as well be a #define */
	for(x=0;x<256;x++)
		for (y=0;y<4;y++)
			byte_array[x][y] = binasnucl(x, y);		
}

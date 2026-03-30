/* Hash table for maintaining grams */

#include "def.h"
#include "globals.h"
#include <sys/types.h>
#include <unistd.h>

static int hash(char *);

/* Idea is to store each gram in it's own slot, that is d^n slots where 
d = alphabet size and n=interval length

Tablesize is maximum of 1048576, since 10 grams of nucl gives that many slots
In the amino-acid case, a practical maximum is 20^4=160,000 (or using a 26-char 
alphabet for easy conversion 26^4=456,976)
*/

#define TABLESIZE	1048576
#define NPRIMES		20

static int	primes[] = { 101749, 190763, 165877, 190097, 84673,
			     193357, 157721, 102397, 103837, 197803,
			     190753, 200323, 101111, 111659, 222029,
			     14347, 92219, 23053, 77999, 220373 };

static MNODE    **mtable;
static int htablesize=0;

static int nuclasbin(char, int);

/* Hash function to compute the hash value of a gram*/
int
hash(char *s)
{
    int		i, hval=0;

	if (nucleotide == true)
	{
	    for( i=0 ; i < GRAMLEN ; i++ )
		{
			hval = hval | nuclasbin(s[i], (GRAMLEN-i-1));
#ifdef DEBUG
			fprintf(stderr, "%d %d %d\n", i, nuclasbin(s[i], (GRAMLEN-i-1)), hval);
#endif
		}	
	} else
	/* a-a */
	{
	    for( i=0 ; i < GRAMLEN ; i++ )
			hval += pow(26,i)*(s[i]-0x41);
	}

#ifdef DEBUG
	fprintf(stderr, "gram: %s hval: %d\n", s, hval);
#endif
    return(hval % htablesize);
}

/* Initialise the hash table of nodes : used for merging */
void
minithash(int tabsize)
{
    int         i;

    htablesize = tabsize;
    mtable = (MNODE **) malloc(sizeof(MNODE *) * htablesize);

    for( i=0 ; i<htablesize ; i++ )
        mtable[i] = NULL;
}


/* Insert gram into chained hash table. */
MNODE *
hminsert(char *gram)
{
    MNODE       *tmp;
    int         hval = hash(gram);

    tmp = (MNODE *) malloc(sizeof(MNODE));
    strncpy(tmp->gram, gram, GRAMLEN);
    tmp->next = mtable[hval];
    mtable[hval] = tmp;

    return(tmp);
}


/* Find gram in a hash table. */
MNODE *
hmfetch(char *gram)
{
    int         hval = hash(gram);
    MNODE       *hp;
	
    for( hp=mtable[hval] ; hp != NULL &&
                strncmp(gram, hp->gram, GRAMLEN) != 0 ; hp = hp->next)
        ;
    return(hp);
}


/* Find size of table -- ie, number of entries */
int
mtablesize()
{
    int         i, c = 0;
    MNODE       *hp;

    for( i=0 ; i<htablesize ; i++ )
        for( hp=mtable[i] ; hp != NULL ; hp = hp->next )
            c++;
    return(c);
}


/* Returns a pointer to the inverted file vector */
/* The vector is read in from the vector file    */
BITVEC *
getmhvec(MNODE *hp, FILE *vectors)
{
	BITVEC *vp;
	
	if (fseek(vectors, hp->vecoffset, SEEK_SET) == -1)
	{
		printf("Error seeking in vector file at offset: %d\n", hp->vecoffset);
		exit(1);
	}
	
	vp = (BITVEC *) malloc(sizeof(BITVEC));
	initvec(vp, INITVECLEN);
	if( readvec(vp, vectors) < 0 )
	{
		fprintf(stderr, "Vectors file abnormally terminated.\n"); 
		exit(1);
	}	

    return(vp); 
}



void mfreehash(void)
{
    int i;
        
    for(i=0 ; i < htablesize ; i++)
        free(mtable[i]);
    free(mtable);
}

int nuclasbin(char nucl, int baseno)
{
	int bits;
	
	switch(nucl)
	{
		case 'A': bits = 0x00; break;
		case 'C': bits = 0x01; break;
		case 'G': bits = 0x02; break;
		case 'T': bits = 0x03; break;
		case 'a': bits = 0x00; break;
		case 'c': bits = 0x01; break;
		case 'g': bits = 0x02; break;
		case 't': bits = 0x03; break;

		default: exit(1);
	}		

	return((bits<<baseno*2));
}

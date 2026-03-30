#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>

/* Miscellaneous Constants */
#define true		1
#define false		0
#define FALSE		0
#define TRUE		1

#define BIGVECLEN	5000000
#define GOLHASHTABLESIZE 102397

/* Bit vector structure used in standard Golomb, Elias Gamma & Elias Delta */
typedef struct bitvecrec
{
    unsigned char	*vector;  /* Sequence of bytes to hold bitvector */
    int		size;     /* Of vector, in bytes */
    int		pos;      /* Current byte number */
    int		bit;      /* Current bit in byte */
    unsigned char	cur;      /* Temporary space for putting, getting bits */ 
    int		len;      /* Number of bits used */
    int		last;     /* Total of runlengths seen so far */
		/* The last field is an oddity; it allows us to have
		   several bitvectors open at once */
} BITVEC;

typedef struct golombhashstruct
{
	int			b;	/* b value used for lookup */
	int			q;  /* q value that is floor(log_2(b)) */
} GOLHASH;


/* Logarithmic functions:

    LOGn(X) = LOG(X) / LOG(N) <--- LOG Base n computed through LOG Base 10
*/

#define L2(f)		( log10((f)) / 0.301029995 /*=log10(2.0)*/ )
#define L4(f)		( log10((f)) / 0.602059999 /*=log10(4.0)*/ )
#define L6(f)		( log10((f)) / 0.778151250 /*=log10(6.0)*/ )
#define L8(f)		( log10((f)) / 0.903089990 /*=log10(8.0)*/ )
#define LN(f)		( log10((f)) / 0.434294480 /*=log10(e)*/ )

void	padvec(BITVEC *), expandvec(BITVEC *), initcmp(), initvec(BITVEC *, int),
		freevec(BITVEC *), resetvec(BITVEC *), inittree(), cleanuptree(),
		dumpvec(BITVEC *,FILE *), dumptree(char *);
	
int vbyteread(FILE *);
int vbytewrite(int, FILE *);

static int disaster = false;
static int int_size = sizeof(int)*8;


/* =============== Bitvector Functions ============== */

/* Initialising a vector before insertion of data */
void initvec(BITVEC *vp, int initveclen);

/* Return length of vector */
int veclen(BITVEC *vp);

/* Before a vector can be read, it must be reset */
void resetvec(BITVEC *vp);
void freevec(BITVEC *vp);

/* Write the contents of a vector to file.  This version does not use
   vbtyewrite for the vector length, so if the vector is to be opened 
	 with loadvector, use vbytedumpvec (below) instead.
   Assumes that padvec has been called. */
void dumpvec(BITVEC *vp, FILE *fp);

/* This is a different version of dumpvec that uses vbyteread to 
   get the vector length... this is the operation that is 'undone' 
	 in vbytereadvec (which is called by loadvector)...
	 Assumes that padvec has been called. */
int vbytedumpvec(BITVEC *vp, FILE *fp);

/* Read a vector back from file */
/* Returns -1 on error */
int vbytereadvec(BITVEC *vp, FILE *fp);

/* Read a vector back from file */
/* Returns -1 on error */
int readvec(BITVEC *vp, FILE *fp);

/* Read a vector back from file -- used in cafezipread.c */
/* Returns -1 on error */
int readzipvec(BITVEC *vp, FILE *fp);

/* =============== End Bitvector Functions ============== */

/* =============== Compression Functions ================== */

int putunary(BITVEC *vp, int n);

int getunary(BITVEC *vp);

int getunary2(BITVEC *vp, char *table);

void initunarylookup(char *table);

/* Add the number n to the vector, assuming run-length coding */
int putrunlen(BITVEC *vp, int n);

/* Get a number from the vector, assuming run length coding */
int getrunlen(BITVEC *vp);

/* Put an int in standard delta (Elias) Coding */
int putdelta(BITVEC *vp, int n);

/* Returns -1 on eof */
int getdelta(BITVEC *vp);

/* Returns 0 on eof */
int scandelta(BITVEC *vp);

/* Standard gamma (Elias) */
int putgamma(BITVEC *vp, int n);

/* Returns -1 on eof */
int getgamma(BITVEC *vp);

/* Variable-byte coding */
int putvbyte(BITVEC *vp, int n);

/* Get variable-byte coded value from vector */
int getvbyte(BITVEC *vp);

void scanvbyte(BITVEC *vp);

/* Put n bits in vector, starting with nth from right, going to rightmost */
/* This is not efficient.  Should be recoded to insert several bits
   simultaneously ... but not really worth the effort ... */
int putnbits(BITVEC *vp, int n, int num);

/* Get n bits from vector */
/* Rather than calling getbit for each bit, shifts several bits at
   once if this would empty the current byte; only makes it one or
   two percent faster. */
int getnbits(BITVEC *vp, int num);

/* Put a bit into vector; bytes are filled left to right */
/* Because of the way bytes are filled, vectors can't be accessed until
   padvec has been called. */
int putbit(BITVEC *vp, int b);

/* Get a bit from a vector */
int getbit(BITVEC *vp);

/* Terminate a vector */
void padvec(BITVEC *vp);

/* Enlarge vector */
void expandvec(BITVEC *vp);

/*Load a vector from a file with at a certain offset (don't call initvec,
  but initialise vector on creation (eg. BITVEC vec={NULL,0,0,0,0,0,0}),
	otherwise the BITVEC will be malloc'd twice)*/
int loadvector(long fileoffset, FILE *fpVectors, BITVEC *vp);

/** Copy one vector to another for debugging purposes**/
BITVEC *VecCpy(BITVEC *VecDest, BITVEC *VecSrc);

/* --------------------- Golomb Code ---------------------- */
/**Compute the golomb parameter incl. check :) **/
#define GolParam(k, x1, x2) \
  if((k=(long)(0.69 * ((double)(x1) / (double) x2)))<1) k=1;

/* structure for b and q values in golomb decoding */
/* This structure is used to cache log base 2
   results for faster lookup later on **/
typedef struct golhashroot
{
	int iSize;
	int *ipGolHashTable;

} GOLHASH_ROOT;


/*- structure for b, q, and d values in golomb decoding
	- q and d are funcs of b, so we compute q,d whenever we compute b */
typedef struct golombparamsrec
{
	int b, q, d;
} GOLOMBPARAMS;

/*
	GetGolomb coding version 1 and 2 are used to compute
	Golomb Codes in an accelerated fashion 
	-> getgolomb1 compute coding parameters: b,d,q
	-> getgolomb1 get Golomb code from vector vp
*/
int getgolomb1(int iItem, int iCount, GOLHASH_ROOT	*pGolHashRoot, GOLOMBPARAMS *pgPar);
int getgolomb2(BITVEC *vp, GOLOMBPARAMS *gPar);

/*
	PutGolomb coding version 1 and 2 are used to compute
	Golomb Codes in an accelerated fashion 
	-> putgolomb1 compute coding parameters: b,d,q
	-> putgolomb1 get Golomb code from vector vp
*/
int putgolomb1(int iItem, int iCount, GOLOMBPARAMS *pgPar, GOLHASH_ROOT *pGolHashTable);
int putgolomb2(BITVEC *vp, int x, GOLOMBPARAMS gPar);

int GetMaxB_OffsetFromGolomb();

/* Standard Golomb ** x = value to be put in, b = coding parameter */
int putgolomb(BITVEC *vp, int x, int b);

/**Call this before using getgolomb -> Will Return false if an error occured !!!**/
int initgolhash(GOLHASH_ROOT *rpGolHashRoot, int iSize);

/* Standard Golomb, b = coding parameter */
int getgolomb(BITVEC *vp, int b, GOLHASH_ROOT	*pGolHashRoot);

/*<---------------------- End of Golomb Code -------------------->*/

typedef struct riceparamsrec {
	int b, logb;
} RICEPARAMS;

/* Standard Rice encoding.
    NOTE.  b must be a non-negative power of 2 or this will fail. */
int putrice(BITVEC *vp, int x, int b);

/* Standard Rice decoding.
    NOTE.  b must be a non-negative power of 2 or this will fail. */
int getrice(BITVEC *vp, int b, GOLHASH_ROOT *pGolHashRoot);

int getrice1(int iItem, int iCount, GOLHASH_ROOT *pGolHashTable, RICEPARAMS *prPar);
int getrice2(BITVEC *vp, RICEPARAMS *rPar);
int scanrice2(BITVEC *vp, RICEPARAMS *rPar);



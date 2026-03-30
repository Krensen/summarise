#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <string.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#ifdef SOLARIS
#include <sys/times.h>
#include <limits.h>
#include <libgen.h>
#else /* SOLARIS */
#include <sys/time.h>
#include <sys/resource.h>
#endif /* SOLARIS */

#define VERSION     960909

/* Miscellaneous Constants */
#define true		1
#define false		0
#define FALSE		0
#define TRUE		1
#define NOTAGRAM	"\255\255\255\255\255\255\255\255\255\255"
#define PARTIAL	0
#define FULL	1
#define NUCLCOUNT 4

/* File defaults */
#define	VOCAB		"vocab"
#define INDSUF		"index"
#define PARAMSUF	"params"
#define STOPSUF		"sl"

/* General constants */
#define BUFLEN		100000 
#define FILEBUF		128
#define INITVECLEN	8		/* start size of index entry */
#define BIGVECLEN	10000000	
#define GOLHASHTABLESIZE 102397

/* Constants for query evaluation */
#define SHOWWORDS 1
#define SHOWLISTS 2
#define SHOWDOCS  3

/* Control parameters for phrasebuild */
#define MAXVOC		2000000		/* limit on vocab size */
#define MAXSIZE		1500000000

#define MAXCOUNT 50000
#define PYRAMID_SIZE 5
#define PYRAMID_WIDTH 10

/* Control parameters for cafesrch */
#define NUMANS		1000
#define MINWEIGHT   1

/* Hash table node for a gram and its offset in the vector file, used in BITVEC and cafesrch */
typedef struct grammhashnode
{
    char	gram[GRAMLEN];	/* Characters of gram */
	long	nextwordoffset;	/* Offset of the nextword list in the structure file */
	int		docs;			/* Number of docs containing this gram */
	int		score;			/* Score of this gram using the current matrix */
    struct grammhashnode *next;
} MNODE;

/* Structure to hold bitvector */
typedef struct bitvecrec
{
    MNODE *gram;		/* Pointer to the gram that has this vector */
    char	*vector;	/* Sequence of bytes to hold bitvector */
    int		size;		/* Of vector, in bytes */
    int		pos;		/* Current byte number */
    int		bit;		/* Current bit in byte */
    int		cur;		/* Temporary space for putting, getting bits */ 
    int		len;		/* Number of bits used */
    int		last;		/* Total of runlengths seen so far */
		/* The last field is an oddity; it allows us to have
		   several bitvectors open at once */
} BITVEC;

/* Tree node for a gram and its vector */
typedef struct gramtreenode
{
    char	gram[GRAMLEN];	/* Characters of gram */
    char	nextword[GRAMLEN];	/* The following word */
	int		seqcount;
    BITVEC	vec;		    /* Containing ptrs to words with gram, but only for temporary merging */
    struct gramtreenode *left, *right, *par;
} TNODE;

/* structure for b and q values in golomb decoding */
typedef struct golombhashstruct
{
	int			b;	/* b value used for lookup */
	int			q;  /* q value that is floor(log_2(b)) */
} GOLHASH;

/* used in cafebuild */
typedef struct sizerthing
{
	int 		ng;				/* No of distinct grams in vocab */
	int			vocsize;		/* No of strings in the vocab 	 */
	int			base;			/* Base used					 */
	int			finished;		/* For partial --- have we finished building indexes? */
	int			upto;			/* For partial --- the sequence we're up to */
	int			offset;			/* For partial --- Where the sequence is */
} SIZER;

#define L2(f)		( log10((f)) / 0.301029995 /*=log10(2.0)*/ )
#define L4(f)		( log10((f)) / 0.602059999 /*=log10(4.0)*/ )
#define L6(f)		( log10((f)) / 0.778151250 /*=log10(6.0)*/ )
#define L8(f)		( log10((f)) / 0.903089990 /*=log10(8.0)*/ )
#define LN(f)		( log10((f)) / 0.434294480 /*=log10(e)*/ )

int ptrsize(), treesize();
char *malloc(int);
void	padvec(BITVEC *), expandvec(BITVEC *), initcmp(), initvec(BITVEC *, int),
		freevec(BITVEC *), resetvec(BITVEC *), inittree(), cleanuptree(),
		dumpvec(BITVEC *,FILE *), dumptree(char *);
	
TNODE	*tinsert(char *, char *), *tfetch(char *, char *);
BITVEC	*gettvec(TNODE *), *getmhvec(long, FILE *);
MNODE   *hminsert(char *), *hmfetch(char *);
void	sinithash(int);
void    minithash();
int  	stablesize();
int		mtablesize();
SIZER 	*makeindex(char *, char *, int, char *, char *, SIZER *, int *, int, int);
int		mergeindex(char *, char *, int[], int, char *);

int vbyteread(FILE *);
int vbytewrite(int, FILE *);
char binasnucl(char, int);
void loadbytearray(char [][]);

char *getquery(FILE *, char *);

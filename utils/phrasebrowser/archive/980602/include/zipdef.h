#include <stdio.h>
#include <ctype.h>
#include <math.h>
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


#define FALSE		0
#define TRUE		1

#define BUFLEN		800000 
#define FILEBUF		128
#define BIGVECLEN	8	/* merge size of index entry */
#define REALBIGVECLEN	40000	/* merge size of index entry */
#define true		1
#define false		0

#define L2(f)		( log10((f)) / 0.301029995 /*=log10(2.0)*/ )

/* Structure to hold bitvector */
typedef struct bitvecrec
{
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

int	putdelta(BITVEC *,int), getdelta(BITVEC *), putgamma(BITVEC *,int),
	getgamma(BITVEC *), veclen(BITVEC *), ptrsize(), treesize(),
	putrunlen(BITVEC *,int), getrunlen(BITVEC *), tablesize(),
	readvec(BITVEC *,FILE *), editdist3(char *,char *), validchar(char),
	editdist4(char *,char *), rereadvec(BITVEC *,FILE *);
char	*malloc(int), *strdup(char *);
void	padvec(BITVEC *), expandvec(BITVEC *), initvec(BITVEC *, int),
		freevec(BITVEC *), resetvec(BITVEC *), dumpvec(BITVEC *,FILE *);
char random_wild(char, int*);
char wild(int *, char *, int);
int isnucl(char);

int vbyteread(FILE *);
void vbytewrite(int, FILE *);


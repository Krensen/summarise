#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>

#define FALSE		0
#define TRUE		1

#define BASES           "acgt"

#define	VOCAB		"vocab"
#define STOPSUF		"sl"
#define MAXVOC		2000000		/* limit on vocab size */
#define BUFLEN		1000000 
#define FILEBUF		128
#define true		1
#define false		0

typedef struct offsetrec
{
	int			offset;			/* Offset of the gram in the string 		*/
	struct offsetrec *next;
} OFFSETREC;

/* Tree node for a gram and its vector, used in mkvind for merging */
typedef struct seqtreenode
{
    char	gram[GRAMLEN];	/* Characters of gram */
	int		count;
	int		flag;
    struct seqtreenode *left, *right, *par;
} STOPNODE;

void sinittree();
STOPNODE *stinsert(char *);
STOPNODE *stfetch(char *);
STOPNODE *swhattree();
void sfreetree();
int streesize();

void tinittree();
STOPNODE *ttinsert(char *);
STOPNODE *ttfetch(char *);
STOPNODE *twhattree();
void tfreetree();
int ttreesize();

int spitouttree(int);

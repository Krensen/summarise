/* HEW 11/12/95 */
/* #include "def.h" */
#define NOCOVERAGE

/* A frame list is made up of two components: 
(1) A chain of FRAMENODEs that the first of which is inserted into a hash 
table slot. These hold overall stats of the FRAMEOFFSETNODE list that hangs 
off the FRAMENODE (using the *nextoffset field).

(2) FRAMEOFFSETNODEs are a list of offsets for a particular FRAMENODE (ie. a 
list of nodes that all have the same offset). 
*/

/* ------------------------------- */
/* |  |  |  |  || |  |  |  |  |  |  <------ Hash Table */
/* -------------|-----------------
/*              | 
                V
               ----        ----        ----
  FRAMENODE--->|  |------->|  |------->|  |
       ----    |  |        ----        ----
RESULT |  |<---|  |----|     ^
       ----    ----    |     |
                |      |   FRAMEOFFSETNODE
                V      |         ----
               ----    |-------->|  | FRAMENEIGHBOURNODE
               |  |              ----
               ----
*/                
                
/* #define FRAMETABLESIZE	220373 */
#define FRAMETABLESIZE 77999   
#define SMALLPRIME 23053
#define MAXFRAMES 1000000
#define MAXFREEFRAMES 250000
#define MAXFREEOFFSETFRAMES 500000
#define BANDWIDTH 2

/* Result node that stores subject and sequence sections and the
   matcharray of the result. Hangs off the FRAMENODE */
typedef struct resultnode
{
	int		l_q;				/* Left of the query */
	int		r_q;				/* Right of the query */
	int		l_s;				/* Left of the subject */
	int		r_s;				/* Right of the subject */
	char	*subject;			/* The subject sequence segment */
	char	*matcharray;		/* The matcharray from the alignment */
	char	*query;				/* The query sequence segment */
	int		score;				/* Maximum score achieved by aligning these frames*/
	int		lwidth;
	int 	rwidth;
} RESULT;	

/* Hash table node for framehashing --- holds subj/qry offsets */
typedef struct frameoffsethashnode
{
	int	   matchlen;			/* How long is the match? */
	int	   subjoffset; 			/* Raw offset in the subject */
    struct frameoffsethashnode *nextoffset;
} FRAMEOFFSETNODE;

typedef struct framehashnode
{
	int	   seqno;				/* Sequence number */
	int	   offset; 				/* The key value for a frame subjoffset - qryoffset */
	int	   coverage;			/* Total bases covered by the offset list */
	int	   length;			    /* Total length of the area covered by the list */	
	int    length_low;			/* The lowest length value for this seq/offset alignment */
	int    length_high;         /* The highest length value (as above) */
	int    leftwidth;			/* How far the S-W band shoudl extend */
	int    rightwidth;			/* How far the S-W band shoudl extend */
	float  framescore;			/* Temporary score for heap sorting */
	RESULT *result;				/* The alignments and score structure */
    struct frameoffsethashnode *nextoffset;
    struct framehashnode *next;
} FRAMENODE;

#ifdef BLAH
typedef struct frameneighbournode
{
	FRAMENODE *node;					/* A related framenode (used in neighbourhood()) */
	struct frameneighbournode *next;	/* The next frameneighbournode */
} FRAMENEIGHBOURNODE;	
#endif

typedef struct matchwordrec
{
    int			num;				/* num of matching seq */
    FRAMENODE	*frames;				/* frames for this seq */
} MATCHWORD;

typedef struct searchnode {
	int offset;
	int prevscore;
	int nextscore;
	int ignore;
	struct searchnode *next;
	struct searchnode *prev;
	struct searchnode *list;
} SEARCHNODE;		


void initframehash(int);
FRAMENODE * frameinsert(int, int, int, char *, int, int, int, int);
void frameprint();
int buildheap(int, MATCHWORD *);
void heapify(int,int);
int reduceframetable();

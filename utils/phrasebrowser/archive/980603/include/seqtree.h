
typedef struct offsetrec
{
	int			offset;			/* Offset of the gram in the string 		*/
	struct offsetrec *next;
} OFFSETREC;

/* Tree node for a gram and its vector, used in cafebuild for merging and cafesrch for vector loading*/
typedef struct seqtreenode
{
    char	gram[GRAMLEN];	/* Characters of gram */
    char	nextword[GRAMLEN];	/* Characters of gram */
	int		count;
	OFFSETREC	*headoff;
	OFFSETREC	*endoff;
    struct seqtreenode *left, *right, *par;
} ONODE;

/* Node for dynamic stopping */
typedef struct dynstopnode
{
	char gram[GRAMLEN];		/* Can't get this from MNODE, since MNODE may contain w/c's */
	OFFSETREC *offset;
	MNODE	  *mnode;
} DYNSTOPNODE;	


void sinittree();
ONODE *stinsert(char *, char *);
ONODE *stfetch(char *, char *);
ONODE *swhattree();
void sfreetree();
int streesize();

int spitouttree(int, int);

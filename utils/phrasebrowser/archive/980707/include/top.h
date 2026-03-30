#define	TERMLEN		64

/* Structure to hold inverted list components */
typedef struct docrec
{
    int		docno;
    struct docrec *next;
} DOC;


/* Structure to hold each word of vocabulary */
typedef struct wordrec
{
    char	*word;
    DOC		*docs;
    DOC		*last;		/* points to tail, avoid sorting */
    struct wordrec *left, *right, *par;
} TREE;


extern char *malloc(int);
TREE	*insert(TREE *,char *,int);
TREE	*wcreate(char *,TREE *);
int	treesize(TREE *);
void	traverse(TREE *,FILE *);
int	writevoc(TREE *,FILE *,FILE *);
int	find_strings(char *,char[][]);
void bibquery(char *, FILE *, char *, int []);

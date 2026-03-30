/* Code for maintaining a splay tree of grams. */
/* Currently only one tree at a time is possible. */

#include "def.h"

/* #define PHRASEDEBUG   */

static TNODE *nodecreate(char *, char *, TNODE *);

static TNODE *tree;

char	lastwritten[BUFLEN];
int		nextwordcount;	

void
inittree()
{
    tree = NULL;
}

/* Perform one left or one right rotation to bring current node one level
   closer to root */
#define ROTATE(wt) \
	{ \
	    register TNODE	*tp, *tgp; \
	\
	    tp = wt->par; tgp = wt->par->par; \
	    wt->par = tgp; \
	    if( tgp != NULL ) \
		if( tgp->left == tp )	tgp->left = wt; \
		else			tgp->right = wt; \
	    tp->par = wt; \
	    if( wt == tp->left ) \
	    { \
		if( wt->right != NULL ) \
		    wt->right->par = tp; \
		tp->left = wt->right; \
		wt->right = tp; \
	    } else { \
		if( wt->left != NULL ) \
		    wt->left->par = tp; \
		tp->right = wt->left; \
		wt->left = tp; \
	    } \
	}

#define ROTATEFAC 4
int	scount = 0;

/* Insert gram into a splay tree.  If gram is already present, bring it to
   root (sometimes).  Always return it. */
TNODE *
tinsert(char *gram, char *nextword)
{
    TNODE	*curr = tree, *par, *gpar, *prev = NULL;
    int		val, val2;

    scount = (scount+1) % ROTATEFAC;

    if( curr == NULL )
    {
		tree = nodecreate(gram, nextword, NULL);
		return(tree);
    }
    while( curr != NULL && (( val = strcmp(gram, curr->gram) ) != 0 || (val2 = strcmp(nextword, curr->nextword)) !=0 ))
    {
#ifdef PHRASEDEBUG2
		printf("curr->gram %s curr->nextword %s\n", curr->gram, curr->nextword);
#endif
		prev = curr;
		if (val > 0 )    curr = curr->right;
		if (val < 0 ) 	 curr = curr->left;
		if (val == 0 && val2 < 0) curr = curr->left; 
		if (val == 0 && val2 > 0) curr = curr->right;
    }

#ifdef PHRASEDEBUG2
		printf("Searching Complete\n");
#endif

    if( curr == NULL )
    {
#ifdef PHRASEDEBUG2
		printf("gramtree inserting %s, %s\n", gram, nextword);
#endif
		if (val > 0 ) curr = prev->right = nodecreate(gram, nextword, prev);
		if (val < 0 ) curr = prev->left = nodecreate(gram, nextword, prev);
		if (val == 0 && val2 < 0) curr = prev->left = nodecreate(gram, nextword, prev); 
		if (val == 0 && val2 > 0) curr = prev->right = nodecreate(gram, nextword, prev);
    }

    if( scount == 0 )    /* Move node to root */
    {
	while( (par = curr->par) != NULL )
	    if( (gpar = par->par) == NULL )
	    {
		ROTATE(curr)
	    }
	    else if( (par->left == curr && gpar->left == par) ||
		(par->right == curr && gpar->right == par) )
	    {
		ROTATE(par)
		ROTATE(curr)
	    }
	    else
	    {
		ROTATE(curr)
		ROTATE(curr)
	    }
	tree = curr;
    }

    return(curr);
}


/* Fetch gram from a splay tree.  If gram is present, bring it to
   root (sometimes).  Always return it. */
TNODE *
tfetch(char *gram, char* nextword)
{
    TNODE	*curr = tree, *par, *gpar, *prev = NULL;
    int		val;

    scount = (scount+1) % ROTATEFAC;

    while( curr != NULL && (val = strcmp(gram, curr->gram)) != 0 )
    {
	prev = curr;
	if( val > 0 )    curr = curr->right;
	else	curr = curr->left;
    }

    while( curr != NULL && (val = strcmp(nextword, curr->nextword)) != 0 )
    {
		prev = curr;
		if( val > 0 )    curr = curr->right;
		else	curr = curr->left;
    }

    if( curr == NULL )
	return(NULL);

    if( scount == 0 )    /* Move node to root */
    {
	while( (par = curr->par) != NULL )
	    if( (gpar = par->par) == NULL )
	    {
		ROTATE(curr)
	    }
	    else if( (par->left == curr && gpar->left == par) ||
		(par->right == curr && gpar->right == par) )
	    {
		ROTATE(par)
		ROTATE(curr)
	    }
	    else
	    {
		ROTATE(curr)
		ROTATE(curr)
	    }
	tree = curr;
    }

    return(curr);
}


/* Create a node to hold a gram */
TNODE *
nodecreate(char *gram, char *nextword, TNODE *par)
{
    TNODE    *tmp;

    tmp = (TNODE *) malloc(sizeof(TNODE));
    strcpy(tmp->gram, gram);
    strcpy(tmp->nextword, nextword);    
    tmp->left = tmp->right = NULL;
    tmp->par = par;
    initvec(&tmp->vec, INITVECLEN);
	tmp->seqcount = 0;
    return(tmp);
}


BITVEC *
gettvec(TNODE *tree)
{
    return(&tree->vec);
}


void
cleanuptree()
{
    void	docleanuptree(TNODE *);

    docleanuptree(tree);
}


void
docleanuptree(TNODE *thetree)
{
    if( thetree != NULL )
    {
	docleanuptree(thetree->left);
	padvec(&thetree->vec);
	docleanuptree(thetree->right);
    }
}

void 
freetree()
{
	void dofreetree(TNODE *);
	
	dofreetree(tree);
}

void
dofreetree(TNODE *thetree)
{	
	TNODE *tmp;
	
	while( thetree != NULL )
	{
		dofreetree(thetree->left);
		freevec(&thetree->vec);
		tmp = thetree->right;
		free(thetree);
		thetree = tmp;
	}	
}

/* To find out size of ptr lists */
int
ptrsize()
{
    int		doptrsize(TNODE *);

    return(doptrsize(tree));
}


int
doptrsize(TNODE *t)
{
    return(( t==NULL ) ? 0 : 1 + veclen(&t->vec)/8
			    + doptrsize(t->left) + doptrsize(t->right));
}


/* To find out number of grams */
int
treesize()
{
    int		dotreesize(TNODE *);

    return(dotreesize(tree));
}


int
dotreesize(TNODE *t)
{
    return( ( t == NULL ) ? 0 : 1 + dotreesize(t->left) + dotreesize(t->right));
}


/* Assumes that tree has been reset -- could go berserk if not */
void
dumptree(char *fname)
{
    void	dodumptree(TNODE *,FILE *);
    FILE	*fp, *fopen();

    if( ( fp = fopen(fname, "w") ) == NULL )
    {
		fprintf(stderr, "Can't open %s for writing.\n", fname);
		exit(1);
    }
	strcpy(lastwritten, NOTAGRAM);
    dodumptree(tree, fp);
	fflush(NULL);
    fclose(fp);
}

void
dodumptree(TNODE *thetree, FILE *fp)
{
    if( thetree != NULL )
    {
		dodumptree(thetree->left, fp);
		/* Write the word/nextword pairs into the tempfile */
		/* This writes: <word1> <nextword1> [vector] <nextword2> [vector] ... */
		/* <word2> <nextword1> [vector] <nextword2> [vector] ... */

		if (strcmp(thetree->gram, lastwritten) != 0)
		{
			vbytewrite(0, fp);
			vbytewrite(strlen(thetree->gram), fp);
			fwrite(thetree->gram, sizeof(char), strlen(thetree->gram), fp);
			strcpy(lastwritten, thetree->gram);
			nextwordcount = 0;
#ifdef PHRASEDEBUG
			printf("\n0 %d %s ", strlen(thetree->gram), thetree->gram);
#endif			
		}
			
		vbytewrite(++nextwordcount, fp);
#ifdef PHRASEDEBUG
		printf("%d ", nextwordcount);
#endif
		
		vbytewrite(strlen(thetree->nextword), fp);

		fwrite(thetree->nextword, sizeof(char), strlen(thetree->nextword), fp);
#ifdef PHRASEDEBUG
		printf("%d %s ", strlen(thetree->nextword), thetree->nextword);
#endif

		/* Write the count of sequences containing the nextword into the tempfile */
		vbytewrite(thetree->seqcount, fp);

		/* Write out the vector to the tempfile  (dumpvec is in vec.c) */
		dumpvec(&thetree->vec, fp); 
		dodumptree(thetree->right, fp);
    }
}

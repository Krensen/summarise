/* Code for maintaining a splay tree of grams. */
/* Currently only one tree at a time is possible. */

#include "def.h"
#include "seqtree.h"

/* #define PHRASEDEBUG */

static ONODE *snodecreate(char *, char *, ONODE *);

static ONODE *seqtree;

static int spitdelta(ONODE *, TNODE *, int);


ONODE *
swhattree()
{
	return(seqtree);
}

void
sinittree()
{
    seqtree = NULL;
}

/* Perform one left or one right rotation to bring current node one level
   closer to root */
#define ROTATE(wt) \
	{ \
	    register ONODE	*tp, *tgp; \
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

#define ROTATEFAC 400
int sscount = 0;

/* Insert gram into a splay tree.  If gram is already present, bring it to
   root (sometimes).  Always return it. */
ONODE *
stinsert(char *gram, char* nextword)
{
    ONODE	*curr = seqtree, *par, *gpar, *prev = NULL;
    int		val, val2;

    sscount = (sscount+1) % ROTATEFAC;

#ifdef PHRASEDEBUG
		printf("hughtree\n");
#endif

    if( curr == NULL )
    {
		seqtree = snodecreate(gram, nextword, NULL);
		return(seqtree);
    }

#ifdef PHRASEDEBUG
		printf("hughtree trying to insert %s, %s\n", gram, nextword);
#endif

    while( curr != NULL && (( val = strcmp(gram, curr->gram) ) != 0 || (val2 = strcmp(nextword, curr->nextword)) != 0 ))
    {
#ifdef PHRASEDEBUG
		printf("searching hughtree curr->gram %s curr->nextword %s\n", curr->gram, curr->nextword);
#endif
		prev = curr;
		if (val > 0 )    curr = curr->right;
		if (val < 0 ) 	 curr = curr->left;
		if (val == 0 && val2 < 0) curr = curr->left; 
		if (val == 0 && val2 > 0) curr = curr->right;
    }

    if( curr == NULL )
    {
#ifdef PHRASEDEBUG
		printf("hughtree inserting %s, %s\n", gram, nextword);
#endif
		if (val > 0 ) curr = prev->right = snodecreate(gram, nextword, prev);
		if (val < 0 ) curr = prev->left = snodecreate(gram, nextword, prev);
		if (val == 0 && val2 < 0) curr = prev->left = snodecreate(gram, nextword, prev); 
		if (val == 0 && val2 > 0) curr = prev->right = snodecreate(gram, nextword, prev);
    }
#ifdef PHRASEDEBUG
		else
			printf("hugh already exist\n");
		printf("hughtree end\n");
#endif


    if( sscount == 0 )    /* Move node to root */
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
	seqtree = curr;
    }

    return(curr);
}

/* Fetch gram from a splay tree.  If gram is present, bring it to
   root (sometimes).  Always return it. */
ONODE *
stfetch(char *gram, char* nextword)
{
    ONODE	*curr = seqtree, *par, *gpar, *prev = NULL;
    int		val;

    sscount = (sscount+1) % ROTATEFAC;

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

    if( curr == NULL || strcmp(gram, curr->gram) != 0 || strcmp(nextword, curr->nextword) != 0)
		return(NULL);

	/* HEW - Do we need to rotate, considering it's unlikely that we'll want this */
	/* gram again or any gram "near" it */
	
    if( sscount == 0 )    /* Move node to root */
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
	seqtree = curr;
    }

    return(curr);
}



/* Create a node to hold a gram */
ONODE *
snodecreate(char *gram, char *nextword, ONODE *par)
{
    ONODE    *tmp;
    tmp = (ONODE *) malloc(sizeof(ONODE));
    strcpy(tmp->gram, gram);
    strcpy(tmp->nextword, nextword);
    tmp->left = tmp->right = NULL;
    tmp->par = par;
    tmp->headoff = tmp->endoff = NULL;
    tmp->count = 0;

    return(tmp);
}


void 
sfreetree()
{
	void sdofreetree(ONODE *);
	
	sdofreetree(seqtree);
}

void
sdofreetree(ONODE *thetree)
{	
	OFFSETREC *tmpoff1, *tmpoff2;
	ONODE *tmp;
	
	if( thetree != NULL )
	{
		sdofreetree(thetree->left);

		/* Free the offset records */
		tmpoff1 = thetree->headoff;
		while (tmpoff1 != NULL)
		{
			tmpoff2 = tmpoff1;
			tmpoff1 = tmpoff1->next;
			free(tmpoff2);	
		}
		tmp = thetree->right;
		free(thetree);
		sdofreetree(tmp);
	}	
}

/* To find out number of grams */
int
streesize()
{
    int		sdotreesize(ONODE *);

    return(sdotreesize(seqtree));
}


int
sdotreesize(ONODE *t)
{
    return( ( t == NULL ) ? 0 : 1 + sdotreesize(t->left) + sdotreesize(t->right));
}



int
spitdelta(ONODE *t, TNODE *thenode, int len)
{
	int y, howbig = 0, lastoffset = -1;
	OFFSETREC *tmpoff1;

	/* Now put delta the offsets of the gram */
	for (y = 0, tmpoff1 = t->headoff; y < t->count && tmpoff1 != NULL; y++, tmpoff1 = tmpoff1->next)
    {
    	howbig += putdelta(gettvec(thenode), (tmpoff1->offset - lastoffset));
		lastoffset = tmpoff1->offset;
/*    	printf("offset: %d log_len (offset): %f howbig: %d\n", lastoffset, , howbig);  */
    }	
    return(howbig);    	 	
}


/* Note that tree is global so we don't have to pass it around the recursive calls */
int
spitouttree(int i, int len)
{
	int dospitouttree(ONODE *, int i, int len);
	
	return(dospitouttree(seqtree, i, len));
}

int
dospitouttree(ONODE *thetree, int i, int len)
{
	TNODE	*thenode;
	int		howbig = 0;
	
	if (thetree != NULL)
	{
		howbig += dospitouttree(thetree->left, i, len);

#ifdef PHRASEDEBUG
		printf("hughtree out goes: %s, %s\n", thetree->gram, thetree->nextword);
#endif
		thenode = tinsert(thetree->gram, thetree->nextword);

		/* Count the number of sequences that contain this interval */
		/* Only adds 1 for each sequence, NOT each occurence */
		thenode->seqcount++;

		if( putrunlen(gettvec(thenode), i) == 0 ) printf("whoopsie: %d repeated\n", i);

		/* Note that howbig is in bits, not in bytes */
		howbig += sizeof(ONODE) * 8;	

		/* Put gamma the count of how many times the gram occurs */	
		/* putgamma() returns the number of bits that were "put" */			
		howbig += putgamma(gettvec(thenode), thetree->count);
		/* Now putdelta the offsets */
		howbig += spitdelta(thetree, thenode, len);
	
		howbig += dospitouttree(thetree->right, i, len);
	}
	return(howbig);

}

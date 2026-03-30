/* Code for maintaining a splay tree of grams. */
/* Currently only one tree at a time is possible. */

#include "stop.h"

static STOPNODE *tnodecreate(char *, STOPNODE *);

static STOPNODE *temptree;

STOPNODE *
twhattree()
{
	return(temptree);
}

void
tinittree()
{
    temptree = NULL;
}

/* Perform one left or one right rotation to bring current node one level
   closer to root */
#define ROTATE(wt) \
	{ \
	    register STOPNODE	*tp, *tgp; \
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
int tscount = 0;

/* Insert gram into a splay tree.  If gram is already present, bring it to
   root (sometimes).  Always return it. */
STOPNODE *
ttinsert(char *gram)
{
    STOPNODE	*curr = temptree, *par, *gpar, *prev = NULL;
    int		val;

    tscount = (tscount+1) % ROTATEFAC;

    if( curr == NULL )
    {
		temptree = tnodecreate(gram, NULL);
		return(temptree);
    }
    while( curr != NULL && ( val = strncmp(gram, curr->gram, GRAMLEN) ) != 0 )
    {
		prev = curr;
		if( val > 0 )    curr = curr->right;
		else	curr = curr->left;
    }
    if( curr == NULL )
    {
		if( val > 0 )    curr = prev->right = tnodecreate(gram, prev);
		else	curr = prev->left = tnodecreate(gram, prev);
    }

    if( tscount == 0 )    /* Move node to root */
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
	temptree = curr;
    }

    return(curr);
}

/* Create a node to hold a gram */
STOPNODE *
tnodecreate(char *gram, STOPNODE *par)
{
    STOPNODE    *tmp;
    tmp = (STOPNODE *) malloc(sizeof(STOPNODE));
    strncpy(tmp->gram, gram, GRAMLEN);
	tmp->flag = 0;
    tmp->left = tmp->right = NULL;
    tmp->par = par;
    tmp->count = 0;

    return(tmp);
}


void 
tfreetree()
{
	void tdofreetree(STOPNODE *);
	
	tdofreetree(temptree);
}

void
tdofreetree(STOPNODE *thetree)
{	
	OFFSETREC *tmpoff1, *tmpoff2;
	
	if( thetree != NULL )
	{
		sdofreetree(thetree->left);
		free(thetree);
		sdofreetree(thetree->right);
	}	
}

/* To find out number of grams */
int
ttreesize()
{
    int		tdotreesize(STOPNODE *);

    return(tdotreesize(temptree));
}


int
tdotreesize(STOPNODE *t)
{
    return( ( t == NULL ) ? 0 : 1 + sdotreesize(t->left) + sdotreesize(t->right));
}






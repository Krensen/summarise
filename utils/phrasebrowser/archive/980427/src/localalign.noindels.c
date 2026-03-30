/* Author: HEW 1/96 */

/* Mods: (1) Split match() into rightmatch() and leftmatch() to reduce the # of "ifs" */
/* 		 (2) Support for amino acid/matrix based comparisons */

#include "def.h"
#include "seqtree.h"
#include "framehash.h"
#include "matrix.h"

/* #define DEBUG      
#define DEBUGNODES */

/* #define WILD */
#define true		1
#define false		0

#define EDITWIDTH	65 /* Width when printing extensions */
#define MATCHWEIGHT 5  /* Weight for a hit */
#define MISSWEIGHT  4  /* Weight for a miss */
#define CHECKAFTER  50 /* When to start checking for extension abandonment ie. # of bases */
#define DROPOFF		0.33 /* Abandon when score < DROPOFF * max_achieved_score */

#define LEFT	0
#define RIGHT	1
#define NEITHER 2

RESULT *localalign(char *, char *, FRAMENODE *, int, int, int, int, int, int, int);
void printextension(RESULT *, char *, int, int);

static SEARCHNODE *newsearchnode(int, SEARCHNODE *, SEARCHNODE *, int, int, int);
static void connectnodes(SEARCHNODE *, SEARCHNODE *);
static RESULT *saveextension(int, int, int, int, int, char *, int, int, int);
static void show();
static void showconnections();

extern int matrix[AMINOCOUNT][AMINOCOUNT];
extern char matchmatrix[AMINOCOUNT][AMINOCOUNT];
SEARCHNODE **searcharray, *lastinlist, *headoflist;
char *matcharray;
int matcharraylen;
int r, l, r_s, l_s, max_r_s, max_l_s;

RESULT
*localalign(char *in1, char *in2, FRAMENODE *head, int strno, int len1, int len2,
		   int totalalign, int silent, int low, int high)
{       
	FRAMEOFFSETNODE	*next;
	int	x, y;
	int max_l, max_r;			/* max positions in matcharray for alignment */
	int max, score;				/* scores */
	int offset;
	int pos;
	SEARCHNODE *tmp_node, *tmp2_node;
	int interval_score;			/* Score of the non-overlapping portion of an interval */
	int something_new;			/* Does an interval add anything new to the alignment? */
	RESULT *result;
	int len;
	
	max = 0;
	
#ifdef DEBUG
	printf("seq: %d\n", strno);
#endif	

	offset = head->offset;
	
	lastinlist = headoflist = NULL;
	
	matcharraylen = len1;

	matcharray = (char *) malloc(sizeof(char) * matcharraylen);
	matcharray[matcharraylen-1] = '\0';
	searcharray = (SEARCHNODE **) malloc(sizeof(SEARCHNODE *) * matcharraylen);		

	for(x=0;x<matcharraylen;x++)
	{
		matcharray[x] = ' ';
		searcharray[x] = NULL;
	}

	/* PART #1: FILL IN THE SPACE WE KNOW MATCHES */
	/* for the FRAMEOFFSETNODEs */
	next = head->nextoffset;


	while (next != NULL)
	{
		pos = next->subjoffset + offset;
		len = next->matchlen - 1;
				
#ifdef DEBUGNODES 		
		printf("Adding interval from %d to %d\n", pos, pos+len -1);
		fflush(NULL);	
#endif		
		interval_score = 0;
		something_new = false;

		/* Find the part of the matching gram space that is not already */
		/* covered (could 0 <= x <= GRAMLEN-1 ) */
		/* HEW: This should be a redundant test! All should be uncovered */
		for(x=pos;x<pos+len;x++)
		{
			if (matcharray[x] == ' ')
			{
				/* Fill the matching gram space with match characters */
				/* NOTE: the passing of in1[x] TWICE is deliberate, since it's a match ALWAYS */
				interval_score += matrix[in1[x] - 'A'][in1[x] - 'A'];
				matcharray[x] = matchmatrix[in1[x] - 'A'][in1[x] - 'A'];
				something_new = true;
			}	
		}

		/* Now find how much this interval overlaps other intervals */
		/* If something_new = false, then it adds nothing new, so loop */
		if (something_new == false)
		{	
			next = next->nextoffset;
#ifdef DEBUG
			printf("Interval from %d to %d added nothing new\n", pos, pos+len);
#endif			
			continue;
		}
		
		/* The interval must have added something new */	
		x = pos - 1;
		y = pos + len;

#ifdef DEBUG
		printf("x: %d ", x);
		fflush(NULL);	
#endif
		/* does it overlap on the "left" ? */
		if (x > 0 && matcharray[x] != ' ')
		{
			/* HEW: Inefficient, maybe have SEARCHNODEs pointing to the boundary? */
			/* Move along until we find the edge of covered region, or the "left" boundary */
			while (x-- > 0 && matcharray[x] != ' ');
				/* do nothing */
			x++;

			/* And ignore what it used to be connected to */
			searcharray[x]->next->ignore = true; 
		}		
		else
		{
			/* Doesn't overlap this end, so make a new node for it */
			x = pos;
			searcharray[x] = newsearchnode(x, NULL, NULL, 0, interval_score, true); 
		}

#ifdef DEBUG
		printf("x: %d\n", x);
		printf("y: %d ", y);
		fflush(NULL);	
#endif
		/* does it overlap on the "right" ? */
		if (y < matcharraylen && matcharray[y] != ' ')
		{
			/* HEW: Inefficient, maybe have SEARCHNODEs pointing to the boundary? */
			/* Move along until we find the edge of covered region, or the "right" boundary */
			while (y++ < matcharraylen && matcharray[y] != ' ');
				/* do nothing */
			y = (y < matcharraylen) ? y - 1 : matcharraylen - 1;

			/* And ignore what it used to be connected to */
			searcharray[y]->prev->ignore = true;  
		}		
		else
		{
			/* Doesn't overlap this end, so make a new node for it */
			y = pos + len - 1;
			searcharray[y] = newsearchnode(y, NULL, NULL, interval_score, 0, true);
		}	
#ifdef DEBUG
		printf("y: %d\n", y);
		fflush(NULL);	
#endif 
		/* Now fix the score of the ends */
		/* If there's an overlap, this sums the old values to the new overlapped */
		/* bit we just added on */
		score = searcharray[x]->nextscore = searcharray[y]->prevscore = 
		((searcharray[y]->prev != NULL) ? searcharray[y]->prevscore : 0) +
		((searcharray[x]->next != NULL) ? searcharray[x]->nextscore : 0) +
		interval_score; 

		/* Now join the two ends (can be an old "overlap" node, or a newly created one) */
		connectnodes(searcharray[x], searcharray[y]);

		/* Adjust the score here if max, since further scoring may prove fruitless */
		if (score > max)
		{
			max = score;
			max_l = x;
			max_l_s = x - offset;
			max_r = y;
			max_r_s = y - offset;
		}
#ifdef DEBUGNODES
		showconnections();
#endif

#ifdef DEBUG
		printf("score: %d\n", score);
		fflush(NULL);	
		show();
#endif
			
#ifdef DEBUG
		printf("Adjusted score to %d\n", score);
		fflush(NULL);
#endif
		next = next->nextoffset;
	}					   

#ifdef DEBUG
	printf("Completed alignments using FRAMENODEs, etc.\n");
	fflush(NULL);
#endif

	/* PART #2: EXTEND FROM THE PARTS THAT WE KNEW MATCHED */
	tmp_node = headoflist;
		
	while (tmp_node != NULL)
	{
#ifdef DEBUG
		show();
#endif
		if (tmp_node->ignore == false)
		{
			switch (overlap(tmp_node->offset))
			{
				case LEFT:
					score = leftmatch(tmp_node->offset, offset, in1, in2, len1, len2, low, high);
					break;
				case RIGHT:	
					score = rightmatch(tmp_node->offset, offset, in1, in2, len1, len2, low, high);
					break;
				case NEITHER:
					break;
			}			

			if (score > max)
			{
				max = score;
				max_l = l;
				max_r = r;
				max_l_s = l_s;
				max_r_s = r_s;
			}
		}	
		tmp_node = tmp_node->list;
	}

	result = saveextension(silent, max_l, max_r, max_l_s, max_r_s, in2, max, len1, len2);

#ifdef DEBUG
	show();
	printf("finished!, l: %d, r: %d, max: %d\n", max_l, max_r, max);
	fflush(NULL);
#endif
	
	/* free the srch node list */
	for(tmp_node = headoflist; tmp_node != NULL;) 
	{
		tmp2_node = tmp_node->list;
		free(tmp_node);
		tmp_node = tmp2_node;
	}

	free(matcharray);
	free(searcharray);
	
	return (result);
}

int
overlap(int pos)
{
	/* Now check if this has already been done before...  */
	/* This means in the same range as another extension */

	/* can only extend in at MOST one direction */
	if (pos - 1 > 0 && matcharray[pos - 1] == ' ') 
		return (LEFT);
		
	if (pos + 1 < matcharraylen - 1 && matcharray[pos + 1] == ' ')
		return (RIGHT);

	return (NEITHER);
}

int
leftmatch(int pos, int offset,
      char *in1, char *in2, int len1, int len2, int low, int high)
{
	int score;		/* scores */
	int count;		/* number of -ve's in a row */
	int max;		/* max value achieved */
	int max_pos;	/* positions in the seq on extension (non-link) max value */
	int extend_pos; /* where the extension (non-link) completed */
	int max_link;	/* where the link extension completed */
	int max_opp_link_score; /* The maximum score of the opp. link extension */
	int opp_score; 	/* the score of the opp. link extension */
	SEARCHNODE *x;
	int pos_s;		/* Position in the subject seq */
	int quit = 0;
	int orig_pos;
	int extension_hit_link = false;
	int prelinkmax;	/* Before the link extension (same dirn) max score (for node) */
	int prelinkscore;/* Before the link extension (same dirn) score (for node) */

	orig_pos = max_pos = extend_pos = pos;
		
	score = max = count = max_opp_link_score = 0;
	
	max_link = -1;

	pos--;

	pos_s = pos - offset;

#ifdef DEBUG
	printf("Trying from q: %d s: %d\n", pos, pos_s);
	fflush(NULL);
#endif

	while (pos > 0 && pos_s > low && quit != 1)
	{
		/* While we're still scoring new bases */
		if (matcharray[pos] == ' ')
		{
			score += matrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			matcharray[pos] = matchmatrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			
			if (score > max)
			{ 
				max = score;
				max_pos = pos;
					
			}
#ifdef DEBUG
			printf("q: %d s: %d char: %c score: %d\n", pos, pos_s, matcharray[pos], score);
			printf("%c%c%c\n", in1[pos], matcharray[pos], in2[pos_s-low]);
			fflush(NULL);
#endif
			extend_pos = pos;
			pos_s--;
			pos--;
			count++;

			if (count > CHECKAFTER && score < (DROPOFF * max)) quit = 1; 		
		} else 
		/* Do the link handling */
		{
			prelinkscore = score;
			prelinkmax = max;
#ifdef DEBUG
			printf("doing links...\n");
			fflush(NULL);
#endif
			extension_hit_link = true;
			x = searcharray[pos];
			/* Extend out in the direction we're trying */
			while(x->prev != NULL)
			{
				score += x->prevscore;
				x = x->prev;	
				
				if (score > max)
				{ 
					max = score;
					max_link = x->offset;
				}
			}
			quit = 1;						
		}
	}	

	/* Did we end up going anywhere? */
	if (pos + 1 != orig_pos)
	{
		/* Was there a maximum extension, or was it all downhill? */
		if (max_pos != orig_pos)
		{
#ifdef DEBUG
				printf("max_pos %d, origpos %d hit_link %d\n", max_pos, orig_pos, extension_hit_link);
				fflush(NULL);
#endif
			/* Did we NOT hit another link? */
			if (extension_hit_link == false)
			{
				searcharray[max_pos] = newsearchnode(max_pos, NULL,
													 searcharray[orig_pos],
													 0,
													 max, false);
				if (extend_pos != max_pos)
					searcharray[extend_pos] = newsearchnode(extend_pos, NULL,
														  searcharray[max_pos],
														  0,
														  ((score - max > 0) ? max + score : score - max),
														  false);
																	  
			} else
			{
#ifdef DEBUG
				printf("max_pos %d, origpos %d pos %d\n", max_pos, orig_pos, pos);
				fflush(NULL);
#endif

				searcharray[max_pos] = newsearchnode(max_pos, NULL,
													 searcharray[orig_pos],
													 0,
													 prelinkmax, false);

				connectnodes(searcharray[pos], searcharray[max_pos]);

				searcharray[pos]->nextscore = 
				searcharray[max_pos]->prevscore = 				
				((prelinkscore - prelinkmax > 0) ? prelinkmax + prelinkscore :
												       prelinkscore - prelinkmax); 
					
			}													  
		} else
		{
#ifdef DEBUG
				printf("extend_pos %d, origpos %d\n", extend_pos, orig_pos);
				fflush(NULL);
#endif

			if (extend_pos != orig_pos)
			{
				if (extension_hit_link == false)
				{
					searcharray[extend_pos] = newsearchnode(extend_pos, NULL,
														  searcharray[orig_pos],
														  0,
														  score, false);
				}
				else
				{
					connectnodes(searcharray[pos], searcharray[orig_pos]);

					searcharray[pos]->nextscore = 
					searcharray[orig_pos]->prevscore = 				
					((prelinkscore - prelinkmax > 0) ? prelinkmax + prelinkscore :
													       prelinkscore - prelinkmax); 
				}									  
			}
		}	
	}											  

#ifdef DEBUG
	printf("max before opp. lin extension: %d\n", max);
#endif
	max_opp_link_score = opp_score = 0;

	/* Now do the link extension in the direction we weren't trying */
	x = searcharray[orig_pos];
	r = orig_pos;
	l = (max_link != -1) ? max_link : max_pos;
	
	while(x->next != NULL)
	{
		opp_score += x->nextscore;
		x = x->next;
		if (opp_score > max_opp_link_score)
		{ 
			max_opp_link_score = opp_score;
			r = x->offset;
		}
#ifdef DEBUG
		printf("Moving along opposite link score: %d, max is: %d, l: %d, r: %d\n", opp_score, max_opp_link_score, l, r);
#endif
	}
	
#ifdef DEBUG
	printf("Max_pos was at: %d (%d), extend_pos was at: %d (%d)\n", (max_link != -1) ? max_link: max_pos, max, extend_pos, 
	    	((score - max > 0) ? score + max: score - max));
	printf("Opp_score totalled  %d, with a maximum of %d\n", opp_score, max_opp_link_score);
#endif
	if (max > 0)
		max += max_opp_link_score;
	else
		max = max_opp_link_score;	

#ifdef DEBUG
	printf("Actual max was %d, l is %d, r is %d\n", max, l, r);
	fflush(NULL);
#endif			
	l_s = l - offset - low;
	r_s = r - offset - low;
	return (max);
}

int
rightmatch(int pos, int offset,
      char *in1, char *in2, int len1, int len2, int low, int high)
{
	int score;		/* scores */
	int count;		/* number of -ve's in a row */
	int max;		/* max value achieved */
	int max_pos;	/* positions in the seq on extension (non-link) max value */
	int extend_pos; /* where the extension (non-link) completed */
	int max_link;	/* where the link extension completed */
	int max_opp_link_score; /* The maximum score of the opp. link extension */
	int opp_score; 	/* the score of the opp. link extension */
	SEARCHNODE *x;
	int pos_s;		/* Position in the subject seq */
	int quit = 0;
	int orig_pos;
	int extension_hit_link = false;
	int prelinkmax;	/* Before the link extension (same dirn) max score (for node) */
	int prelinkscore;/* Before the link extension (same dirn) score (for node) */
	
	orig_pos = max_pos = extend_pos = pos;
		
	score = max = count = max_opp_link_score = 0;
	
	max_link = -1;

	pos++;
	pos_s = pos - offset;

#ifdef DEBUG
	printf("Trying from q: %d s: %d\n", pos, pos_s);
	fflush(NULL);
#endif

	while (pos < len1 && pos_s < high && quit != 1)
	{
		/* While we're still scoring new bases */
		if (matcharray[pos] == ' ')
		{

			score += matrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			matcharray[pos] = matchmatrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			
			if (score > max)
			{ 
				max = score;
				max_pos = pos;
			}
#ifdef DEBUG
			printf("q: %d s: %d char: %c score: %d\n", pos, pos_s, matcharray[pos], score);
			printf("%c%c%c\n", in1[pos], matcharray[pos], in2[pos_s - low]);
			fflush(NULL);
#endif
			extend_pos = pos;
			pos_s++;
			pos++;
			count++;

			if (count > CHECKAFTER && score < (DROPOFF * max)) quit = 1; 		
		} else 
		/* Do the link handling */
		{
			prelinkscore = score;
			prelinkmax = max;
#ifdef DEBUG
			printf("doing links...\n");
			fflush(NULL);
#endif
			extension_hit_link = true;
			x = searcharray[pos];
			/* Extend out in the direction we're trying */
			while(x->next != NULL)
			{
				score += x->nextscore;
				x = x->next;
				if (score > max)
				{ 
					max = score;
					max_link = x->offset;
				}
			}
			quit = 1;						
		}
	}	

	/* Did we end up going anywhere? */
	if (pos - 1 != orig_pos)
	{
		/* Was there a maximum extension, or was it all downhill? */
		if (max_pos != orig_pos)
		{
#ifdef DEBUG
				printf("max_pos %d, origpos %d\n", max_pos, orig_pos);
				fflush(NULL);
#endif
			/* Did we NOT hit another link? */
			if (extension_hit_link == false)
			{
				searcharray[max_pos] = newsearchnode(max_pos, searcharray[orig_pos],
													 NULL,
													 max,
													 0, false);
				if (extend_pos != max_pos)
					searcharray[extend_pos] = newsearchnode(extend_pos, searcharray[max_pos],
														  NULL,
														  ((score - max > 0) ? max + score : score - max),
														  0,
														  false);
																	  
			} else
			{
				searcharray[max_pos] = newsearchnode(max_pos, searcharray[orig_pos],
													 NULL,
													 prelinkmax,
													 0, false);

				connectnodes(searcharray[max_pos], searcharray[pos]);

				searcharray[pos]->prevscore = 
				searcharray[max_pos]->nextscore = 				
				((prelinkscore - prelinkmax > 0) ? prelinkmax + prelinkscore :
													   prelinkscore - prelinkmax);
					
			}													  
		} else
		{
#ifdef DEBUG
				printf("extend_pos %d, origpos %d\n", extend_pos, orig_pos);
				fflush(NULL);
#endif
			if (extend_pos != orig_pos)
			{

				if (extension_hit_link == false)
				{
					searcharray[extend_pos] = newsearchnode(extend_pos, searcharray[orig_pos],
														  NULL,
														  score,
														  0, false);
				}
				else
				{
					connectnodes(searcharray[orig_pos], searcharray[pos]);

					searcharray[pos]->prevscore = 
					searcharray[orig_pos]->nextscore = 				
					((prelinkscore - prelinkmax > 0) ? prelinkmax + prelinkscore :
													   prelinkscore - prelinkmax);
				}									  
			}
		}	
	}											  

#ifdef DEBUG
	printf("max before opp. lin extension: %d\n", max);
#endif
	max_opp_link_score = opp_score = 0;

	/* Now do the link extension in the direction we weren't trying */
	x = searcharray[orig_pos];
	r = (max_link != -1) ? max_link : max_pos;
	l = orig_pos;
	
	while(x->prev != NULL)
	{
		opp_score += x->prevscore;
		x = x->prev;
		if (opp_score > max_opp_link_score)
		{ 
			max_opp_link_score = opp_score;
			l = x->offset;	
		}
#ifdef DEBUG
		printf("Moving along opposite link score: %d, max is: %d, l: %d, r: %d\n", opp_score, max_opp_link_score, l, r);
#endif
	}
	
#ifdef DEBUG
	printf("Max_pos was at: %d (%d), extend_pos was at: %d (%d)\n", (max_link != -1) ? max_link: max_pos, max, extend_pos, 
	    	((score - max > 0) ? score + max: score - max));
	printf("Opp_score totalled  %d, with a maximum of %d\n", opp_score, max_opp_link_score);
#endif
	if (max > 0)
		max += max_opp_link_score;
	else
		max = max_opp_link_score;	

#ifdef DEBUG
	printf("Actual max was %d, l is %d, r is %d\n", max, l, r);
	fflush(NULL);
#endif			
	l_s = l - offset - low;
	r_s = r - offset - low;
	return (max);
}

/* connect_to_list == whether this gram is an "original" FRAMENODE, or as a result of */
/* an extension */
SEARCHNODE *
newsearchnode(int offset, SEARCHNODE *prev, SEARCHNODE *next, int prevscore, int nextscore,
			  int connect_to_list)
{
	SEARCHNODE *tmp;

#ifdef DEBUG
	printf("Building new node for %d, score %d or %d...", offset, prevscore, nextscore);
	fflush(NULL);	
#endif
	tmp = (SEARCHNODE *) malloc(sizeof(SEARCHNODE));

	tmp->offset = offset;
	
	tmp->ignore = false;

	tmp->prev = prev;
	if (prev != NULL)
	{
		prev->next = tmp;
		prev->nextscore = prevscore;
	}
	tmp->prevscore = prevscore;

	tmp->next = next;
	if (next != NULL)
	{
		next->prev = tmp;
		next->prevscore = nextscore;
	}
	tmp->nextscore = nextscore;

	tmp->list = NULL;

	if (lastinlist != NULL)
		lastinlist->list = tmp;
	else
	{
		/* This is the first ever node, so initialise the list of nodes --- used for */
		/* extending and for later free-ing of nodes */
		headoflist = lastinlist = tmp;
	}	
	lastinlist = tmp;

	if (connect_to_list == true)
		tmp->ignore = false;
	else
		tmp->ignore = true;	

#ifdef DEBUG
	printf("done\n");
	fflush(NULL);
	showconnections();
#endif	


	return(tmp);
}

void
connectnodes(SEARCHNODE *prev, SEARCHNODE *next)
{
#ifdef DEBUG
	printf("Attempting to connect %d to %d\n", prev->offset, next->offset);
	fflush(NULL);
#endif
	prev->next = next;
	next->prev = prev;
	prev->ignore = false;
	next->ignore = false;
}	

void
show()
{
int x;

	printf("\n\n\nbars at:\n");
	for (x=0;x<matcharraylen;x++)
		if (matcharray[x] != ' ')
			printf("%d %c ", x, matcharray[x]);

	printf("\n");
	fflush(NULL);
}

void
showconnections()
{
int x;

	for (x=0;x<matcharraylen;x++)
		if (searcharray[x] != NULL)
		{
			if (searcharray[x]->prev != NULL)
				printf("%d goes back to %d (%d)", x, searcharray[x]->prev->offset, searcharray[x]->prevscore);

			if (searcharray[x]->next != NULL)
				printf("%d goes forward to %d (%d)", x, searcharray[x]->next->offset, searcharray[x]->nextscore);
			if (searcharray[x]->ignore == true)
				printf(" (IGNORE)\n");
			else
				printf("\n");	
		}
	printf("\n");
	fflush(NULL);
}

void
printextension(RESULT *result, char *in1, int strno, int silent)
{
	int i, j, k, l, x;
	
	if (silent == false)
	{
		printf("\nString: %d Scored : %d", strno, result->score);
		k= result->l_q;
		l= result->l_s;
			
		while (k<=result->r_q)		
		{
			printf("\nQuery %7d :", k);
			x = k;
			for (j=k; k <= result->r_q && k <= j+EDITWIDTH; k++)
				printf("%c", in1[k]);
			printf(" %7d", k);

			printf("\n               ");
			for (j=x; x <= result->r_q && x <= j+EDITWIDTH; x++)
				printf("%c", result->matcharray[x]); 
				
			printf("\nSubj  %7d :", l);
			for (i=l; l <= result->r_s && l <= i+EDITWIDTH; l++)
				printf("%c", result->subject[l]);
			printf(" %7d", l);
	
			printf("\n");
		}	
	}
}

RESULT
*saveextension(int silent, int max_l, int max_r, int max_l_s, int max_r_s, char *in2, int max,
               int len1, int len2)
{
	RESULT *tmp;
	
	if (silent == true)
		return(NULL);
	
	tmp = (RESULT *) malloc(sizeof(RESULT));
	
	tmp->l_q = max_l;
	tmp->r_q = max_r;
	tmp->l_s = max_l_s;
	tmp->r_s = max_r_s;
	tmp->score = max * 21.21/(LN(len1) * LN(len2)); 
/*	tmp->score = max; */

	/* HEW - Changed this to memcpy rather than strcpy */
	tmp->matcharray = (char *) malloc(len1 * sizeof(char) + 1);
	memcpy(tmp->matcharray, matcharray, len1);
	tmp->subject = (char *) malloc(len2 * sizeof(char) + 1);
	memcpy(tmp->subject, in2, len2);	
	
	return(tmp);	
}


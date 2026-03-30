#include "def.h"
#include "seqtree.h"
#include "framehash.h"
#include "matrix.h"

RESULT *localalign(char *, char *, FRAMENODE *, int, int, int, int, int, int, int, int);
void printextension(RESULT *, int, int);

extern int matrix[AMINOCOUNT][AMINOCOUNT];
extern char matchmatrix[AMINOCOUNT][AMINOCOUNT];

#define MAX 800
#define GAPCOST 6
#define CHECKAFTER  50 /* When to start checking for extension abandonment ie. # of bases */
#define DROPOFF		0.33 /* Abandon when score < DROPOFF * max_achieved_score */
/* #define DEBUG        */

int  Scores[MAX][MAX];
char Alignment[MAX][MAX];

char *matcharray;
int r, l, r_s, l_s, l_q, r_q,max_r_s, max_l_s;

void
show(int matcharraylen)
{
int x;

	printf("\n\n\nbars at:\n");
	for (x=0;x<matcharraylen;x++)
		if (matcharray[x] != ' ')
			printf("%d %c ", x, matcharray[x]);

	printf("\n");
	fflush(NULL);
}



void init(int rows,int columns,int leftwidth, int rightwidth)
{
	int i,j;

	 for(i=0;i<=rows;i++)
	 {
	 	Scores[0][i]=0;
		Alignment[0][i]='0';
	 }

	for(i=0;i<=rows;i++) 
	{
		Scores[i][(i-leftwidth-1<0)?0:i-leftwidth-1] = 0;
		Scores[i][(i+rightwidth>columns)?columns:i+rightwidth] = 0;
		Alignment[i][(i-leftwidth-1<0)?0:i-leftwidth-1] = '0';
		Alignment[i][(i+rightwidth>columns)?columns:i+rightwidth] = '0';		
	}	
}


RESULT *compute (char *in1, char *in2, int rows,int columns, int low, int high, int leftwidth, int rightwidth)
{
	int 	west, north, northwest;
	int 	maxscore = 0;
	int 	maxrow = 0;
	int 	maxcol = 0;
	int		row;
	int		col;
	int 	i,j,x;
	char	tmpqry[MAX*2], tmpsub[MAX*2], tmpmat[MAX*2];
	RESULT *tmp;

/*	fprintf(stderr, "leftwidth: %d rightwidth: %d\n", leftwidth, rightwidth);  */

	for(i=1;i<rows;i++) 
/*		for(j=1;j<columns;j++) */
		for(j=(i-leftwidth<1)?1:i-leftwidth;j<i+rightwidth&&j<columns;j++)
	    {
			west = Scores[i-1][j] - GAPCOST;
			north = Scores[i][j-1] -  GAPCOST;
			northwest = Scores[i-1][j-1]+matrix[in1[i]-'A'][in2[j]-'A'];

#ifdef DEBUG
			printf("west: %d north: %d northwest: %d\n", west, north, northwest);
#endif

			/* All less than 0? Make it zero and start again */
			if (west < 0 && north < 0 && northwest < 0)
			{
				Scores[i][j] = 0;
				Alignment[i][j] = '0';
				continue;
			}

			if (northwest >= north && northwest >= west)
			{
#ifdef DEBUG
				printf("i: %d in1[i]: %c j: %d in2[j]: %c\n", i, in1[i], j, in2[j]); 
#endif
				x =  Scores[i-1][j-1];
				Scores[i][j] = northwest;
				if (northwest > x) 
					Alignment[i][j] = '|';
				if (northwest < x) 
					Alignment[i][j] = ' ';
				if (northwest == x) 
					Alignment[i][j] = '-';		
					
				if (Scores[i][j] > maxscore)
				{
					maxscore = Scores[i][j];
					maxrow = i;
					maxcol = j;
				}	
				continue;
			}

			if (west > north)
			{
				Scores[i][j] = west;
				Alignment[i][j] = '1';
				continue;

			} else	
			{
				Scores[i][j] = north;
				Alignment[i][j] = '3';
				continue;
			}	
		}


		/* Begin the traceback */

		for(row = maxrow, col = maxcol, x = 0; 
			row > 0 && col > 0 && Alignment[row][col] != '0'; x++)
		{
			switch (Alignment[row][col])
			{

				/* Move 'west' */
				case '1':	tmpqry[x] = in1[row];
							tmpsub[x] = '-';
							tmpmat[x] = ' ';
							row--;
							break;

				/* Move 'north' */
				case '3': 	tmpqry[x] = '-';
							tmpsub[x] = in2[col];
							tmpmat[x] = ' ';			
							col--;
							break;
							
				/* Move 'northwest' */
				default:	tmpqry[x] = in1[row];
							tmpsub[x] = in2[col];
							tmpmat[x] = Alignment[row][col];
							row--;
							col--;

#ifdef DEBUG
			printf("q: %c s: %c a: %c row: %d col: %d x: %d\n", tmpqry[x], tmpsub[x], tmpmat[x], row, col, x);
#endif

			}				
		}

		/* Now, save the result */
		tmp = (RESULT *) malloc(sizeof(RESULT));
		tmp->score = maxscore;
		tmp->matcharray = (char *) malloc(x * sizeof(char) + 1);
		tmp->subject = (char *) malloc(x * sizeof(char) + 1);
		tmp->query = (char *) malloc(x * sizeof(char) + 1);
		tmp->l_q = row;
		tmp->r_q = maxrow;
		tmp->l_s = low + col;
		tmp->r_s = low + maxcol;
		tmp->lwidth = leftwidth;
		tmp->rwidth = rightwidth;

		for(i=x-1,j=0;i>0;i--,j++)
		{
			tmp->matcharray[j] = tmpmat[i];
			tmp->subject[j] = tmpsub[i];
			tmp->query[j] = tmpqry[i];
		}

		tmpqry[x] = tmpsub[x] = tmpmat[x] = '\0';

#ifdef DEBUG
		printf("subj: *%s*\nmat : *%s*\nqry : *%s*\n", tmpsub, tmpmat,tmpqry);
		printf("Max: %d, Row: %d, Col: %d x:%d\n", maxscore, maxrow, maxcol,x);
		printextension(tmp, 0, false);
		fflush(stdout);
#endif				

		return(tmp);	
}

RESULT
*localalign(char *in1, char *in2, FRAMENODE *head, int strno, int l1, int l2,
		   int totalalign, int silent, int low, int high, int actualsubjlen)
{       
	FILE * fp; 
	int rows,columns;
	double score;
	char buf[30];
	int len1,len2;
	RESULT *tmp;
	
	int x,y,qstart,sstart;
	int startrow, startcol;	
	int smallest;
	int qryoffset, subjoffset;



	qryoffset = (head->nextoffset->subjoffset)+head->offset;
	subjoffset = (head->nextoffset->subjoffset)-low;

	smallest = (qryoffset > subjoffset) ? subjoffset : qryoffset;
	startrow =  qryoffset - smallest;
	startcol =  subjoffset - smallest;

	len1 = strlen(&in1[startrow]);
	len2 = strlen(&in2[startcol]);
	init(len1,len2,head->leftwidth,head->rightwidth);
	tmp = compute(&in1[startrow], &in2[startcol], len1, len2-1, low+startcol, high+startcol, head->leftwidth, head->rightwidth); 

/* HEW bug - should be full length of the subject seq */
	tmp->score = tmp->score * 21.21/(LN(strlen(in1)) * LN(actualsubjlen));  
#ifdef DEBUG
	printextension(tmp, 0, FALSE);
#endif
	return(tmp);
}

#define EDITWIDTH 60

void
printextension2(RESULT *result, int strno, int silent)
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
				printf("%c", result->query[k]);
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



void
printextension(RESULT *result, int strno, int silent)
{
	int i, j, k, l, x, len;
	
	if (silent == false)
	{
		printf("\nString: %d Scored : %d Leftwidth: %d Rightwidth: %d", strno, result->score, result->lwidth, result->rwidth);
		k=0;
		l=0;
		len = strlen(result->query) - 1;
			
		while (k<=len)		
		{
			printf("\nQuery %7d :", (result->l_q)+k);
			x = k;
			for (j=k; k <= len && k <= j+EDITWIDTH; k++)
				printf("%c", result->query[k]);
			printf(" %7d", (result->l_q)+k);

			printf("\n               ");
			for (j=x; x <= len && x <= j+EDITWIDTH; x++)
				printf("%c", result->matcharray[x]); 
				
			printf("\nSubj  %7d :", (result->l_s)+l);
			for (i=l; l <= len && l <= i+EDITWIDTH; l++)
				printf("%c", result->subject[l]);
			printf(" %7d", (result->l_s)+l);
	
			printf("\n");
		}	
	}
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
		score += matrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
		matcharray[pos] = matchmatrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			
		if (score > max)
		{ 
			max = score;
			max_pos = pos;
					
		}
			
		extend_pos = pos;
		pos_s--;
		pos--;
		count++;
		if (count > CHECKAFTER && score < (DROPOFF * max)) quit = 1; 		
	}	
	l = pos;
	r = orig_pos;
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

	while (pos < len1 && pos_s < high && quit != 1)
	{
		/* While we're still scoring new bases */
			score += matrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			matcharray[pos] = matchmatrix[in1[pos] - 'A'][in2[pos_s-low] - 'A'];
			
			if (score > max)
			{ 
				max = score;
				max_pos = pos;
			}
			extend_pos = pos;
			pos_s++;
			pos++;
			count++;
				if (count > CHECKAFTER && score < (DROPOFF * max)) quit = 1; 			
	}	

	l = orig_pos;
	r = pos;
	l_s = l - offset - low;
	r_s = r - offset - low;
	return (max);
}



















































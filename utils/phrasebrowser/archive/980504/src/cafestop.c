/*--------------------------------------------------------------------------*/
/* Cafestop stoplist builder tool. Hugh Williams, 1995 						*/
/*--------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------*/
/* Cafestop takes as an input a hz compressed nucleotide data file and 		*/
/* produces 30 (!) output files. The output files are the result of 		*/
/* stopping all intervals that occur in >= x% of sequences, where x is	*/
/* in the range start--end (inclusive) and is used as a suffix in the filename:	*/
/*																			*/
/* <vocab_file>.sl.x														*/
/*																			*/
/*--------------------------------------------------------------------------*/

/*--------------------------------------------------------------------------*/
/* Usage is cafestop -v vocab (where the vocab is a hz compressed file)		*/
/*    -v vocab: override default vocabulary (VOCAB)							*/
/*--------------------------------------------------------------------------*/

#include "stop.h"
#include "wild.h"
#include "globals.h"

void twritetree(STOPNODE *);

FILE *stopfp[30];											/* For the stopfile	 */

STOPNODE *blahnode;

int	start = 1;
int end	= 29;
float divisor = 100.0;

main(int argc, char *argv[])
{
    int		ftime(), atoi(), getrusage();
    double	ceil(), log10();

    int		stopsize = false;							/* size of stoplist */
    float	tmpstop;
    char	*vocab = VOCAB,
    		*stopsuf = STOPSUF,
    		vocabhz[FILEBUF]; 
    char	vocindex[FILEBUF],
    		stoplist[30][FILEBUF];

	char 	buf2[BUFLEN],								/* Working buffer for vocab strings  	*/
			buf[BUFLEN],								/* Buffer for string read from vocab 	*/
			gram[GRAMLEN];								/* Working buffer for a gram		 	*/
	char	*fgets();		
	char	*ptr;										/* Pointer into buf2				 	*/
	int		i, j, k, x, y;
    int		base;										/* posn of start of current word 		*/	
	STOPNODE	*thenode;								/* Node for a tree insertion of gram 	*/
    int		len;										/* length of cur. word, inc. ^, $    	*/
    FILE	*fp,										/* For the vocab file					*/
    		*fopen();
	int		howmany;									/* count of stopped grams */
	char    **wildarray;
	int		wildcards, wild_at, howwild;
	char byte_array[256][4];

	nucleotide = true;

restart:
/*	    if( argc >= 3 && strcmp(argv[1], "-x") == 0 )
	    {
			tmpstop = atof(argv[2]);
			stopsize = (int) (tmpstop);
			if(stopsize <= 0 || stopsize > 100)
			{
			    fprintf(stderr, "Silly stopsize: %d.\n", stopsize);
		    	exit(1);
			}
			argc -= 2, argv += 2;
			goto restart;
	    }
*/
	    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
	    {
			vocab = argv[2];
			argc -= 2, argv += 2;
			goto restart;
	    }

	    if( argc >= 3 && strcmp(argv[1], "-s") == 0 )
	    {
			start = atoi(argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }

	    if( argc >= 3 && strcmp(argv[1], "-e") == 0 )
	    {
			end = atoi(argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }

	    if( argc >= 3 && strcmp(argv[1], "-d") == 0 )
	    {
			divisor = atof(argv[2]);
			fprintf(stderr, "Divisor: %f\n", divisor);
			argc -= 2, argv += 2;
			goto restart;
	    }

    
	    if( argc >= 2 && strcmp(argv[1], "-a") == 0 )
    	{
			aminoacid = true;
			nucleotide = false;
			argc--, argv++;
			goto restart;
    	}

	    if( argc >= 2 )
	    {
			printf("Usage: stopper -v vocab\n");
			exit(1);
	    }

	for (x=start;x<end;x++)
	{
		sprintf(stoplist[x], "%s.%s.%d", vocab, stopsuf, x);
		if ((stopfp[x] = fopen(stoplist[x], "w")) == NULL)		
		{
			fprintf(stderr, "Can't open stoplist: %s.\n", stoplist);
			exit(1);
	    } 
	}
	
	sinittree();
			
	sprintf(vocabhz, "%s.hz", vocab);
    if( ( fp = fopen(vocabhz, "r") ) == NULL )
    {
		fprintf(stderr, "Can't open %s.\n", vocab);
		exit(1);
    }

	loadbytearray(byte_array);

	/* Main processing loop that scans through all grams in the vocab */
    for( base=0, i=0 ; i<MAXVOC && cafezipread(buf2, fp, byte_array) > 0; i++ )
    {
		if (i%1000 == 0)
			printf("Up to: %d\n",i);
		tinittree();
		
		len = strlen(buf2);
	
		if( buf2[len-1] == '\n' )
		{
		    buf2[len-1] = '\0';
	    	len--;
		}
	
		if( GRAMLEN > 1 )
		{
		    buf2[len] = '\0';
		}
	
		for( j=0 ; j<len+1-GRAMLEN ; j++ )
		{
			if (nucleotide == true)
			{
			    wildcards = 0;
				wild_at = -1;
					    
			    for( k=0 ; k<GRAMLEN ; k++ )
				{		    
					gram[k] = buf2[j+k];
				
					/* Check how many wildcards are in it */
					if (!isnucl(gram[k]))
					{
						wildcards++;
						wild_at = k;
					}	
				}	
			
				/* Loop if there is more than one wildcard */
				if (wildcards > 1)
					continue;

				wildarray = getgrams(gram, wild_at, &howwild);

				for(k=0; k<howwild; k++)
				{

			    	/* See if we've found this gram before */
					thenode = ttinsert(wildarray[k]);

				    /* Record the number of grams like this */
					if (thenode->flag == 0)
					{
					    thenode->count++;
					    thenode->flag = 1;
					} 
					/* clean up */
					free(wildarray[k]);
				}
				free(wildarray);	    	
			} /* if nucleotide */
			else 
			{
			    for( k=0 ; k<GRAMLEN ; k++ )
					gram[k] = buf2[j+k];
			
			    /* See if we've found this gram before */
				thenode = ttinsert(gram);

				/* Record the number of grams like this */
				if (thenode->flag == 0)
				{
					thenode->count++;
					thenode->flag = 1;
				} 
			}	
		}

		twritetree(twhattree());
		tfreetree();
				
    	base += ( GRAMLEN > 1 ) ? len : len + 1;
    }
    
	howmany = dowritestoplist(stopsize, i, swhattree());

	printf("Stopped %d grams.\n", howmany);
	
	sfreetree();
    fclose(fp);
	for (x=0;x<30;x++)
	    fclose(stopfp[x]);
}

int
dowritestoplist(int stopsize, int noofdocs, STOPNODE *thetree)
{
	int writestoplist(int stopsize, STOPNODE *, int i);
	
	return(writestoplist(stopsize, thetree, noofdocs));
}

int
writestoplist(int stopsize, STOPNODE *thetree, int i)
{
	int x;
	
	if (thetree != NULL)
	{
		writestoplist(stopsize, thetree->left, i);
		for (x=start;x<end;x++)
		{
			if (thetree->count >= ( (float) x / divisor * i))
				fwrite(&thetree->gram, sizeof(char), GRAMLEN, stopfp[x]);
		}	
		writestoplist(stopsize, thetree->right, i);
	}
	return(0);
}


void
twritetree(STOPNODE *thetree)
{

	if (thetree != NULL)
	{
		twritetree(thetree->left);
		blahnode = stinsert(thetree->gram);
		blahnode->count++;
		twritetree(thetree->right);
	}
}

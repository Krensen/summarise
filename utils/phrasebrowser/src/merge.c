/* PhraseSrch phrase searching tools
 * Copyright (C) 1998 to Hugh Williams
 * Based (many years ago) on the VRANK pattern matching suite
 * Courtesy of Justin Zobel
 * 
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 * 
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * 
 * See Copyright.txt for further details. */

/* Code to merge two or more temporary index files together */

/* Note that the structure of an intermediate temporary file is pairs     */
/* of gram/vector written out through an inorder tree traversal, in other */
/* words a sorted list of gram/vector pairs 							  */
/* The result after this merge is two files, one containing the search    */
/* structure (ie. a sorted list of grams and pointers) and the other      */
/* containing the vectors or lists.										  */
/* The intermediate files index<n>.<insuf> are deleted					  */
/* The resultant files are called <indexname>.<indsuf>.s for structure    */
/*							 and  <indexname>.<indsuf>.v for vectors	  */

#include "def.h"
/* #define DEBUG        
#define DEBUG2       
#define DEBUG3  
#define PHRASEDEBUG 
#define PHRASEDEBUGWRITE */

extern int seqlen[MAXVOC];
extern int docwords[MAXVOC];
extern int disaster;

int
domerge(int dowhat, int thislevel, int thishigh, int nextlevel, int nexthigh, char *finalindex,
 		char *indsuf, int docs, char *vocab)
{
    char	gram[200][GRAMLEN+1], tempfile[BUFLEN], lowgram[GRAMLEN+1], lastgram[GRAMLEN+1], lastnextword[GRAMLEN+1];
    char	nextword[200][GRAMLEN+1], lownextword[GRAMLEN+1];
    int		i, j, lowgramno[200], x,  count, tmp, tempint, lownextwordno[200], y, q, jcount[200];
    int		kaput = FALSE, virgin = TRUE, stonkered = FALSE;
    BITVEC	vp[90], vp2, tmpvec;
    int		ret[90], smallest, shittodo, lowvp;
    FILE	*fp[90], *fopen(), *structure, *vectors, *tempfp;
	long	vectoroff = 0, lastvectoroff = 0;
	char	temp[GRAMLEN+1];
	int		gramlen, nextwordlen, nextwordcount = 0;
	int		reload[200], reloadnextword[200];
	int		grams = 0;
	int		howmanydocs = 0;
	int		last, last_seqno;
	long	b_offset, b_seqno;

	strncpy(lastgram, NOTAGRAM, GRAMLEN);
	strncpy(lastnextword, NOTAGRAM, GRAMLEN);	
	vectoroff = 0;

#ifdef PHRASEDEBUG
	printf("\n+=+=+=+\nWelcome to DOMERGE, the function\n+=+=+=+\n");
	fflush(NULL);
#endif	

	/* Open all the tempfiles for reading... */
	for (i=0;i<thishigh;i++)
	{
		sprintf(tempfile, "%s.%d.%d.%s", vocab, thislevel, i, indsuf);
		if( ( fp[i] = fopen(tempfile, "r") ) == NULL )
    	{
			fprintf(stderr, "Can't open %s for reading.\n", tempfile);
			exit(1);
		}
	}

	/* HEW - at some stage replace the intvec/freevec calls with a single initvec */
	/* freevec call and resetvecs inbetween */
	initvec(&vp2, BIGVECLEN );
		
	/* Now open the search structure and list files for writing */
	if (dowhat == PARTIAL)
	{
		sprintf(tempfile, "%s.%d.%d.%s", vocab, nextlevel, nexthigh, indsuf);
		if( ( tempfp = fopen(tempfile, "w") ) == NULL )
    	{
			fprintf(stderr, "Can't open %s for writing.\n", tempfile);
			exit(1);
		}
	} else
	{
		/* Initialise the golomb decoding hash table */
		initgolhash();

		/* Now open the search structure and list files for writing */
		sprintf(tempfile, "%s.%s", finalindex, "s");
		if( ( structure = fopen(tempfile, "w") ) == NULL )
    	{
			fprintf(stderr, "Can't open %s for writing.\n", tempfile);
			exit(1);
		}
	
		sprintf(tempfile, "%s.%s", finalindex, "v");    
		if( ( vectors = fopen(tempfile, "w") ) == NULL )
		{
			fprintf(stderr, "Can't open %s for writing.\n", tempfile);
			exit(1);
		}	
	}

	while (!kaput)
	{
#ifdef PHRASEDEBUG
		if (dowhat != PARTIAL)
		{
			printf("kaput loop\n");
			fflush(NULL);
		}
#endif			
		kaput = TRUE;
		strncpy(lowgram, NOTAGRAM, GRAMLEN);
		x = -1;
			
		/* So, this loop reloads any gram used up with the next gram in the file */
		/* It also finds the lowest gram out of all the files, which could be in a */
		/* few files (in which case record what files have it) */		
		for(j=0;j<thishigh;j++)
		{

			/* If this is the first go, load in the "0" that marks the start of a new list */
			if (virgin)
				vbyteread(fp[j]);

			/* Prime the gram array, so that all files will load a gram into their buffers */
			/* If it's the first time or this gram was written last time, load a new gram */				
			if (virgin || reload[j] == TRUE)	
			{
				if((gramlen = vbyteread(fp[j])) != -1)
				{				
					fread(&gram[j][0], sizeof(char), gramlen, fp[j]);
				    kaput = FALSE;
				    gram[j][gramlen] = '\0';
#ifdef PHRASEDEBUG
					printf("new word: *%s* (%d) from fp: %d (virgin: %d, reload[j]: %d)\n", gram[j], gramlen, j, virgin, reload[j]);
					fflush(stdout);
#endif					
			    	reload[j] = FALSE;	
				}
				else
				{
					strncpy(gram[j], NOTAGRAM, GRAMLEN);
#ifdef PHRASEDEBUG
					printf("Run out words in file %d\n", j);
					fflush(stdout);
#endif					
					continue;
				}	
			}	
	
			/* Is this uniquely a new lowest gram ? If so, reset lowgram counter */
			if (strcmp(gram[j], lowgram) < 0)
			{
				x = 0;
#ifdef PHRASEDEBUG
				printf("\n----\nUniquely lowgram, setting x to 0\n");
				fflush(stdout);
#endif					
			}	
	
			/* Is this a lowgram (can be new or the same as another...) */
			if (strcmp(gram[j], lowgram) <= 0 && strcmp(gram[j], NOTAGRAM) != 0)
			{
#ifdef PHRASEDEBUG
				printf("new lowgram: *%s*\n", gram[j]);
				fflush(stdout);
#endif					
				/* Store the file no. containing this lowgram */
				lowgramno[x++] = j;
				/* store the lowgram for comparison, etc. */
				strcpy(lowgram, &gram[j][0]);
				kaput = FALSE;
			}
		}

#ifdef PHRASEDEBUG
					printf("lowword: *%s* in %d files\n", lowgram, x);
					fflush(stdout);
#endif					



		/* Go through all the files that have the lowgram and get their vectors */
		/* Put the vector info into a single vector called vp2 */
		smallest = docs + 1;
		
		/* Ensure that the x files load a nextword */
		for (i=0;i<x;i++) reloadnextword[i] = TRUE;

		stonkered = FALSE;

#ifdef PHRASEDEBUG
		/* Process x files (all the files with the lowgram) */
		printf("\n\n===========\n");
		for (j=0; j<thishigh; j++)
			printf("Current word %s in file %d\n", gram[j], j);
#endif

		/* This processes all lists of nextwords from the x files */
		while (!stonkered)
		{
#ifdef PHRASEDEBUG
			printf("stonkered loop\n");
			fflush(stdout);
#endif					
				
			stonkered = TRUE;

			strncpy(lownextword, NOTAGRAM, GRAMLEN);
			y = -1;

			/* Process x files (all the files with the lowgram) */
			for (j=0; j<x; j++)
			{
#ifdef PHRASEDEBUG
			printf("stonkered j loop: %d\n", j);
			fflush(stdout);
#endif					

				if (reloadnextword[j] == TRUE)	
				{
#ifdef PHRASEDEBUG
					printf("reloadnextword j: %d from file %d\n", j, lowgramno[j]);
					fflush(stdout);
#endif					
					if((q = vbyteread(fp[lowgramno[j]])) > 0)
					{				
						nextwordlen = vbyteread(fp[lowgramno[j]]);						
#ifdef PHRASEDEBUG
						printf("nextword count: %d nextwordlen: %d\n", q, nextwordlen);
						fflush(stdout);
#endif					
						fread(&nextword[j][0], sizeof(char), nextwordlen, fp[lowgramno[j]]);
						stonkered = FALSE;
						nextword[j][nextwordlen] = '\0';
			    		reloadnextword[j] = FALSE;	
#ifdef PHRASEDEBUG
						printf("new nextword: *%s* (%d)\n", nextword[j], nextwordlen);
						fflush(stdout);
#endif					
					}
					else
					{
#ifdef PHRASEDEBUG
						printf("vbyteread says no more nextwords for this gram\n");
						fflush(stdout);
#endif					
						strncpy(nextword[j], NOTAGRAM, GRAMLEN);
						reload[lowgramno[j]] = TRUE;
						reloadnextword[j] = FALSE;
						continue;
					}	
				}	
	
				/* Is this uniquely a new lowest gram ? If so, reset lowgram counter */
				if (strcmp(nextword[j], lownextword) < 0)
					y = 0;
	
				/* Is this a lowgram (can be new or the same as another...) */
				if (strcmp(nextword[j], lownextword) <= 0 && strcmp(nextword[j], NOTAGRAM) != 0)
				{
					stonkered = FALSE;
					/* Store the file no. containing this lowgram */
					jcount[y] = j;
					lownextwordno[y++] = lowgramno[j];
					/* store the lowgram for comparison, etc. */
					strcpy(lownextword, &nextword[j][0]);
#ifdef PHRASEDEBUG
					printf("There are now %d lownextwords and this one (%s) is in file %d\n", y, lownextword, lowgramno[j]);
					fflush(stdout);
#endif					
				}
			}	/* for (j) */


			last_seqno = 0;

#ifdef PHRASEDEBUG
			/* Process x files (all the files with the lowgram) */
			for (j=0; j<x; j++)
				printf("Current nextword %s in file %d\n", nextword[j], lowgramno[j]);
#endif				

			/* Howmanydocs records the number of docs in which the gram/nextword occurs (for stopping) */
			howmanydocs = 0;

			/* Ok, now load the vectors in the file(s) with the lowest nextwords */
			/* and then process the vector to completion */
			for (q=0;q<y;q++)
			{
#ifdef PHRASEDEBUG
				printf("\n\n+++++++\nReading vector from file %d\n", lownextwordno[q]);
				fflush(stdout);
#endif					
				tmp = vbyteread(fp[lownextwordno[q]]);
	
				howmanydocs += tmp;
				if( readvec(&vp[q], fp[lownextwordno[q]]) < 0 )
				{
					fprintf(stderr, "File abnormally terminated.\n"); 
					exit(1);
				}

				resetvec(&vp[q]);

				ret[q] = getrunlen(&vp[q]);

#ifdef PHRASEDEBUG
				printf("ret[q]: %d q:%d is smallest\n", ret[q], q);
				fflush(stdout);
#endif					
				lowvp = q;
				smallest = ret[q];
				/* Prime this file to be reloaded on the next file load loop */
				reloadnextword[jcount[q]] = TRUE;

#ifdef PHRASEDEBUG
				printf("y: %d reloadnextword from file #: %d stonkered: %d\n", y, lownextwordno[q], stonkered);
				printf("lowvp: %d ret[q]: %d smallest: %d\n", lowvp, ret[q], smallest);
				fflush(stdout);
#endif					
				
			}

			/* Calculate the b parameter for Golomb coding of seq #'s */
			if (dowhat != PARTIAL)
			{
				/* This b_seqno models the average GAP between offsets, so we */
				/* store the DIFFERENCES later on, NOT the raw offsets */
				b_seqno = (long) (0.69 * ((double) docs / (double) howmanydocs)); 
	
				/* HEW bugfix */
				if (b_seqno < 1) b_seqno = 1;

#ifdef DEBUG2
				printf("lowgram: %s docs: %d howmany: %d b: %d\n", lowgram, docs, howmanydocs, b_seqno); 
#endif
			}	

			for (q=0;q<y;q++)
			{
				lowvp = q;
				smallest = ret[q];

				shittodo = TRUE;
				while(shittodo && strcmp(lowgram, NOTAGRAM) != 0 && strcmp(lownextword, NOTAGRAM) != 0)
				{
					if (dowhat == PARTIAL)
					{
						if( putrunlen(&vp2, ret[lowvp]) == 0 ) printf("Sequence %d repeated, y is: %d\n", ret[lowvp], y);
							count = getgamma(&vp[lowvp]);
#ifdef DEBUG
							printf("\ngram: %s ", lowgram);
							printf("ret: %d count: %d\n", ret[lowvp], count);
#endif
							/* write the count out to the vector */
							putgamma(&vp2, count);
	    	
				    		for(j=0; j<count; j++)
							{
    							tmp = getdelta(&vp[lowvp]);

#ifdef DEBUG
								printf("gotdelta: %d", tmp);
#endif						       
								if (tmp < 0)
				    			{
					       			printf("\n Panic getting: %d Count is %d and delta went -1. Value was: %d", ret, count, tmp);
								    exit(1);
				    			}
	    			   
					    		putdelta(&vp2, tmp);
							}
#ifdef DEBUG
							printf("\n");
#endif						       
						} else /* FINAL merge */
						{

							last = 0;
#ifdef DEBUG3
							printf("putting: %d (as a diff of %d when last was %d) with b: %d\n", ret[lowvp], ret[lowvp]-last_seqno, last_seqno, b_seqno);
							fflush(NULL);
#endif	
							if (ret[lowvp]-last_seqno < 0)
							{
								fprintf(stdout, "ret[lowvp]-last_seqno is %d (%d, %d)\n", ret[lowvp], last_seqno,b_seqno);
								disaster = TRUE;
								break;
							}

							putgolomb(&vp2, ret[lowvp]-last_seqno, b_seqno); 

							if (disaster == TRUE)
							{
								fprintf(stdout, "ret[lowvp]-last_seqno is %d (%d, %d, %d)\n", ret[lowvp], last_seqno, b_seqno);
								disaster = TRUE;
								break;
							}

							last_seqno = ret[lowvp];
						
							count = getgamma(&vp[lowvp]);
#ifdef DEBUG3
							printf("\ngram: %s ", lowgram);
							printf("ret: %d count: %d\n", ret[lowvp], count);
#endif
							putgamma(&vp2, count);

							if (disaster == TRUE)
							{
								fprintf(stdout, "putgamma is %d\n", count);
								disaster = TRUE;
								break;
							}
	    	
							/* Work out b constant for golomb coding offsets */
							/* Again, this is the average DIFFERENCE, so we store DIFFs */
							b_offset = (long) (0.69 * ((double)docwords[ret[lowvp]] / (double) count));
							if (b_offset < 1)
							{
								fprintf(stdout, "b_offset is %d (%d, %d, %d, %d)\n", b_offset, (double)docwords[ret[lowvp]], (double) count, ret[lowvp], lowvp);
								disaster = TRUE;
								break;
							}

#ifdef DEBUG3
							if (b_offset < 1)
							{
								printf("\ngram: %s ", lowgram);
								printf("b_offset went small: %d. docwords[ret[lowvp]]: %d, count: %d, ret[lowvp]: %d\n", b_offset, docwords[ret[lowvp]], count, ret[lowvp]);
								exit(1);
							}

							printf("b_offset: %d. docwords[ret[lowvp]]: %d, count: %d, ret[lowvp]: %d\n", b_offset, docwords[ret[lowvp]], count, ret[lowvp]);
							fflush(NULL);
#endif
					    	for(j=0; j<count; j++)
							{
    							last = getdelta(&vp[lowvp]);
#ifdef DEBUG3
	    						printf("last: %d\n", last);
#endif    					
					    		putgolomb(&vp2, last, b_offset);
								if (disaster == TRUE)
								{
									fprintf(stdout, "last is %d (%d)\n", last, b_offset);
									disaster = TRUE;
									break;
								}
					    	}	

						} /* if partial */

						if ((ret[lowvp] = getrunlen(&vp[lowvp])) <= 0)
							shittodo = FALSE;

					}  /* while (shittodo)  */

			} /* for (q) */



			if (strcmp(lowgram, NOTAGRAM) != 0 && strcmp(lownextword, NOTAGRAM) != 0)		
			{
#ifdef PHRASEDEBUG
			printf("There are %d documents with %s+%s\n", howmanydocs, lowgram, lownextword);
			fflush(NULL);
#endif			
				/* Pad out the vector prior to writing */
				if (disaster == FALSE)
					padvec(&vp2);		 
				if (disaster == TRUE)
				{
					fprintf(stdout, "Got disaster on %s. moving on to next gram\n", lowgram);
					disaster = FALSE;
				}
				else
				{	
						if (dowhat == PARTIAL)
						{
							if (strcmp(lowgram, lastgram) !=0)
							{
								vbytewrite(0, tempfp);
								vbytewrite(strlen(lowgram), tempfp);
								fwrite(lowgram, sizeof(char), strlen(lowgram), tempfp);
								strcpy(lastgram, lowgram);
								nextwordcount = 0;
							}

							vbytewrite(++nextwordcount, tempfp);
				
							vbytewrite(strlen(lownextword), tempfp);
	
							fwrite(lownextword, sizeof(char), strlen(lownextword), tempfp);
	
							/* Write the count of sequnces containing the gram/nextword combination into the tempfile */
							vbytewrite(howmanydocs, tempfp);

							/* save the gram for next time */

							strcpy(lastgram, lowgram);
							strcpy(lastnextword, NOTAGRAM);
							/* save the gram for next time */
							strcpy(lastnextword, lownextword);						

							/* Write the vector length, followed by the vector into the vector file */
							fwrite(&vp2.len, sizeof(int), 1, tempfp);
							tempint = (vp2.len) / 8 + 1;
			    			fwrite(vp2.vector, sizeof(char), tempint, tempfp);
						} else
						{
							/* count through the gram and the lastgram until they differ */
							if (strcmp(lowgram, lastgram) != 0)
							{
								/* Separator */
								vbytewrite(0, structure);
								grams++;
								for(i=0;lowgram[i] == lastgram[i];i++);
									/* do nothing */
								/* Write the lowgram length */
								vbytewrite(strlen(lowgram), structure);
								/* Write the count for the front coded gram into the structure file */
								vbytewrite(strlen(lowgram)-i, structure);
								/* Write the bit we need of the gram */
								fwrite(&lowgram[i], sizeof(char), strlen(lowgram)-i, structure);
								/* save the gram for next time */
								strcpy(lastgram, lowgram);
								strcpy(lastnextword, NOTAGRAM);
								nextwordcount = 0;
								lastvectoroff = 0;
#ifdef	PHRASEDEBUGWRITE
								printf("---------\nnew gram: %s (wrote %d, %s)\n", lowgram, strlen(lowgram)-i, &lowgram[i]);
#endif							
							}

							vbytewrite(++nextwordcount, structure);

							for(i=0;lownextword[i] == lastnextword[i];i++);
								/* do nothing */
							/* Write the nextword length */
							vbytewrite(strlen(lownextword), structure);
							/* Write the count for the front coded nextword into the structure file */
							vbytewrite(strlen(lownextword)-i, structure);
							/* Write the bit we need of the gram */
							fwrite(&lownextword[i], sizeof(char), strlen(lownextword)-i, structure);
							/* save the gram for next time */
							strcpy(lastnextword, lownextword);

#ifdef	PHRASEDEBUGWRITE
							printf("nextword: %s (wrote %d, %s)\n", lownextword, strlen(lownextword)-i, &lownextword[i]);
#endif

							/* Save the vector offset difference */
							i = (int) vectoroff - lastvectoroff;
							vbytewrite(i, structure); 
							lastvectoroff = vectoroff;									
	
							/* Write the number of sequences which contain the gram */
							vbytewrite(howmanydocs, structure);

#ifdef DEBUG3
							printf("%s %d\n", lowgram, i);
#endif
							/* Write the vector length, followed by the vector into the vector file */
							vectoroff += vbytewrite(vp2.len, vectors);
							tempint = (vp2.len) / 8 + 1;
		    				vectoroff += (fwrite(vp2.vector, sizeof(char), tempint, vectors) * sizeof(char));
#ifdef REPORT_LIST_LENGTH
							printf("%s %d\n", lowgram, vectoroff - lastvectoroff);
#endif				
#ifdef DEBUG3
							printf("Wrote vectors\n");
#endif
						} /* if (partial) else */
					} /* if the gram and nextword exist */
				} /* if (!disaster) */
		
				virgin = false;	
				for(i=0;i<y;i++)
					freevec(&vp[i]);
				freevec(&vp2);
				initvec(&vp2, BIGVECLEN); 
			} /* while (stonkered) */
	} /* while (!kaput) */

	freevec(&vp2);
    
    /* Close all the tempfiles and the two newies */
	for (i=0;i<thishigh;i++)
	{
		fclose(fp[i]);
		sprintf(tempfile, "%s.%d.%d.%s", vocab, thislevel, i, indsuf);
		unlink(tempfile);
	}

	if (dowhat == PARTIAL)
		fclose(tempfp);
	else
	{
		fclose(structure);
		fclose(vectors);
	}	
	return(grams);	
}



/* Merge indexes */
int
mergeindex(char *finalindex, char *indsuf, int high[PYRAMID_SIZE], int docs,
           char *vocab)
{

	int	toplevel, k, grams;

	/* Now merge everthing until there's only one level left */
	for(k=0;k<(PYRAMID_SIZE-1);k++)
		if (high[k] > 0 && high[k+1] != 0)
		{
			/* Note the high[k]-1 is for the fact that the counter is one ahead */
			/* of the actual number of files. */
			domerge(PARTIAL, k, high[k], k+1, high[k+1], finalindex,
					indsuf, docs, vocab);	
			/* And increment the higher level... */
			high[k+1]++;
		}
	
	/* Now find the top most level */
	for(k=0;k<PYRAMID_SIZE;k++)
		if (high[k] != 0) toplevel = k;

	/* Note the high[toplevel]-1 is for the fact that the counter is one ahead */
	/* of the actual number of files. */
	grams = domerge(FULL, toplevel, high[toplevel], 0, 0, finalindex,
		            indsuf, docs, vocab);

	return (grams);
}

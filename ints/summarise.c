#include <stdio.h>
#include "wordhash.h"
#include "util.h"
#include "docno.h"
#include "vec.h"


#define MAXTERMS 50
#define MAXDOCS 10000
#define SHOWFRAGS 3

int *maparray;
int word[MAXTERMS];
int terms;
int documents[MAXDOCS];

typedef struct fragments {
  int fragment[MED];
  float score;
  int length;
} FRAGREC;

/* internal function to compare sentence numbers */
static int number_cmp(const void *one, const void *two) 
{
    const int *a = one, *b = two;

    if ((*a) < (*b)) 
    {
        return -1;
    } else if ((*a) > (*b)) {
        return 1;
    } else {
        return 0;
    }
}

int
loadquery(FILE *queryfp)
{
  WORDHASHREC *tmpwordhashnode;
  DOCNOHASHREC *tmpdocnohashnode;
  char tempbuf[128];
  char buffer[MAXLINE];
  int index = 0, x, y, z, w, words, docs, len;

  // Read a query line
  if (fgets(buffer, MAXLINE, queryfp) == NULL)
    return -1;
    
  len = strlen(buffer);
  
  // Extract the number of query terms
  for(x=0;buffer[x] != ' ' && x < len;x++)
    tempbuf[x] = buffer[x];
  tempbuf[x] = '\0';
  terms = atoi(tempbuf);

//    printf("terms: %d\n", terms);

  // Now, get the terms
  for(y=0;y<terms;y++)
  {
    for(z=0,x++;buffer[x] != ' ';x++,z++)
      tempbuf[z] = buffer[x];
    tempbuf[z] = '\0';
    // Convert the word to its code
//      printf("word: *%s*\n", tempbuf);
    tmpwordhashnode = wordhashsearch(tempbuf, wordtable);
    if (tmpwordhashnode != NULL)
      word[y] = tmpwordhashnode->number;
  }

  // Now, get the number of TREC documents
  for(z=0,x++;buffer[x] != ' ' && x < len;x++,z++)
    tempbuf[z] = buffer[x];
  tempbuf[z] = '\0';
  docs = atoi(tempbuf);

  // Now, get the TREC doc ids
  for(y=0;y<docs;y++)
  {
    for(z=0,x++;buffer[x] != ' ' && buffer[x] != '\n' ;x++,z++)
      tempbuf[z] = buffer[x];
    tempbuf[z] = '\0'; 
//      printf("doc: *%s*\n", tempbuf);
    // Convert the TREC doc id to its document number
    tmpdocnohashnode = docnohashsearch(tempbuf, docnotable);
    if (tmpdocnohashnode == NULL)
    {
      fprintf(stderr, "TREC doc %s isn't in the collection.\n", tempbuf);
      documents[y] = 0;
    }
    else 
      documents[y] = tmpdocnohashnode->docno;
  }

  // Sort doc numbers into order for disk retrieval (assumes the docids map to disk positions!) */
  qsort(documents, docs, sizeof (int *), number_cmp);
  
  return docs;
}


void
summarise(char *vocabfile, int docno, FILE *docfp, FILE *mapfp, FILE *queryfp)
{
  char tempbuf[128];
  FRAGREC fragments[SML];
  float smlscr;
  int docs, v, w, x, y, z, fragcount, fragpos, hits, frag[SHOWFRAGS], smallest;
  BITVEC vp;

  docs = loadquery(queryfp);
  
  while (docs != -1)
  {
    // Get the documents
    for(x=0;x<docs;x++)
    {
      fseek(docfp, maparray[documents[x]], SEEK_SET);
      words = vbyteread(docfp);
      vbytereadvec(&vp, docfp);
      AlignVbyteRead(&vp); /* byte-align the vbytes */

      fragcount = fragpos = hits = 0;
      for(y=0;y<words && fragcount < SML - 1;y++)
      {
        tempbuf[0] = '\0';
        // Get the punctuation/capcode
        w = getvbyte(&vp);

        // Mask off the capitalisation bits
        z = w & (int) (0x3f);

        // Fragment ending punctuation?
        if (z < 12 || fragpos > MED)
        {
          // Does the frag have a hit? If so, save it
          if (hits > 0)
          {
            fragments[fragcount].score = ((float) hits / (float) fragpos);
            fragments[fragcount].length = fragpos;
            fragcount++;
          }
          fragments[fragcount].score = 0;
          fragpos = 0;
          hits = 0;
        }
        // Get the word       
        v = getvbyte(&vp);

        // Store the word and punctuation
        fragments[fragcount].fragment[fragpos++] = w;
        fragments[fragcount].fragment[fragpos++] = v;

        // Check if the word is in the query
        // Probably a cheaper way of doing this, but it's only int comparison...
        for(w=0;w<terms;w++)
          if (word[w] == v)
            hits++;
      }

      // now collect the best SHOWFRAGS fragments (maybe 3 or 4 or something small)
      // This should be a heap, but it's probably fine for small numbers of fragments
      for(y=0;y<SHOWFRAGS;y++)
        frag[y] = -1;
      
      for(y=0;y<fragcount;y++)
        if (fragments[y].score > 0)
        {
          // If it's not full, insert it regardless of score
          if (frag[0] == -1)        
            for(w=SHOWFRAGS-1;w>=0;w--)
            { 
              if(frag[w] == -1)
              {
//                printf("Inserted %d\n", w);
                frag[w] = y;
                break;
              }
            }
          else
          {
            // A value of 1 is the max fragment score
            smlscr = 2.0;

            // Find the smallest in the list
            for(w=0;w<SHOWFRAGS;w++)
              if (fragments[w].score < smlscr)
              {
                smallest = w;
//                printf("Smallest is %d\n", smallest);
                smlscr = fragments[w].score;
              }
              
            // Check if the new frag > sml
            if (fragments[y].score > fragments[smallest].score)
              frag[smallest] = y;
          }
        }

      printf("\ndocno: %d", documents[x]);
      for(y=0;y<SHOWFRAGS;y++)
        if (frag[y] != -1)
        {
          printf("\n... ");
          for(z=0;z<fragments[frag[y]].length;z+=2)
          {
            // printf("punct code: %d\n", w);           
            punctuate(tempbuf, fragments[frag[y]].fragment[z]);
            printf("%s", tempbuf);

            // Get the word       
            strcpy(tempbuf, wordarray[fragments[frag[y]].fragment[z+1]]->word);
            capitalise(tempbuf, fragments[frag[y]].fragment[z]);
            printf("%s", tempbuf);
          }
          printf("...");           
        }
    }
    docs = loadquery(queryfp);
  }
}


main(int argc, char *argv[])
{
  char *buf, vocabfile[MED], queryfile[MED];
  char tempbuf[128];
  int pos = 0, x = 0, docs;
  BITVEC vp;
  FILE *docfp, *mapfp, *wordfp, *docnofp, *queryfp;

restart:
	    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
	    {
			strcpy(vocabfile, argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }

	    if( argc >= 3 && strcmp(argv[1], "-q") == 0 )
	    {
			strcpy(queryfile, argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }
	    
	    if( argc > 1 )
	    {
			fprintf(stderr, "Usage: summarise -v vocab -q queries\n");
			exit(1);
	    }

  sprintf(tempbuf, "%s.doc", vocabfile);
  
  if( ( docfp = fopen(tempbuf, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open compressed doc file: %s\n", tempbuf);
    exit(1);
  }

  sprintf(tempbuf, "%s.map", vocabfile);
  
  if( ( mapfp = fopen(tempbuf, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open map file: %s\n", tempbuf);
    exit(1);
  }

  sprintf(tempbuf, "%s.words", vocabfile);
  
  if( ( wordfp = fopen(tempbuf, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open words file: %s\n", tempbuf);
    exit(1);
  }

  sprintf(tempbuf, "%s.docnos", vocabfile);
  
  if( ( docnofp = fopen(tempbuf, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open docnos file: %s\n", tempbuf);
    exit(1);
  }

  if( ( queryfp = fopen(queryfile, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open queries file: %s\n", queryfile);
    exit(1);
  }

  wordtable = createwordtable();  
  docnotable = createdocnotable();  

  printf("Loading docnos...\n");
  docs = loaddocno(docnotable, docnofp);
  printf("Done!\n");

  printf("Loading words...\n");
  loadwords(wordtable, wordfp);
  printf("Done!\n");

  printf("Loading mapping file...\n");
  maparray = (unsigned int *) malloc(sizeof(unsigned int) * docs + 1);
  while (!feof(mapfp))
  {
    pos += vbyteread(mapfp);
    maparray[x++] = pos;    
  }  
  printf("Done!\n");

  /* Now, read the queries and documents. Produce output. */
  summarise(vocabfile, docs, docfp, mapfp, queryfp);

  fclose(queryfp);
  fclose(docnofp);
  fclose(wordfp);
  fclose(mapfp);
  fclose(docfp);
}

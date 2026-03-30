#include <stdio.h>
#include "util.h"
#include "docno.h"

#define MAXTERMS 50
#define MAXDOCS 10000

int *maparray;
char word[MAXTERMS][SML];
int documents[MAXDOCS];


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
  DOCNOHASHREC *tmpdocnohashnode;
  char tempbuf[128];
  char buffer[MAXLINE];
  int index = 0, x, y, z, w, words, docs, terms, len;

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
    strcpy(word[y], tempbuf);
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
  char buffer[LGE];
  int docs, x, len;

  docs = loadquery(queryfp);

  while (docs != -1)
  {
    // Get the documents, print them out
    for(x=0;x<docs;x++)
    {
      len = maparray[documents[x]+1] - maparray[documents[x]];
      fseek(docfp, maparray[documents[x]], SEEK_SET);
      fread(buffer, sizeof(char), len, docfp);
      printf("%s\n", buffer);
    }
    docs = loadquery(queryfp);
  }
}


main(int argc, char *argv[])
{
  char *buf, vocabfile[MED], queryfile[MED];
  char tempbuf[128];
  int pos = 0, x = 0, docs;
  FILE *docfp, *mapfp, *docnofp, *queryfp;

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

  sprintf(tempbuf, "%s.parsed.doc", vocabfile);
  
  if( ( docfp = fopen(tempbuf, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open compressed doc file: %s\n", tempbuf);
    exit(1);
  }

  sprintf(tempbuf, "%s.parsed.map", vocabfile);
  
  if( ( mapfp = fopen(tempbuf, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open map file: %s\n", tempbuf);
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

  docnotable = createdocnotable();  

  printf("Loading docnos...\n");
  docs = loaddocno(docnotable, docnofp);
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
  fclose(mapfp);
  fclose(docfp);
}

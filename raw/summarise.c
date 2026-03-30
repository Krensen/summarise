#include <stdio.h>
#include "util.h"
#include "docno.h"
#include "readdoc.h"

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
processdoc(char *buffer, int len)
{
  int count = 0, x, space, nonspace, output = 0;
  int wordpos = 0, nonwordpos = 0, index=0, pos, templen;
  char word[MAXLINE], lookup[MAXLINE], nonword[MAXLINE];
  char c, last;
  char punct[MAXLINE];

  if (index < len)
    c = buffer[index++];
  else
    goto finished;  

  readingword:
//    printf("reading word %c\n", c);
    
    if (strchr(endwordpunctuation, c) != NULL)
    {
      if (wordpos != 0)
      {
           // Signal that output has occurred
           output = 1;
         
           word[wordpos] = '\0';

//         printf("word: %s\n", word);
//         printf("nonword: %s\n", nonword);

         // Is it actually punctuation?
         if (last == '&' && c == ';')
         {
           entity(word, &c);
           // Have we stored the & before the entity? If so, replace with code
           if (nonwordpos > 0)
           {
             nonword[nonwordpos - 1] = c;
             nonwordpos--;
           }
           // Zap this not-really-a-word
           wordpos = count = 0;
           goto notreadingword;
         }

         // It's really a word...         
         last = c;

         // Clean up the nonword
         
         punct[0] = '\0';

         templen = strlen(nonword);

         // Convert multiple consecutive whitespace into a space
         space = pos = 0;
         for(x=0;x<templen;x++)
         {
           if (strchr(whitespace, nonword[x]))
           {
             if (space == 0)
               punct[pos++] = ' ';  
             space = 1;
           }
           else
           {
             punct[pos++] = nonword[x];
             space = 0;
           }
         }
         punct[pos] = '\0';

         printf("%s%s", punct, word);
         wordpos = 0;
      }
      count = 0;
      nonwordpos = 0;
      goto notreadingword;
    }
          
    if (count++ > SML)
      goto lost;

    word[wordpos++] = c;

    if (index < len)
      c = buffer[index++];
    else
      goto finished;  

    goto readingword;
      
  notreadingword:
//    printf("not reading word %c\n", c);
    if (c == '<')
      goto intag;    

    if (c < 48 || (c > 57 && c < 65) || (c > 90 && c < 97) || c  > 122)
    {
      nonword[nonwordpos++] = c;
      last = c;
      if (index < len)
        c = buffer[index++];
      else
        goto finished;  

      goto notreadingword;
    }
    
    count = 0;

    nonword[nonwordpos] = '\0';

    goto readingword;

  intag:
    word[wordpos++] = c;

    if (index < len)
      c = buffer[index++];
    else
      goto finished;  

    if (c == '>')
    {
      word[wordpos++] = c;
      word[wordpos] = '\0';

      if (scmp(word, "</DOC>\0") == 0)
        goto finished;      

      // Has any output been produced for this doc?
      if (output == 1)
        // Yes, so check if this tag should be converted to punctuation
        punctuatetag(nonword, word, &nonwordpos);
      
      nonword[nonwordpos] = '\0';
      wordpos = 0;
      count = 0;

      if (index < len)
        c = buffer[index++];
      else
        goto finished;  

      last = c;

      goto notreadingword;
    }
    
    if (count++ > MED)
      goto lost;

    goto intag;      

  lost:
//    printf("lost %c\n", c);
    if (!findtag(buffer, &index, "</DOC>\0", LGE, NULL))    
      goto abort;
    else
      goto finished;
      
  finished:
//    printf("finished");
    return 1;
    
  abort:
//    printf("aborted");
    return 0;

  panic:
//    printf("File reading stopped\n");
    return -1;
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
  char buffer[MAXLINE];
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
      buffer[len] = '\0';
      printf("\ndoc: %d\n", documents[x]);
      processdoc(buffer, len);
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

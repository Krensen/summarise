#include "util.h"
#include "docno.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

DOCNOHASHREC **createdocnotable()
{
  DOCNOHASHREC **table;
  int x;
  
  table = (DOCNOHASHREC **) malloc (tsize * sizeof(DOCNOHASHREC *));

  for(x=0;x<tsize;x++)
    table[x] = NULL;

  return (table);
}

void docnohashinsert(char *word, DOCNOHASHREC **table, int docno)
{
  DOCNOHASHREC *temp;
  unsigned int slot;

  slot = hughhash(word, tsize);

  /* slot empty? */
  if (table[slot] == NULL)
  {

    temp = (DOCNOHASHREC *) malloc(sizeof(DOCNOHASHREC));
    temp->word = (char *) malloc(sizeof(char) * (strlen(word) + 1));
    strcpy(temp->word, word);
    if (docno == NULL)
      temp->docno = documentnumber++;
    else
      temp->docno = docno;
    temp->next = (DOCNOHASHREC *) NULL;
    table[slot] = temp;
  }
  else
  /* slot not empty */
  {
    for(temp=table[slot]; temp != NULL && scmp(word, temp->word) != 0; temp = temp->next);

    /* found the node? */
    if (temp != NULL)
    {
      fprintf(stderr, "Found a duplicate DOCNO: %s %s\n", word, temp->word);
      exit(1);
    } 
    else
    {
      temp = (DOCNOHASHREC *) malloc(sizeof(DOCNOHASHREC));
      temp->word = (char *) malloc(sizeof(char) * (strlen(word) + 1));
      strcpy(temp->word, word);
      if (docno == NULL)
        temp->docno = documentnumber++;
      else
        temp->docno = docno;
      temp->next = table[slot];
      table[slot] = temp;
    }
  }
}

DOCNOHASHREC *docnohashsearch(char *word, DOCNOHASHREC **table)
{
  DOCNOHASHREC *temp;
  unsigned int slot;

  slot = hughhash(word, tsize);

  /* slot empty? */
  if (table[slot] == NULL)
    return NULL;
  else
  /* slot not empty */
  {
    for(temp=table[slot]; temp != NULL && scmp(word, temp->word) != 0; temp = temp->next);

    /* found the node? */
    if (temp != NULL)
      return temp;
    else
     return NULL;
  }
}


void dumpdocno(DOCNOHASHREC **table, char *filename, int docs)
{
  DOCNOHASHREC *temp;
  char tempbuf[MED];
  FILE *fp;
  int x, len;

  sprintf(tempbuf, "%s.docnos", filename);
  
  if( ( fp = fopen(tempbuf, "w") ) == NULL )
  {
    fprintf(stderr, "Can't open docnos file: %s\n", tempbuf);
    exit(1);
  }

  vbytewrite(docs, fp);

  for(x=0;x<tsize;x++)
    for(temp=table[x]; temp != NULL ; temp=temp->next)
    {
      len = strlen(temp->word);
      vbytewrite(len, fp);
      fwrite(temp->word, sizeof(char), len, fp);
      vbytewrite(temp->docno, fp);
//      printf("docno: %d\n", temp->docno); fflush(NULL);
    }
}

int loaddocno(DOCNOHASHREC **table, FILE *fp)
{
  char tempbuf[MED];
  int len, docs = 0, x, y;

  docs = vbyteread(fp);

  for(y=0;y<docs;y++)
  {
    len = vbyteread(fp);
    fread(tempbuf, sizeof(char), len, fp);
    tempbuf[len] = '\0';
    x = vbyteread(fp);
    docnohashinsert(tempbuf, table, x);
//      printf("docno: %d docid: %s\n", x, tempbuf); fflush(NULL);
  }
  return docs;
}

#include "util.h"
#include "wordhash.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

WORDHASHREC **createwordtable()
{
  WORDHASHREC **table;
  int x;
  
  table = (WORDHASHREC **) malloc (tsize * sizeof(WORDHASHREC *));

  for(x=0;x<tsize;x++)
    table[x] = NULL;

  return (table);
}

WORDHASHREC *wordhashinsert(char *word, WORDHASHREC **table, int number)
{
  WORDHASHREC *temp;
  unsigned int slot;

  slot = hughhash(word, tsize);

  words++;

  /* slot empty? */
  if (table[slot] == NULL)
  {
    vocab++;
    temp = (WORDHASHREC *) malloc(sizeof(WORDHASHREC));
    temp->word = (char *) malloc(sizeof(char) * (strlen(word) + 1));
    strcpy(temp->word, word);
    temp->freq = 1;
    if (number == NULL)
      temp->number = -1;
    else
      temp->number = number;
    temp->next = (WORDHASHREC *) NULL;
    table[slot] = temp;
  }
  else
  /* slot not empty */
  {
    for(temp=table[slot]; temp != NULL && scmp(word, temp->word) != 0; temp = temp->next);

    /* found the node? */
    if (temp != NULL)
      temp->freq++;
    else
    {
      vocab++;
      temp = (WORDHASHREC *) malloc(sizeof(WORDHASHREC));
      temp->word = (char *) malloc(sizeof(char) * (strlen(word) + 1));
      strcpy(temp->word, word);
      temp->freq = 1;
      if (number == NULL)
        temp->number = -1;
      else
        temp->number = number;
      temp->next = table[slot];
      table[slot] = temp;
    }
  }

  return temp;
}

WORDHASHREC *wordhashsearch(char *word, WORDHASHREC **table)
{
  WORDHASHREC *temp;
  unsigned int slot;

  slot = hughhash(word, tsize);

  /* slot empty? */
  if (table[slot] == NULL)
  {
    fprintf(stderr, "Word not found: %s\n", word);
    return NULL;
  }
  else
  /* slot not empty */
  {
    for(temp=table[slot]; temp != NULL && scmp(word, temp->word) != 0; temp = temp->next);

    if (temp != NULL)
      return temp;
    else
    {
      fprintf(stderr, "Word not found: %s\n", word);
      return NULL;
    }
  }
}

void dumpwords(WORDHASHREC **table, char *filename)
{
  WORDHASHREC *temp;
  char tempbuf[MED];
  FILE *fp;
  int x, len;

  sprintf(tempbuf, "%s.words", filename);
  
  if( ( fp = fopen(tempbuf, "w") ) == NULL )
  {
    fprintf(stderr, "Can't open words file: %s\n", tempbuf);
    exit(1);
  }

  // Write total number of distinct words to file
  vbytewrite(vocab, fp);  

  for(x=0;x<tsize;x++)
    for(temp=table[x]; temp != NULL ; temp=temp->next)
    {
      len = strlen(temp->word);
      vbytewrite(len, fp);
      fwrite(temp->word, sizeof(char), len, fp);
      vbytewrite(temp->number, fp);
    }
  fclose(fp);
}

void loadwords(WORDHASHREC **table, FILE *fp)
{
  WORDHASHREC *temp;
  char tempbuf[MED];
  int x, len, number, total;

  // Get total number of words
  total = vbyteread(fp);
  
  wordarray = (WORDHASHREC **) malloc(sizeof(WORDHASHREC *) * total + 1);

  for(x=0;x<total;x++)
  {
    len = vbyteread(fp);
    fread(tempbuf, sizeof(char), len, fp);
    tempbuf[len] = '\0';
    number = vbyteread(fp);
//    printf("Read: %s (number %d of %d)\n", tempbuf, number, total);
    wordarray[number] = wordhashinsert(tempbuf, table, number);
//    printf("Stored in wordarray[%d] value: %s\n", number, wordarray[number]->word);
  }
}

int punctuationsearch(char *nonword)
{
  int x, space, len, pos;
  char punct[MAXLINE];
  
  punct[0] = '\0';

  len = strlen(nonword);

  // Convert multiple consecutive whitespace into a space
  space = pos = 0;
  for(x=0;x<len;x++)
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

  // Fragment ending punctuation
  if (scmp(punct, ". \0") == 0)
    return 0;
  if (scmp(punct, ".\0") == 0)
    return 1;
  if (scmp(punct, "., \0") == 0)
    return 2;
  if (scmp(punct, "! \0") == 0)
    return 3;
  if (scmp(punct, "? \0") == 0)
    return 4;
  if (scmp(punct, "). \0") == 0)
    return 5;
  if (scmp(punct, ". (\0") == 0)
    return 6;
  if (scmp(punct, ". \"\0") == 0)
    return 7;
  if (scmp(punct, ".\" \0") == 0)
    return 8;
  if (scmp(punct, ".&\0") == 0)
    return 9;
  if (scmp(punct, "...\0") == 0)
    return 10;
  if (scmp(punct, "... \0") == 0)
    return 11;

  // Non-fragment ending punctuation
  if (scmp(punct, " \0") == 0)
    return 12;
  if (scmp(punct, ", \0") == 0)
    return 13;
  if (scmp(punct, " (\0") == 0)
    return 14;
  if (scmp(punct, "/\0") == 0)
    return 15;
  if (scmp(punct, " &\0") == 0)
    return 16;
  if (scmp(punct, ": \0") == 0)
    return 17;
  if (scmp(punct, ") \0") == 0)
    return 18;
  if (scmp(punct, "&\0") == 0)
    return 19;
  if (scmp(punct, ":\0") == 0)
    return 20;
  if (scmp(punct, " - \0") == 0)
    return 21;
  if (scmp(punct, " \"\0") == 0)
    return 22;
  if (scmp(punct, "; \0") == 0)
    return 23;
  if (scmp(punct, ",\0") == 0)
    return 24;
  if (scmp(punct, " & \0") == 0)
    return 25;
  if (scmp(punct, "); \0") == 0)
    return 26;
  if (scmp(punct, "\" \0") == 0)
    return 27;
  if (scmp(punct, "(\0") == 0)
    return 28;
  if (scmp(punct, "@\0") == 0)
    return 29;
  if (scmp(punct, "), \0") == 0)
    return 30;
  if (scmp(punct, " '\0") == 0)
    return 31;
  if (scmp(punct, " $\0") == 0)
    return 32;
  if (scmp(punct, " : \0") == 0)
    return 33;
  if (scmp(punct, " -- \0") == 0)
    return 34;
  if (scmp(punct, " [\0") == 0)
    return 35;
  if (scmp(punct, "://\0") == 0)
    return 36;
  if (scmp(punct, ",\" \0") == 0)
    return 37;
  if (scmp(punct, " | \0") == 0)
    return 38;
  if (scmp(punct, "\"\0") == 0)
    return 39;
  if (scmp(punct, "[\0") == 0)
    return 40;
  if (scmp(punct, "\% \0") == 0)
    return 41;
  if (scmp(punct, "&#\0") == 0)
    return 42;
  if (scmp(punct, "] \0") == 0)
    return 43;
  if (scmp(punct, " {\0") == 0)
    return 44;
  if (scmp(punct, ", \"\0") == 0)
    return 45;
  if (scmp(punct, " &#\0") == 0)
    return 46;
  if (scmp(punct, ";\0") == 0)
    return 47;
  if (scmp(punct, ": (\0") == 0)
    return 48;
  if (scmp(punct, " / \0") == 0)
    return 49;
  if (scmp(punct, " #\0") == 0)
    return 50;
  if (scmp(punct, "$\0") == 0)
    return 51;
  if (scmp(punct, "é\0") == 0)
    return 52;
  if (scmp(punct, " ; \0") == 0)
    return 53;
  if (scmp(punct, ": \"\0") == 0)
    return 54;
  if (scmp(punct, ", &\0") == 0)
    return 55;
  if (scmp(punct, ",&\0") == 0)
    return 56;
  if (scmp(punct, "© \0") == 0)
    return 57;
  if (scmp(punct, "/ \0") == 0)
    return 58;
  if (scmp(punct, " -\0") == 0)
    return 59;
  if (scmp(punct, "=\0") == 0)
    return 60;
  if (scmp(punct, "#\0") == 0)
    return 61;
  if (scmp(punct, "):\0") == 0)
    return 62;

  // Default
  return 63;

}

void punctuate(char *word, int code)
{
  // Mask off the capitalisation bits
  code &= (int) (0x3f);

  // Fragment ending punctuation
  if (code == 0)
  {
    strcpy(word, ". \0");
    return;
  }

  if (code == 1)
  {
    strcpy(word, ".\0");
    return;
  }

  if (code == 2)
  {
    strcpy(word, "., \0");
    return;
  }

  if (code == 3)
  {
    strcpy(word, "! \0");
    return;
  }

  if (code == 4)
  {
    strcpy(word, "? \0");
    return;
  }

  if (code == 5)
  {
    strcpy(word, "). \0");
    return;
  }

  if (code == 6)
  {
    strcpy(word, ". (\0");
    return;
  }

  if (code == 7)
  {
    strcpy(word, ". \"\0");
    return;
  }

  if (code == 8)
  {
    strcpy(word, ".\" \0");
    return;
  }

  if (code == 9)
  {
    strcpy(word, ".&\0");
    return;
  }

  if (code == 10)
  {
    strcpy(word, "...\0");
    return;
  }

  if (code == 11)
  {
    strcpy(word, "... \0");
    return;
  }

  // Non-fragment ending punctuation
  if (code == 12)
  {
    strcpy(word, " \0");
    return;
  }

  if (code == 13)
  {
    strcpy(word, ", \0");
    return;
  }

  if (code == 14)
  {
    strcpy(word, " (\0");
    return;
  }

  if (code == 15)
  {
    strcpy(word, "/\0");
    return;
  }

  if (code == 16)
  {
    strcpy(word, " &\0");
    return;
  }

  if (code == 17)
  {
    strcpy(word, ": \0");
    return;
  }

  if (code == 18)
  {
    strcpy(word, ") \0");
    return;
  }

  if (code == 19)
  {
    strcpy(word, "&\0");
    return;
  }

  if (code == 20)
  {
    strcpy(word, ":\0");
    return;
  }

  if (code == 21)
  {
    strcpy(word, " - \0");
    return;
  }

  if (code == 22)
  {
    strcpy(word, " \"\0");
    return;
  }

  if (code == 23)
  {
    strcpy(word, "; \0");
    return;
  }

  if (code == 24)
  {
    strcpy(word, ",\0");
    return;
  }

  if (code == 25)
  {
    strcpy(word, " & \0");
    return;
  }

  if (code == 26)
  {
    strcpy(word, "); \0");
    return;
  }

  if (code == 27)
  {
    strcpy(word, "\" \0");
    return;
  }

  if (code == 28)
  {
    strcpy(word, "(\0");
    return;
  }

  if (code == 29)
  {
    strcpy(word, "@\0");
    return;
  }

  if (code == 30)
  {
    strcpy(word, "), \0");
    return;
  }

  if (code == 31)
  {
    strcpy(word, " '\0");
    return;
  }

  if (code == 32)
  {
    strcpy(word, " $\0");
    return;
  }

  if (code == 33)
  {
    strcpy(word, " : \0");
    return;
  }

  if (code == 34)
  {
    strcpy(word, " -- \0");
    return;
  }

  if (code == 35)
  {
    strcpy(word, " [\0");
    return;
  }

  if (code == 36)
  {
    strcpy(word, "://\0");
    return;
  }

  if (code == 37)
  {
    strcpy(word, ",\" \0");
    return;
  }

  if (code == 38)
  {
    strcpy(word, " | \0");
    return;
  }

  if (code == 39)
  {
    strcpy(word, "\"\0");
    return;
  }

  if (code == 40)
  {
    strcpy(word, "[\0");
    return;
  }

  if (code == 41)
  {
    strcpy(word, "\% \0");
    return;
  }

  if (code == 42)
  {
    strcpy(word, "&#\0");
    return;
  }

  if (code == 43)
  {
    strcpy(word, "] \0");
    return;
  }

  if (code == 44)
  {
    strcpy(word, " {\0");
    return;
  }

  if (code == 45)
  {
    strcpy(word, ", \"\0");
    return;
  }

  if (code == 46)
  {
    strcpy(word, " &#\0");
    return;
  }

  if (code == 47)
  {
    strcpy(word, ";\0");
    return;
  }

  if (code == 48)
  {
    strcpy(word, ": (\0");
    return;
  }

  if (code == 49)
  {
    strcpy(word, " / \0");
    return;
  }

  if (code == 50)
  {
    strcpy(word, " #\0");
    return;
  }

  if (code == 51)
  {
    strcpy(word, "$\0");
    return;
  }

  if (code == 52)
  {
    strcpy(word, "é\0");
    return;
  }

  if (code == 53)
  {
    strcpy(word, " ; \0");
    return;
  }

  if (code == 54)
  {
    strcpy(word, ": \"\0");
    return;
  }

  if (code == 55)
  {
    strcpy(word, ", &\0");
    return;
  }

  if (code == 56)
  {
    strcpy(word, ",&\0");
    return;
  }

  if (code == 57)
  {
    strcpy(word, "© \0");
    return;
  }

  if (code == 58)
  {
    strcpy(word, "/ \0");
    return;
  }

  if (code == 59)
  {
    strcpy(word, " -\0");
    return;
  }

  if (code == 60)
  {
    strcpy(word, "=\0");
    return;
  }

  if (code == 61)
  {
    strcpy(word, "#\0");
    return;
  }

  if (code == 62)
  {
    strcpy(word, "):\0");
    return;
  }

  // default...
  if (code == 63)
    strcpy(word, " \0");

}

int capitalisation(char *word)
{
  int x, len, initupper = 0, allupper = 1, alllower = 1;

  len = strlen(word);

  if (isupper(word[0]))
    initupper = 1;
  
  for(x=1;x<len;x++)
  {
    if (isupper(word[x]))
      alllower = 0;
    else
      allupper = 0;
  }        

  // Return 00, 01, 10, or 11 as MSBs of a byte

  if (allupper && initupper)
    return 0;
    
  if (alllower && !initupper)
    return 64;
    
  if (alllower && initupper)
    return 128;
    
  return 192;    

}


void capitalise(char *word, int type)
{
  int x, len;

  // Mask off the 6 lowest bits
  type = type >> 6;
  type = type << 6;

//printf("masked: %d\n", type);

  len = strlen(word);  
  
  if (type == 0 || type == 192)
    for(x=0; x<len;x++)
      word[x] = toupper(word[x]);

  if (type == 128)
    word[0] = toupper(word[0]);
}


int discardword(char *word)
{
  if (scmp(word, "nbsp\0") == 0)
    return 1;
  else
    return 0;
}

#include "util.h"
#include "wordhash.h"
#include "parse.h"
#include "docno.h"
#include "tree.h"
#include "vec.h"
#include "readdoc.h"

#include <stdio.h>

// #define OUTPUTNONWORDS

int
processdoc(char *buf, int *index, int mode, BITVEC *vp, int *words, int *freqcounter)
{
  int count = 0, x, space, nonspace, output = 0;
  int wordpos = 0, nonwordpos = 0, wordcode, punctcode, capcode;
  char word[MAXLINE], lookup[MAXLINE], nonword[MAXLINE];
  WORDHASHREC *node;
  char c, last;

  if (!getchfrombuf(buf, index, &c))
    goto panic;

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
         fold(word, lookup);

         /* Should we store words on the 1st pass? */
         if (mode == BUILD)         
         {
//           printf("word1: %s %s\n", word, lookup);
           wordhashinsert(lookup, wordtable, NULL);
         }
         else
         /* We're looking up words on the 2nd pass */
         {
//           printf("word2: %s %s\n", word, lookup);
           node = wordhashsearch(lookup, wordtable);

           /* No wordcode assigned? Make one up... */
           if (node->number == -1)
           {
//               printf("assigned %d to %s\n", (*freqcounter), node->word);
             wordarray[(*freqcounter)] = node;
             node->number = (*freqcounter)++;
           }
             
           punctcode = punctuationsearch(nonword);
//           printf("punctcode, punct: %d (%s)\n", punctcode, nonword);
           punctcode += capitalisation(word);
//           printf("punctcode, capit: %d (%s)\n", punctcode, nonword);
           putvbyte(vp, punctcode);	
           putvbyte(vp, node->number);	
//           putvbyte(vp, capcode);
           (*words)++;
         }
         wordpos = 0;
      }
      count = 0;
      nonwordpos = 0;
      goto notreadingword;
    }
          
    if (count++ > SML)
      goto lost;

    word[wordpos++] = c;

    if (!getchfrombuf(buf, index, &c))
      goto panic;

    goto readingword;
      
  notreadingword:
//    printf("not reading word %c\n", c);
    if (c == '<')
      goto intag;    

    if (c < 48 || (c > 57 && c < 65) || (c > 90 && c < 97) || c  > 122)
    {
      nonword[nonwordpos++] = c;
      last = c;
      if (!getchfrombuf(buf, index, &c))
        goto panic;
      goto notreadingword;
    }
    
    count = 0;

    nonword[nonwordpos] = '\0';

#ifdef OUTPUTNONWORDS
    printf("\n");
    space = 0;
    for(x=0;x<nonwordpos;x++)
    {
      if (strchr(whitespace, nonword[x]))
      {
        if (space == 0)
          printf(" ");
        space = 1;
      }
      else
      {
        printf("%c", nonword[x]);
        space = 0;
      }
    }
#endif

    goto readingword;

  intag:
//    printf("intag %c\n", c);

    word[wordpos++] = c;

    if (!getchfrombuf(buf, index, &c))
      goto panic;

    if (c == '>')
    {
      word[wordpos++] = c;
      word[wordpos] = '\0';
//      printf("tag: %s\n", word);      

      if (scmp(word, "</DOC>\0") == 0)
        goto finished;      

      // Has any output been produced for this doc?
      if (output == 1)
        // Yes, so check if this tag should be converted to punctuation
        punctuatetag(nonword, word, &nonwordpos);
      
      nonword[nonwordpos] = '\0';
      wordpos = 0;
      count = 0;

      if (!getchfrombuf(buf, index, &c))
        goto panic;

      last = c;

      goto notreadingword;
    }
    
    if (count++ > MED)
      goto lost;

    goto intag;      

  lost:
//    printf("lost %c\n", c);
    if (!findtag(buf, index, "</DOC>\0", LGE, NULL))    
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

main(int argc, char *argv[])
{
  char *buf, vocabfile[MED];
  char tempbuf[128];
  BITVEC vp;
  FILE *docfp, *mapfp;
  int index = 0, docno;
  unsigned int last = 0, freqcounter = 0;

restart:
	    if( argc >= 3 && strcmp(argv[1], "-v") == 0 )
	    {
			strcpy(vocabfile, argv[2]);
			argc -= 2, argv += 2;
			goto restart;
	    }
	    
	    if( argc > 1 )
	    {
			fprintf(stderr, "Usage: parse -v vocab\n");
			exit(1);
	    }

  if( ( vfp = fopen(vocabfile, "r") ) == NULL )
  {
    fprintf(stderr, "Can't open data file: %s\n", tempbuf);
    exit(1);
  }

  sprintf(tempbuf, "%s.map", vocabfile);
  
  if( ( mapfp = fopen(tempbuf, "w") ) == NULL )
  {
    fprintf(stderr, "Can't open map file: %s\n", tempbuf);
    exit(1);
  }

  sprintf(tempbuf, "%s.doc", vocabfile);
  
  if( ( docfp = fopen(tempbuf, "w") ) == NULL )
  {
    fprintf(stderr, "Can't open doc file: %s\n", tempbuf);
    exit(1);
  }

  wordtable = createwordtable();  
  docnotable = createdocnotable();  
  documentnumber = 0;
  vocab = 0;
  words = 0;
  docno = 0;

  printf("Parsing...\n");
  buf = (char *) malloc (sizeof(char) * (MAXLINE + 1));
  buf[0] = '\0';

  /* Look for the first <DOC> tag */
  if (!findtag(buf, &index, "<DOC>\0", SML, NULL))
    return 0;
    
  /* Read the documents and accumulate vocab */
  while (1)
  {
    /* Process DOCNO, DOCHDR. Get into the doc body */
    if (readheader(buf, &index, BUILD) == 1)
    {
      if (processdoc(buf, &index, BUILD, NULL, NULL, NULL) == 1)
      {
        docno++;
        if (findtag(buf, &index, "<DOC>\0", LGE, NULL) != 1)
          break;
      }
      else
        break;
    }
    else
      break;
  }
  printf("Done! (%d documents)\n", docno);

  /* Put the words in a binary tree, keyed on frequency */
  /* Then, assign an ID by decreasing frequency [eg. "the" gets 1, etc.] */
  printf("Treeifying...\n");
  treeify(wordtable, &freqcounter);
  printf("Done treeifying!\n");
  
  rewind(vfp);
  index = -1;
  buf[0] = '\0';  

  printf("Compressing...\n");
  /* Look for the first <DOC> tag */
  if (!findtag(buf, &index, "<DOC>\0", LGE, NULL))
    return 0;
    
  /* Re-read the documents. Output word code, punctuation code, and capitalisation code */
  /* Store each doc in a vector. Write a mapping file. */
  docno = 0;
  while (1)
  {
    /* Process DOCNO, DOCHDR. Get into the doc body */
    if (readheader(buf, &index, SCAN) == 1)
    {
      /* Create a vector */
      initvec(&vp, BIGVECLEN);
	  AlignVbyteWrite(&vp); /* byte-align the vbytes */

//      printf("Processing document: %d\n", docno);
      words = 0;
      if (processdoc(buf, &index, SCAN, &vp, &words, &freqcounter) == 1)
      {      	
        /* Pad out the vector prior to writing */
        padvec(&vp);
        
        /* Write vector to file, write mapping entry to file */
        vbytewrite(ftell(docfp) - last, mapfp);
        last = ftell(docfp);
        vbytewrite(words, docfp);
        vbytedumpvec(&vp, docfp);
        docno++;
      }
      else
        break;

      freevec(&vp);
    }
          
    /* Look for the next <DOC> tag */
    if (findtag(buf, &index, "<DOC>\0", LGE, NULL) != 1)
      break;
  }

  printf("Done! (%d documents)\n", docno);

  printf("Dumping docnos...\n");
  dumpdocno(docnotable, vocabfile, docno);
  printf("Done!\n");

  printf("Dumping words...\n");
  dumpwords(wordtable, vocabfile);
  printf("Done!\n");

  freevec(&vp);
  free(buf);

  fclose(vfp);
  fclose(docfp);
  fclose(mapfp);
}

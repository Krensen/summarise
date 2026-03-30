#include "util.h"
#include "parse.h"
#include "docno.h"
#include "vec.h"
#include "readdoc.h"

#include <stdio.h>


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

  sprintf(tempbuf, "%s.raw.map", vocabfile);
  
  if( ( mapfp = fopen(tempbuf, "w") ) == NULL )
  {
    fprintf(stderr, "Can't open map file: %s\n", tempbuf);
    exit(1);
  }

  docnotable = createdocnotable();  
  documentnumber = 0;
  docno = 0;

  printf("Parsing...\n");
  buf = (char *) malloc (sizeof(char) * (MAXLINE + 1));
  buf[0] = '\0';

  /* Write mapping entry to file */
  vbytewrite(ftell(docfp) - last, mapfp);
  last = ftell(docfp);

  /* Look for the first <DOC> tag */
  if (!findtag(buf, &index, "<DOC>\0", SML, NULL))
    return 0;
    
  /* Read the documents and accumulate vocab */
  while (1)
  {
    /* Process DOCNO, DOCHDR. Get into the doc body */
    if (readheader(buf, &index, BUILD) == 1)
    {
        docno++;
        if (findtag(buf, &index, "<DOC>\0", LGE, NULL) != 1)
          break;
    }
    else
      break;

    /* Write mapping entry to file */
    vbytewrite(ftell(docfp) - last, mapfp);
    last = ftell(docfp);
  }
  printf("Done! (%d documents)\n", docno);

  printf("Dumping docnos...\n");
  dumpdocno(docnotable, vocabfile, docno);
  printf("Done!\n");

  fclose(vfp);
  fclose(mapfp);
}

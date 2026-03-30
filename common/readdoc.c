#include "util.h"
#include "docno.h"
#include <stdio.h>

int
getchfrombuf(char *buf, int *index, char *c)
{
  size_t ret;
  int x;

  (*index)++;

  if ((*index > MAXLINE) || (buf[(*index)] == '\0'))
  {
//    printf("**reading**\n");
	ret = fread(&buf[0], sizeof(char), MAXLINE, vfp);   

    /* Error or feof? */
    if (ret == 0 || ferror(vfp))
    {
      (*index) = 0;     
      buf[0] = '\0';
      return 0;
    }

	(*index) = 0;

    for(x=0;x<ret;x++)
      if (buf[x] == '\0')
        buf[x] = ' ';

    buf[ret] = '\0';
   }  

  *c = buf[(*index)];

  return 1;
}

int
findtag(char *buf, int *index, char *tag, int tolerance, char *before)
{
  int count = 0;
  int tagpos = 0;
  int beforepos = 0;
  char c;

  reading:
    if (!getchfrombuf(buf, index, &c))
      goto panic;

    if (before != NULL)
      before[beforepos++] = c;
      
    if ((c != tag[0]) && (count++ < tolerance))
      goto reading;

    if (count >= tolerance)
      goto abort;

    goto intag;
      
  intag:
    tagpos++;     

    if ((tag[tagpos] != '\0')) 
    {
      if (!getchfrombuf(buf, index, &c))
        goto panic;

      if ((c == tag[tagpos]) && (count++ < tolerance))
      {
        if (before != NULL)
          before[beforepos++] = c;

        goto intag;
      }
    }
        
    if (count >= tolerance)
      goto abort;

    if (tag[tagpos] == '\0')
    {
      if (before != NULL)  
        before[beforepos - strlen(tag)] = '\0';
      goto finished;
    }

    tagpos = 0;
    goto reading;      

  finished:
//    printf("found %s before %s at %d\n", tag, before, ftell(vfp));
    return 1;
    
  abort:
    fprintf(stderr, "Did not find tag %s at %d (exceeded tolerance %d)\n", tag, ftell(vfp), tolerance);
    return 0;

  panic:
    fprintf(stderr, "File reading stopped\n");
    return -1;
}

int
finddocno(char *buf, int *index)
{
  int count = 0;
  int tagpos = 0;
  char docno[128];
  char c;

  if (!findtag(buf, index, "<DOCNO>\0", MED, NULL))
    return 0;

  if (!findtag(buf, index, "</DOCNO>\0", SML, docno))
    return 0;

//  printf("docno: %s\n", docno);

  docnohashinsert(docno, docnotable, NULL);  
  
  return 1;
}


int
readheader(char *buf, int *index, int mode)
{
  /* Find and store the <DOCNO> */
  if (mode == BUILD)  
  {
    if (!finddocno(buf, index))
      return 0;
  }
  else
  {
    /* Look for the <DOCNO> tag */
    if (!findtag(buf, index, "<DOCNO>\0", MED, NULL))
      return 0;
    
    /* Look for the </DOCNO> tag */
    if (!findtag(buf, index, "</DOCNO>\0", SML, NULL))
      return 0;
  }
  
  /* Look for the <DOCHDR> tag */
  if (!findtag(buf, index, "<DOCHDR>\0", MED, NULL))
    return 0;
  
  /* Look for the </DOCHDR> tag */
  if (!findtag(buf, index, "</DOCHDR>\0", MED, NULL))
    return 0;
    
  return 1;
}


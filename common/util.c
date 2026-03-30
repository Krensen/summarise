#include "util.h"
#include <ctype.h>
#include <stdio.h>

int scmp(char *s1, char* s2)
{
    while( *s1 != '\0' && *s1 == *s2 )
    {
	s1++;
	s2++;
    }
    return( *s1-*s2 );
}

unsigned int hughhash(char *word, int tsize)
{
    char	c;
    unsigned int h = 1159241;

    for( ; ( c=*word )!='\0' ; word++ )
    {
	h ^= ( (h << 5) + c + (h >> 2) );
    }
    return((unsigned int)((h&0x7fffffff) % tsize));
}

void
fold(char *word, char *folded)
{
  int x, len;

  len = strlen(word);
  
  for(x=0;x<len;x++)
    folded[x] = tolower(word[x]);    

  folded[x] = '\0';
}

int
entity(char *word, char *trans)
{
  if (scmp(word, "quot\0") == 0)
  {
    (*trans) = 34;
    
    return 1;
  }

  if (scmp(word, "nbsp\0") == 0)
  {
    (*trans) = ' ';
    
    return 1;
  }

  if (scmp(word, "amp\0") == 0)
  {
    (*trans) = 38;
    
    return 1;
  }

  if (scmp(word, "lt\0") == 0)
  {
    (*trans) = 60;
    
    return 1;
  }

  if (scmp(word, "gt\0") == 0)
  {
    (*trans) = 62;
    
    return 1;
  }

  if (scmp(word, "nbsp\0") == 0)
  {
    (*trans) = 160;
    
    return 1;
  }

  if (scmp(word, "iexcl\0") == 0)
  {
    (*trans) = 161;
    
    return 1;
  }

  if (scmp(word, "cent\0") == 0)
  {
    (*trans) = 162;
    
    return 1;
  }

  if (scmp(word, "pound\0") == 0)
  {
    (*trans) = 163;
    
    return 1;
  }

  if (scmp(word, "curren\0") == 0)
  {
    (*trans) = 164;
    
    return 1;
  }

  if (scmp(word, "yen\0") == 0)
  {
    (*trans) = 165;
    
    return 1;
  }

  if (scmp(word, "brvbar\0") == 0)
  {
    (*trans) = 166;
    
    return 1;
  }

  if (scmp(word, "sect\0") == 0)
  {
    (*trans) = 167;
    
    return 1;
  }

  if (scmp(word, "uml\0") == 0)
  {
    (*trans) = 168;
    
    return 1;
  }

  if (scmp(word, "copy\0") == 0)
  {
    (*trans) = 169;
    
    return 1;
  }

  if (scmp(word, "ordf\0") == 0)
  {
    (*trans) = 170;
    
    return 1;
  }

  if (scmp(word, "laquo\0") == 0)
  {
    (*trans) = 171;
    
    return 1;
  }

  if (scmp(word, "not\0") == 0)
  {
    (*trans) = 172;
    
    return 1;
  }

  if (scmp(word, "shy\0") == 0)
  {
    (*trans) = 173;
    
    return 1;
  }

  if (scmp(word, "reg\0") == 0)
  {
    (*trans) = 174;
    
    return 1;
  }

  if (scmp(word, "macr\0") == 0)
  {
    (*trans) = 175;
    
    return 1;
  }

  if (scmp(word, "deg\0") == 0)
  {
    (*trans) = 176;
    
    return 1;
  }

  if (scmp(word, "plusmn\0") == 0)
  {
    (*trans) = 177;
    
    return 1;
  }

  if (scmp(word, "sup2\0") == 0)
  {
    (*trans) = 178;
    
    return 1;
  }

  if (scmp(word, "sup3\0") == 0)
  {
    (*trans) = 179;
    
    return 1;
  }

  if (scmp(word, "acute\0") == 0)
  {
    (*trans) = 180;
    
    return 1;
  }

  if (scmp(word, "micro\0") == 0)
  {
    (*trans) = 181;
    
    return 1;
  }

  if (scmp(word, "para\0") == 0)
  {
    (*trans) = 182;
    
    return 1;
  }

  if (scmp(word, "middot\0") == 0)
  {
    (*trans) = 183;
    
    return 1;
  }

  if (scmp(word, "cedil\0") == 0)
  {
    (*trans) = 184;
    
    return 1;
  }

  if (scmp(word, "sup1\0") == 0)
  {
    (*trans) = 185;
    
    return 1;
  }

  if (scmp(word, "ordm\0") == 0)
  {
    (*trans) = 186;
    
    return 1;
  }

  if (scmp(word, "raquo\0") == 0)
  {
    (*trans) = 187;
    
    return 1;
  }

  if (scmp(word, "frac14\0") == 0)
  {
    (*trans) = 188;
    
    return 1;
  }

  if (scmp(word, "frac12\0") == 0)
  {
    (*trans) = 189;
    
    return 1;
  }

  if (scmp(word, "frac34\0") == 0)
  {
    (*trans) = 190;
    
    return 1;
  }

  if (scmp(word, "iquest\0") == 0)
  {
    (*trans) = 191;
    
    return 1;
  }

  if (scmp(word, "Agrave\0") == 0)
  {
    (*trans) = 192;
    
    return 1;
  }

  if (scmp(word, "Aacute\0") == 0)
  {
    (*trans) = 193;
    
    return 1;
  }

  if (scmp(word, "Acirc\0") == 0)
  {
    (*trans) = 194;
    
    return 1;
  }

  if (scmp(word, "Atilde\0") == 0)
  {
    (*trans) = 195;
    
    return 1;
  }

  if (scmp(word, "Auml\0") == 0)
  {
    (*trans) = 196;
    
    return 1;
  }

  if (scmp(word, "Aring\0") == 0)
  {
    (*trans) = 197;
    
    return 1;
  }

  if (scmp(word, "AElig\0") == 0)
  {
    (*trans) = 198;
    
    return 1;
  }

  if (scmp(word, "Ccedil\0") == 0)
  {
    (*trans) = 199;
    
    return 1;
  }

  if (scmp(word, "Egrave\0") == 0)
  {
    (*trans) = 200;
    
    return 1;
  }

  if (scmp(word, "Eacute\0") == 0)
  {
    (*trans) = 201;
    
    return 1;
  }

  if (scmp(word, "Ecirc\0") == 0)
  {
    (*trans) = 202;
    
    return 1;
  }

  if (scmp(word, "Euml\0") == 0)
  {
    (*trans) = 203;
    
    return 1;
  }

  if (scmp(word, "Igrave\0") == 0)
  {
    (*trans) = 204;
    
    return 1;
  }

  if (scmp(word, "Iacute\0") == 0)
  {
    (*trans) = 205;
    
    return 1;
  }

  if (scmp(word, "Icirc\0") == 0)
  {
    (*trans) = 206;
    
    return 1;
  }

  if (scmp(word, "Iuml\0") == 0)
  {
    (*trans) = 207;
    
    return 1;
  }

  if (scmp(word, "ETH\0") == 0)
  {
    (*trans) = 208;
    
    return 1;
  }

  if (scmp(word, "Ntilde\0") == 0)
  {
    (*trans) = 209;
    
    return 1;
  }

  if (scmp(word, "Ograve\0") == 0)
  {
    (*trans) = 210;
    
    return 1;
  }

  if (scmp(word, "Oacute\0") == 0)
  {
    (*trans) = 211;
    
    return 1;
  }

  if (scmp(word, "Ocirc\0") == 0)
  {
    (*trans) = 212;
    
    return 1;
  }

  if (scmp(word, "Otilde\0") == 0)
  {
    (*trans) = 213;
    
    return 1;
  }

  if (scmp(word, "Ouml\0") == 0)
  {
    (*trans) = 214;
    
    return 1;
  }

  if (scmp(word, "times\0") == 0)
  {
    (*trans) = 215;
    
    return 1;
  }

  if (scmp(word, "Oslash\0") == 0)
  {
    (*trans) = 216;
    
    return 1;
  }

  if (scmp(word, "Ugrave\0") == 0)
  {
    (*trans) = 217;
    
    return 1;
  }

  if (scmp(word, "Uacute\0") == 0)
  {
    (*trans) = 218;
    
    return 1;
  }

  if (scmp(word, "Ucirc\0") == 0)
  {
    (*trans) = 219;
    
    return 1;
  }

  if (scmp(word, "Uuml\0") == 0)
  {
    (*trans) = 220;
    
    return 1;
  }

  if (scmp(word, "Yacute\0") == 0)
  {
    (*trans) = 221;
    
    return 1;
  }

  if (scmp(word, "THORN\0") == 0)
  {
    (*trans) = 222;
    
    return 1;
  }

  if (scmp(word, "szlig\0") == 0)
  {
    (*trans) = 223;
    
    return 1;
  }

  if (scmp(word, "agrave\0") == 0)
  {
    (*trans) = 224;
    
    return 1;
  }

  if (scmp(word, "aacute\0") == 0)
  {
    (*trans) = 225;
    
    return 1;
  }

  if (scmp(word, "acirc\0") == 0)
  {
    (*trans) = 226;
    
    return 1;
  }

  if (scmp(word, "atilde\0") == 0)
  {
    (*trans) = 227;
    
    return 1;
  }

  if (scmp(word, "auml\0") == 0)
  {
    (*trans) = 228;
    
    return 1;
  }

  if (scmp(word, "aring\0") == 0)
  {
    (*trans) = 229;
    
    return 1;
  }

  if (scmp(word, "aelig\0") == 0)
  {
    (*trans) = 230;
    
    return 1;
  }

  if (scmp(word, "ccedil\0") == 0)
  {
    (*trans) = 231;
    
    return 1;
  }

  if (scmp(word, "egrave\0") == 0)
  {
    (*trans) = 232;
    
    return 1;
  }

  if (scmp(word, "eacute\0") == 0)
  {
    (*trans) = 233;
    
    return 1;
  }

  if (scmp(word, "ecirc\0") == 0)
  {
    (*trans) = 234;
    
    return 1;
  }

  if (scmp(word, "euml\0") == 0)
  {
    (*trans) = 235;
    
    return 1;
  }

  if (scmp(word, "igrave\0") == 0)
  {
    (*trans) = 236;
    
    return 1;
  }

  if (scmp(word, "iacute\0") == 0)
  {
    (*trans) = 237;
    
    return 1;
  }

  if (scmp(word, "icirc\0") == 0)
  {
    (*trans) = 238;
    
    return 1;
  }

  if (scmp(word, "iuml\0") == 0)
  {
    (*trans) = 239;
    
    return 1;
  }

  if (scmp(word, "eth\0") == 0)
  {
    (*trans) = 240;
    
    return 1;
  }

  if (scmp(word, "ntilde\0") == 0)
  {
    (*trans) = 241;
    
    return 1;
  }

  if (scmp(word, "ograve\0") == 0)
  {
    (*trans) = 242;
    
    return 1;
  }

  if (scmp(word, "oacute\0") == 0)
  {
    (*trans) = 243;
    
    return 1;
  }

  if (scmp(word, "ocirc\0") == 0)
  {
    (*trans) = 244;
    
    return 1;
  }

  if (scmp(word, "otilde\0") == 0)
  {
    (*trans) = 245;
    
    return 1;
  }

  if (scmp(word, "ouml\0") == 0)
  {
    (*trans) = 246;
    
    return 1;
  }

  if (scmp(word, "divide\0") == 0)
  {
    (*trans) = 247;
    
    return 1;
  }

  if (scmp(word, "oslash\0") == 0)
  {
    (*trans) = 248;
    
    return 1;
  }

  if (scmp(word, "ugrave\0") == 0)
  {
    (*trans) = 249;
    
    return 1;
  }

  if (scmp(word, "uacute\0") == 0)
  {
    (*trans) = 250;
    
    return 1;
  }

  if (scmp(word, "ucirc\0") == 0)
  {
    (*trans) = 251;
    
    return 1;
  }

  if (scmp(word, "uuml\0") == 0)
  {
    (*trans) = 252;
    
    return 1;
  }

  if (scmp(word, "yacute\0") == 0)
  {
    (*trans) = 253;
    
    return 1;
  }

  if (scmp(word, "thorn\0") == 0)
  {
    (*trans) = 254;
    
    return 1;
  }

  if (scmp(word, "yuml\0") == 0)
  {
    (*trans) = 255;
    
    return 1;
  }
  return 0;
}

int
alnum(char *word, int len)
{
  int x = 0, digits = 0;

  for(x=0;x<len;x++)
  {
    if (word[x] >= 48 && word[x] <= 57)
    {
      digits++;
      if (digits > 1)
        return 0;
    }
    
    if ((word[x] < 48 || (word[x] > 57 && word[x] < 65) || (word[x] > 90 && word[x] < 97) || word[x] > 122) 
       && (strchr(midwordpunctuation, word[x]) == NULL))
      return 0;
  }
  return 1;
}

void
punctuatetag(char *nonword, char *tag, int *nonwordpos)
{
  int nonspace, x;
  char lookup[MAXLINE];

  // Check if there's only whitespace since the last word
  for(nonspace=x=0;x<(*nonwordpos);x++)
    if (!strchr(whitespace, nonword[x]))
      nonspace = 1;

  // Yes, there's only whitespace
  if (nonspace == 0)
  {
    fold(tag, lookup);
 //        printf("tag: %s\n", lookup);
    if (scmp(lookup, "<p>\0") == 0 ||
        scmp(lookup, "</p>\0") == 0 ||
        scmp(lookup, "<ol>\0") == 0 ||
        scmp(lookup, "</ol>\0") == 0 ||
        scmp(lookup, "<ul>\0") == 0 ||
        scmp(lookup, "</ul>\0") == 0 ||
        scmp(lookup, "<br>\0") == 0 ||
        scmp(lookup, "<title>\0") == 0 ||
        scmp(lookup, "</title>\0") == 0 ||
        scmp(lookup, "<h1>\0") == 0 ||
        scmp(lookup, "</h1>\0") == 0 ||
        scmp(lookup, "<h2>\0") == 0 ||
        scmp(lookup, "</h2>\0") == 0 ||
        scmp(lookup, "<h3>\0") == 0 ||
        scmp(lookup, "</h3>\0") == 0 ||
        scmp(lookup, "<h4>\0") == 0 ||
        scmp(lookup, "</h4>\0") == 0 ||
        scmp(lookup, "<hr>\0") == 0 ||
        scmp(lookup, "</head>\0") == 0 ||
        scmp(lookup, "</body>\0") == 0 ||
        scmp(lookup, "</html>\0") == 0)
      {
        nonword[0] = '.';
        (*nonwordpos) = 1;
      }

    if (scmp(lookup, "<li>\0") == 0 ||
        scmp(lookup, "</li>\0") == 0)
      {
        nonword[0] = ',';
        (*nonwordpos) = 1;
      }
  }
}

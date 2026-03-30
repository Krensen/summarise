#ifndef UTIL_H
#define UTIL_H

#include <stdio.h>

#define MAXLEN 80
#define MAXLINE 1000000

#define SML 30
#define MED 5000
#define LGE 5000000

#define BUILD 0
#define SCAN 1


#define ABORT -1

static unsigned int tsize = 1000000;

static char punctuation[34] = " .,<>/?;:'\"[]{}~`!@#$%^&*()-_=+|\0";
static char endwordpunctuation[35] = " .,<>/?;:\"[]{}~`!@#$%^&*()=|\n\r\t\v\f\0";
static char midwordpunctuation[4] = "'-_+";
// static char endwordpunctuation[14] = " .?!;:()[]{},\"";
static char endsentencepunctuation[3] = ".?!";
static char nonwordpunctuation[39] = " .,<>/?;:'\"[]{}~`!@#$%^&*()-_=+|\n\r\t\v\f\0";
static char whitespace[7] = " \n\t\r\v\f\0";


static char OPENDOCNO[8] = "<DOCNO>\0";
static char CLOSEDOCNO[9] = "</DOCNO>\0";

FILE *vfp;

int scmp(char *s1, char* s2);
void fold(char *word, char *folded);
unsigned int hughhash(char *word, int tsize);
int entity(char *word, char *trans);
int alnum(char *word, int len);
void punctuatetag(char *nonword, char *word, int *nonwordpos);
#endif

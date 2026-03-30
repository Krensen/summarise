#ifndef DOCNO_H
#define DOCNO_H

#include <stdio.h>

typedef struct docnohashnode {
	char *word;
	int docno;
	struct docnohashnode *next;
} DOCNOHASHREC;

DOCNOHASHREC **docnotable;

unsigned int documentnumber;

DOCNOHASHREC **createdocnotable();

void docnohashinsert(char *word, DOCNOHASHREC **table, int docno);

DOCNOHASHREC *docnohashsearch(char *word, DOCNOHASHREC **table);

void dumpdocno(DOCNOHASHREC **table, char *filename, int docs);

int loaddocno(DOCNOHASHREC **table, FILE *fp);
#endif

#ifndef WORDHASH_H
#define WORDHASH_H

typedef struct wordhashnode {
	char *word;
	int freq;
	unsigned int number;
	struct wordhashnode *next;
} WORDHASHREC;

WORDHASHREC **wordtable;

WORDHASHREC **createwordtable();

unsigned int vocab;

unsigned int words;

WORDHASHREC **wordarray;

WORDHASHREC *wordhashinsert(char *word, WORDHASHREC **table, int number);

WORDHASHREC *wordhashsearch(char *word, WORDHASHREC **table);

void dumpwords(WORDHASHREC **table, char *filename);

int punctuationsearch(char *nonword);

int capitalisation(char *word);

int discardword(char *word);

void punctuate(char *word, int c);

void capitalise(char *word, int type);

#endif

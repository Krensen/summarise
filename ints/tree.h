#ifndef TREE_H
#define TREE_H

#include "wordhash.h"

typedef struct treenode {
	WORDHASHREC *data;
	struct treenode *left;
	struct treenode *right;
	struct treenode *next;	
} TREENODE;

void treeify(WORDHASHREC **table, int *freqcounter);

unsigned int vocab;

#endif

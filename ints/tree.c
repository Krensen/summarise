#include "util.h"
#include "tree.h"
#include "wordhash.h"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

unsigned int freqcounter;

TREENODE 
*treeinsert(TREENODE *root, WORDHASHREC *data)
{
  TREENODE *newnode, *node, *parent, *tmpnode; 
  WORDHASHREC *temp;

  parent = NULL;
  node = root;  

  while (node != NULL && node->data->freq != data->freq)
  {
    parent = node;
//    printf("node is %s, %d\n", node->data->word, node->data->freq);
    if (node->data->freq < data->freq)
       node = node->left;
    else
       node = node->right;
  }

  if (node == NULL)
  {
    newnode = (TREENODE *) malloc(sizeof(TREENODE));
    newnode->data = data;
    newnode->left = NULL;
    newnode->right = NULL;
    newnode->next = NULL;
    if (parent != NULL)
      if (parent->data->freq <= data->freq)
        parent->left = newnode;
      else
        parent->right = newnode;
    else
      return newnode;
  }
  else
  {
    newnode = (TREENODE *) malloc(sizeof(TREENODE));
    newnode->data = data;
    newnode->left = NULL;
    newnode->right = NULL;
    newnode->next = node->next;
    node->next = newnode;
  }

  return root;
}

void 
treeassign(TREENODE *node)
{
  TREENODE *temp;

  if (node == NULL)
    return;

  treeassign(node->right);
  wordarray[freqcounter] = node->data;
  node->data->number = freqcounter--;
  for(temp=node->next;temp != NULL;temp = temp->next)
  {
    wordarray[freqcounter] = temp->data;
    temp->data->number = freqcounter--;
  }
//  printf("Assigned %d to %s (freq %d)\n", freqcounter - 1, node->data->word, node->data->freq);
  treeassign(node->left);
}

void 
treeify(WORDHASHREC **table, int *freq)
{
  int x, y;
  WORDHASHREC *temp;
  TREENODE *root;
  
  printf("distinct words: %d\n", vocab);
  printf("total words: %d\n", words);

  freqcounter = 2;
  
  root = NULL;

  /* insert each frequency into the tree */
  printf("Inserting frequencies into tree...\n");
  for(x=0,y=0;x<tsize;x++)
    for(temp=table[x]; temp != NULL ; temp=temp->next)
      if (temp->freq > 1)
      {
        root = treeinsert(root, temp);
        freqcounter++;
      }

  printf("Done!\nAssigning codes into tree...\n");

  wordarray = (WORDHASHREC **) malloc(sizeof(WORDHASHREC *) * words + 1);
  (*freq) = freqcounter;

  /* depth first search the tree, assigning values */
  treeassign(root);
  printf("Done!\n");
}

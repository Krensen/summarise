int
reduceframetable()
{
	FRAMENODE *thisnode, *lastnode, *tmp;
	FRAMEOFFSETNODE *lastoffnode, *thisoffnode;
	int doroot;
	int i;
	int count = 0;

	printf("Reducing frame table size...\n");
	fflush(NULL);

	for(i=0;i<FRAMETABLESIZE;i++)
	{
		/* First, keep doing the root until the root is a "inheap" node */
		if (frametable[i] != NULL)
			doroot = true;
		else
			/* Loop, the slot is empty */
			continue;	

		while(doroot == true)
		{
			/* Remove this node? else move on to the chain (doroot = false) */
			if (frametable[i]->inheap == false)		
			{
				/* (1) Get rid of the FRAMEOFFSETNODE chain */
				if ((thisoffnode = frametable[i]->nextoffset) != NULL)
				{
					while(thisoffnode != NULL)
					{
						lastoffnode = thisoffnode;
						thisoffnode = lastoffnode->nextoffset;
						free(lastoffnode); 
					}
				}		
				/* (2) Move the "next" node (if one) to the frametable[i] and repeat */
				/*     else set doroot to false, since there are no chained nodes */
				tmp = frametable[i];
				frametable[i] = frametable[i]->next;
				free(tmp);				
				count++;
								
				if (frametable[i] == NULL)
					doroot = false;			
			} else
				doroot = false;
		}

		/* Next, do the chain. Remove any node that is not "inheap" */
		if (frametable[i] != NULL)
		{
			lastnode = frametable[i];
			thisnode = frametable[i]->next;
		} else
			continue;
			
		while (thisnode != NULL)
		{
			/* Remove this node? */
			if (thisnode->inheap == false)			
			{
				/* (1) Get rid of the FRAMEOFFSETNODE chain */
				if ((thisoffnode = thisnode->nextoffset) != NULL)
				{
					while(thisoffnode != NULL)
					{
						lastoffnode = thisoffnode;
						thisoffnode = lastoffnode->nextoffset;
						free(lastoffnode); 
					}
				}		
				/* (2) Connect the lastnode->next to thisnode->next and throw */
				/*     away thisnode. Don't move lastnode, but get a new thisnode */
				lastnode->next = thisnode->next;
				free(thisnode);
				count++;
				thisnode = lastnode->next;
			} else
			{
				/* This is in the heap, so move on lastnode and thisnode by one */
				lastnode = thisnode;
				thisnode = thisnode->next;
			}
		}
	}

	printf("This reduction removed %d frames of the %d available\n", count, framecount);
	fflush(NULL);
}

/* A HEW invention to store gram numbers and positions in the subject strings */
typedef struct noderec
{
    char		gram[GRAMLEN];
    int			position;
    struct noderec 	*next;
} NODE;    


		if( curr != -1 )	/* still have space in hash table */
		{
		    while( ( ret = getrunlen(vp) ) >= 0 && ! runout )
	    	{
				curr = addaccum(ret);
     		    count = getdelta(vp);
			    for(j=0; j<count; j++)
			    {
 	    		 	tmp = getdelta(vp);

		    	   	if (tmp == -1)
		       		{
		       			printf("\n Panic getting: %d Count is %d and delta went -1", ret, count);
			       		break;
			       	}
	    		   tmp -= 1;		       	 
					/* Dubiously slow and maybe unnecessary at this point? */
					new_ptr = (NODE *) malloc(sizeof(NODE));
					if (new_ptr == NULL)
					{
						printf("Couldn't allocate space for offset node!\n");
						exit(1);
					}	 
					(*new_ptr).position = tmp; 
					(*new_ptr).next = wds[ret].head;
					strncpy(new_ptr->gram, vp->gram, GRAMLEN); 
					wds[ret].head = new_ptr;
	/*				printf(" %d", tmp); */
			    }				
		
				if( curr == -1 )	/* hash table out of space */
				{
			    	printf("\nhowdy");
				    if( ! runout )	/* just ran out of space */
						sort(wds, lim, sizeof(MATCHWORD), cmpnum);
				    runout = true;
			    	printf("\nhi");
				}
				else
						wds[curr].wgt += 1.0;
		    }
		}
		else			/* hash table out of space */
		{
		    ret = getrunlen(vp);
	     	count = getdelta(vp);
	     	printf("\nciao");
		    for(j=0; j<count; j++)
		    {
     		 	tmp = getdelta(vp);

		   	   	if (tmp == -1)
		      	{
		       		printf("\n Panic getting: %d Count is %d and delta went -1", ret, count);
			   		break;
		      	}
	   		    tmp -= 1;		       	 
				/* Dubiously slow and maybe unnecessary at this point? */
				new_ptr = (NODE *) malloc(sizeof(NODE));
				if (new_ptr == NULL)
				{
					printf("Couldn't allocate space for offset node!\n");
					exit(1);
				}	 
				(*new_ptr).position = tmp; 
				(*new_ptr).next = wds[ret].head;
				strncpy(new_ptr->gram, vp->gram, GRAMLEN); 
				wds[ret].head = new_ptr;
/*				printf(" %d", tmp); */
			}		

		    for( curr=0 ; curr<lim && ret>=0 ; curr++ )
		    {
		    	printf("\nhalo");

				while( wds[curr].num>ret && ret>=0 )
				{
				    ret = getrunlen(vp);
				    count = getdelta(vp);
				    for(j=0; j<count; j++)
				    {
    		 		 	tmp = getdelta(vp);

				   	   	if (tmp == -1)
		    		  	{
		       				printf("\n Panic getting: %d Count is %d and delta went -1", ret, count);
				   			break;
				      	}
		   			    tmp -= 1;		       	 
						/* Dubiously slow and maybe unnecessary at this point? */
						new_ptr = (NODE *) malloc(sizeof(NODE));
						if (new_ptr == NULL)
						{
							printf("Couldn't allocate space for offset node!\n");
							exit(1);
						}	 
						(*new_ptr).position = tmp; 
						(*new_ptr).next = wds[ret].head;
						strncpy(new_ptr->gram, vp->gram, GRAMLEN); 
						wds[ret].head = new_ptr;
					}		
		   		}    
				if( wds[curr].num == ret )
						wds[curr].wgt += 1.0;
			}
		}

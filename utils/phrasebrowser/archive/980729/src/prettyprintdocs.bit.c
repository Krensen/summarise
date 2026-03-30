void
prettyprintdocs(BITVEC *vp, int docs, char *answers)
{
		int b_seqno, b_offset;
		int ret, count, offset, tmp;
		int i, j, k, l;
		char buf[BUFLEN], buf2[BUFLEN];
		int highlight, stop;


		resetvec(vp);  

		/* Calculate b_seqno for the Golomb decompression */
		b_seqno = (int) (0.69 * ((double) vocsize / (double) docs)); 

		/* HEW bugfix */
		if (b_seqno < 1) b_seqno = 1;
		
		/* for each document in the vector (ret == docno) */
		for(ret=0, l=0; l<docs;  l++)
		{
			ret += getgolomb(vp, b_seqno);
/*			printf("%d: ", ret); */

			/* Find the document in the vocab */
			/* This is a hack, we should sort the document list first */
			fseek(voc, seqlist[ret-1], SEEK_SET);

			/* Read in the document */
			fread(buf, sizeof(char), seqlen[ret], voc);

			buf[seqlen[ret]] = '\0';

			/* count == number of offsets */
		    count = getgamma(vp);

			offset = -1;

			/* Calculate b_offset for Golomb decompression */
			b_offset = (int) (0.69 * ((double)seqlen[ret] / (double) count));
			
			/* Get all the offsets for this gram in this sequence and hack them into bold */
			
			/* Get the offset */
 	    	offset += getgolomb(vp, b_offset);
			
			/* Hack-a-rama to highlight matching words */
			highlight = FALSE;
			stop = FALSE;
			for(k=i=j=0;k<seqlen[ret];k++)
			{
				if (k == offset)
					highlight = TRUE;
				
				if (highlight == FALSE)
					buf2[i++] = buf[k];
				else
				{
					while(buf[k] != ' ' && buf[k] != '\0' && buf[k] != '\n' && k < seqlen[ret])
					{
						buf2[i++] = buf[k];
						buf2[i++] = '\b';
						buf2[i++] = buf[k++];
					}
					if (k < seqlen[ret]) 
						buf2[i++] = buf[k];
					highlight = FALSE;
					if (++j < count)
						offset += getgolomb(vp, b_offset);
				}	
		    }		
			buf2[i] = '\0';
			strcpy(buf, buf2);
			strcat(answers, buf);
		}
}

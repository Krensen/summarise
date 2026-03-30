/* Hugh Williams, August 1995 */
#include "def.h"

int normal_ints = FALSE;

/* Variable byte length reads and writes of integers */

int vbyteread(FILE *fp)
{
	char tmp = 0x1;
	int val = 0;
	
	if (normal_ints == TRUE)
	{
		if (fread(&val, sizeof(int), 1, fp) == 0) 
		{
			if (feof(fp))
				return(-1);
			else
				return(0);	
		}		
	}		
	else
	{
		while((tmp & 0x1) == 0x1)
		{
			if (fread(&tmp, sizeof(char), 1, fp) == 0)
			{
				if (feof(fp))
					return(-1);
				else
					return(0);	
			}					
			val = (val << 7) + ((tmp >> 1) & 127);	
		}
	}	
	return(val);
}

int vbytewrite(int number, FILE *fp)
{
	char bytearray[4];
	char tmp = 0;
	int x, started = FALSE;
	int charswritten = 0;
	
	if (normal_ints == TRUE)
	{
		fwrite(&number, sizeof(int), 1, fp);
	}	
	else
	{
		for(x=0;x<4;x++)
		{
			tmp = (number%128) << 1;
			bytearray[x] = tmp;
			number /= 128;
		}					
		for(x=3;x>0;x--)
		{
			if (bytearray[x] != 0 || started == TRUE)				
			{
				started = TRUE;
				bytearray[x] |= 0x1;	
				fwrite(&bytearray[x], sizeof(char), 1, fp);
				charswritten++;
			}
		}	
		bytearray[0] |= 0x0;
		fwrite(&bytearray[0], sizeof(char), 1, fp);
		charswritten++;
	}
	return(charswritten);
}

#include <stdio.h>

static char aminos[] = "ARNDCQEGHILKMFPSTWYVBZX";

void main(int argc, char *argv[])
{
	float hphobmatrix[20] = {0.62, -2.53, -0.78, -0.9, 0.29, -0.85, -0.74, 0.48, -0.40, 1.38, 1.06, -1.5, 0.64, 1.19, 0.12, -0.18, -0.05, 0.81, 0.26, 1.08};
	float alphamatrix[20] = {1.45, 0.79, 0.73, 0.98, 0.77, 1.17, 1.53, 0.53, 1.24, 1.0, 1.34, 1.07, 1.20, 1.12, 0.59, 0.79, 0.82, 1.14, 0.61, 1.14};
	float betamatrix[20] = {0.97, 0.9, 0.65, 0.8, 1.3, 1.23, 0.26, 0.81, 0.71, 1.6, 1.22, 0.74, 1.67, 1.28, 0.62, 0.72, 1.2, 1.19, 1.29, 1.65};
	float charge[20] = {7.0, 12.5, 7.0, 3.9, 8.3, 7.0, 4.2, 7.0, 6.0, 7.0, 7.0, 17.0, 7.0, 7.0, 7.0, 7.0, 7.0, 7.0, 10.1, 7.0, 7.0, 7.0, 7.0};
	int		x, y;
	float	tmp, tmp2;



	for(x=0;x<20;x++)
		printf("\t%c", aminos[x]);
	printf("\n");	
	for(x=0;x<20;x++)
	{
		printf("%c", aminos[x]);
		for(y=0;y<20;y++)
/*			printf("%d, %d: %f ", x, y, (matrix[y] + matrix[x])); */
		{	
/*			tmp= ((betamatrix[y] - 0.75) + (betamatrix[x] - 0.75)) * 10;
			tmp2 = ((alphamatrix[y] - 0.73) + (alphamatrix[x] - 0.73)) * 10;
*/

			tmp = ((charge[y] - 7.0) + (charge[x] - 7.0)) * 10;
		
#ifdef JUSTPHOBIC
			if (tmp>0) printf("%1.0f ", tmp);
			else printf("-99 ");
#endif

			printf("\t%1.0f ", tmp);

		}
		printf("\n");
	}	
}

/* Hash a string to a number >= 0 and < upper_bound. The field name is used
   to hash into the value so the same string in different fields hash to 
   different values. */

#include "def.h"

int
wordhash(char *word, int seed, int upper_bound)
{
    int hashval, i, length;

    length = strlen(word);

    for( hashval=seed ; length ; length-- )
	hashval = (hashval << 5) - hashval + *word++;
    if(hashval < 0 )
	hashval = -hashval;

    return( hashval % upper_bound );
}

/* Definitions for query parser and record manager

   Author: A. Kent, August 1993.
*/

/* Function prototype support */
#ifdef USE_PROTOTYPES
#define _FP(params)	params
#else
#define _FP(params)	()
#endif


/****************************************************************** query.c */

/*
 * Query parse tree structure.
 *
 * A parse tree consists of nodes with a kind and an optional list of children.
 * There are three node kinds: AND_NODE, OR_NODE, TERM_NODE. 
 * AND_NODE and OR_NODE only use the list field of the structure.
 * TERM_NODE uses the field_name and term fields of the structure.
 */


#define AND_NODE	1
#define OR_NODE		2
#define TERM_NODE	3

struct query
{
	int	kind;		/* See node kinds below. */
	struct query *list;	/* Pointer to head in a list of children. */
	struct query *next;	/* Link for linking children into a list */
	char	field;		/* A single letter from 'A' to 'Z' */
	char	*term;		/* The query term. */
};


struct query *parse_query	_FP((char *query));
void print_query		_FP((FILE *fp, struct query *root));
struct query *new_node		_FP((int kind));
void add_child			_FP((struct query *parent,struct query *child));

/***************************************************************** recmgr.c */

/*
 * A record is an array of 26 fields named 'A' to 'Z' (indexed 0 to 25).
 * Records are stored in a structure which contains an array of pointers
 * to field values. The pointers can be NULL indicating the field does
 * not have a value.
 */


/*
 * Convert 'A' .. 'Z' into a field index for the record array
 */
#define FIELD_TO_INDEX(field_name)	(field_name - 'A')

typedef struct record
{
	char value[4096];
} REC;


/* Return status of read_record() */
#define NO_MORE_RECS		1
#define BAD_REC			2
#define GOT_REC			3


REC	*new_record	_FP((void));
void	clear_record		_FP((REC *rec));
void	free_record		_FP((REC *rec));
void	set_field		_FP((REC *rec, int field_name,
					char *value));
char *	get_field		_FP((REC *rec, int field_name));
int	read_record		_FP((FILE *fp, REC *rec));
void	write_record		_FP((FILE *fp, REC *rec));

/****************************************************************************/

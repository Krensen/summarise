#include    "cgic.h"
#include	"rudp.h"
#include 	"def.h"

/* #define DEBUG */

void formatandsend(char *, char *, int);


int cgiMain()
{
	int	sockfd;

	if ( (sockfd = udp_open(HOST, MYECHO_SERVICE, 50000, 0)) < 0)
		err_sys("udp_open error");

	doit(stdin, sockfd);		/* do it all */

	exit(0);
}

/*
 * Read the contents of the FILE *fp, write each line to the
 * socket (to the server process), then read a line back from
 * the socket and print it on the standard output.
 */

doit(fp, sockfd)
register FILE		*fp;
register int		sockfd;
{
	int	n, x=0, sendlen;
	char	query[BUFLEN];
	char	textquery[BUFLEN];	
	char	shortquery[BUFLEN];	
	char	searchtype[BUFLEN];
	char 	buf[BUFLEN];
	char	vocab[FILEBUF];
	int		die = FALSE;

	/* Come up with a header */
	cgiHeaderContentType("text/html");
	fprintf(cgiOut, "<HTML><HEAD>\n");
	fprintf(cgiOut, "<TITLE>PhraseBrowser Results</TITLE></HEAD>\n");
	fprintf(cgiOut, "<body bgcolor=\"white\">\n");
	fprintf(cgiOut, "<table cellpadding=5>\n");
	fprintf(cgiOut, "<tr>\n");
	fprintf(cgiOut, "<td valign=top>\n");
	fprintf(cgiOut, "<p align=center>\n");
	fprintf(cgiOut, "<a href=\"http://www.rmit.edu.au\"><img src=\"../logo_rmit.gif\" alt=\"rmit\" width=141 height=46 border=0></a>\n");
	fprintf(cgiOut, "</p>\n");
	fprintf(cgiOut, "</td>\n");
	fprintf(cgiOut, "<td valign=top><font size=7>Multimedia Database Systems - PhraseBrowser</font>\n");
	fprintf(cgiOut, "<hr size=2>\n");
	fprintf(cgiOut, "</td>\n");
	fprintf(cgiOut, "</tr>\n");
	fprintf(cgiOut, "</table>\n");
	fprintf(cgiOut, "<BODY><H1>PhraseBrowser</H1>\n");
	fprintf(cgiOut, "<br>\n");

	cgiFormStringNoNewlines("query", query, 128); 
	cgiFormStringNoNewlines("vocab", vocab, 128);
	cgiFormStringNoNewlines("textquery", textquery, 128); 
	cgiFormStringNoNewlines("shortquery", textquery, 128); 
	cgiFormString("searchtype", searchtype, 5);

#ifdef DEBUG
	sprintf(query, "begat\0");
	sprintf(vocab, "/trec/z/hugh/bible\0");
	sprintf(textquery, "\0");
	sprintf(searchtype, "+\0");
#endif	

	/* Add the search type on to the query */
	strcat(query, " ");
	strcat(query, searchtype);
	strcat(query, " ");

	if (textquery[0] != '\0')
	{
		strcat(textquery, " ");
		strcat(textquery, searchtype);
    }	

	if (shortquery[0] != '\0')
	{
		strcat(shortquery, " ");
		strcat(shortquery, searchtype);
    }	


	/* Send the vocab to the server */
	formatandsend("vocab", vocab, sockfd);

	/* Now the query */
	formatandsend("query", query, sockfd);
	
	/* Now the textquery */
	formatandsend("textquery", textquery, sockfd);	

	/* Now the shortquery */
	formatandsend("shortquery", shortquery, sockfd);	

	buf[0] = '\0';
	while (die == FALSE)
	{
		n = recvfrom(sockfd, &buf[0], BUFLEN, 0, (struct sockaddr *) 0, 0);
		buf[n] = '\0';			
		if (strncmp("html", buf, 4) == 0)
			fprintf(cgiOut, "%s", &buf[4]);
		if (strncmp("mesg", buf, 4) == 0)
		{
			fprintf(cgiOut, "<b>%s<b><br>", &buf[4]);		
			die = TRUE;
		}		
		if (strncmp("halt", buf, 4) == 0)
			die = TRUE;
	}	

	fprintf(cgiOut, "</BODY></HTML>\n");
	return 0;
}

void
formatandsend(char *tag, char *var, int sockfd)
{
	char buf[FILEBUF];
	int sendlen;

	sprintf(buf, "%s\0", tag);
	strcat(buf, var);
	strcpy(var, buf);

	sendlen = strlen(var);
	sendto(sockfd, var, sendlen, 0, (struct sockaddr *) 0, 0);
}

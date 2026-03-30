int getchfrombuf(char *buf, int *index, char *c);
int findtag(char *buf, int *index, char *tag, int tolerance, char *before);
int finddocno(char *buf, int *index);
int readheader(char *buf, int *index, int mode);

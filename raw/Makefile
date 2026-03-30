CC = gcc
CFLAGS = -g -I../common -I .
LIBS = -lm 

BINARIES	= parse summarise

CFILES		= \
		parse.c ../common/docno.c ../common/util.c ../common/vbyte.c summarise.c ../common/readdoc.c


HFILES		= \
		parse.h ../common/docno.h ../common/util.h ../common/readdoc.h

DEPEND		= $(HFILES) Makefile

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #


.c.o:
	$(CC) $(CFLAGS) -c $< 

all:	$(BINARIES) 

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

parse: parse.o ../common/docno.o ../common/util.o ../common/vbyte.o ../common/readdoc.o $(HFILES)
	$(CC) $(CFLAGS) -o parse parse.o docno.o util.o vbyte.o readdoc.o $(LIBS) 

summarise: summarise.o ../common/docno.o ../common/util.o ../common/vbyte.o ../common/readdoc.o $(HFILES)
	$(CC) $(CFLAGS) -o summarise summarise.o docno.o util.o vbyte.o readdoc.o $(LIBS) 

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

clean:
	/bin/rm -f a.out core *.o *~ $(BINARIES) 

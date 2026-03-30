CC = gcc
CFLAGS = -g -I../common -I .
LIBS = -lm 

BINARIES	= parse summarise

CFILES		= \
		parse.c ../common/docno.c wordhash.c ../common/util.c tree.c ../common/vec.c ../common/vbyte.c summarise.c ../common/readdoc.c


HFILES		= \
		parse.h ../common/docno.h wordhash.h ../common/util.h tree.h ../common/vec.h ../common/readdoc.h

DEPEND		= $(HFILES) Makefile

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #


.c.o:
	$(CC) $(CFLAGS) -c $< 

all:	$(BINARIES) 

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

parse: parse.o ../common/docno.o wordhash.o ../common/util.o tree.o ../common/vec.o ../common/vbyte.o ../common/readdoc.o $(HFILES)
	$(CC) $(CFLAGS) -o parse parse.o docno.o wordhash.o util.o tree.o vec.o vbyte.o readdoc.o $(LIBS) 

summarise: summarise.o ../common/docno.o ../common/util.o wordhash.o ../common/vec.o ../common/vbyte.o $(HFILES)
	$(CC) $(CFLAGS) -o summarise summarise.o docno.o wordhash.o util.o vec.o vbyte.o $(LIBS) 

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

clean:
	/bin/rm -f a.out core *.o *~ $(BINARIES) 

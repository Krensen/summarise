CC = gcc
GRAMLEN=50
HASHED=0
CFLAGS = -O4 -g -I../include -DSOLARIS -DGRAMLEN=$(GRAMLEN)
# add back in -pg
LIBS = -lm -lsocket -lnsl 
RM = /bin/rm -f
VERSION = 1.0
AR=ar

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

BINARIES	= libcgic.a ../bin/phrasebuild ../bin/buildmap ../bin/phrasesrch ../bin/phrasecli

CFILES		= \
		vec.c		gramtree.c	hughtree.c \
		gramhash.c 	sort.c 	\
		localalign.c	merge.c \
		makeindex.c	wild.c		vbyte.c \
		phrasezipread.c	phrasesrch.c	phrasebuild.c \
		phrasestop.c	stoptree.c	secondtree.c \
		phrasezip.c	framehash.c	phrasezipwrite.c \
		qryzipread.c	matrix.c	testgolomb.c


HFILES		= \
		../include/def.h	../include/seqtree.h	../include/timeaway.h \
		../include/iupac.h	../include/stop.h	../include/wild.h \
		../include/zipdef.h	../include/framehash.h	../include/matrix.h

DEPEND		= $(HFILES) Makefile

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #


.c.o:
	$(CC) $(CFLAGS) -c $< 

all:	$(BINARIES) 

phrasebuild: ../bin/phrasebuild

phrasesrch: ../bin/phrasesrch

phrasecli: ../bin/phrasecli

buildmap: ../bin/buildmap

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

libcgic.a: cgic.o cgic.h
	rm -f libcgic.a
	$(AR) rc libcgic.a cgic.o

capture: capture.o libcgic.a
	gcc capture.o -o capture ${LIBS}

../bin/phrasecli: phrasecli.o $(HFILES)
	$(CC) $(CFLAGS) -o ../bin/phrasecli phrasecli.o libnet.a libcgic.a $(LIBS) 

../bin/phrasebuild: phrasebuild.o documentread.o gramhash.o gramtree.o hughtree.o \
		makeindex.o merge.o sort.o vbyte.o vec.o \
		$(HFILES)
	$(CC) $(CFLAGS) -o ../bin/phrasebuild phrasebuild.o documentread.o gramhash.o \
		gramtree.o hughtree.o makeindex.o merge.o \
		sort.o vbyte.o vec.o $(LIBS) 

../bin/phrasesrch: phrasesrch.o gramhash.o gramtree.o hughtree.o \
		sort.o vbyte.o vec.o \
		$(HFILES)
	$(CC) $(CFLAGS) -o ../bin/phrasesrch phrasesrch.o gramhash.o \
		gramtree.o hughtree.o sort.o \
		vbyte.o vec.o $(LIBS) 

../bin/buildmap: buildmap.o vbyte.o $(HFILES)
	$(CC) $(CFLAGS) -o ../bin/buildmap buildmap.o vbyte.o $(LIBS)

../bin/testgolomb: testgolomb.o vec.o vbyte.o $(HFILES)
	$(CC) $(CFLAGS) -o ../bin/testgolomb testgolomb.o vec.o vbyte.o $(LIBS)

../bin/relevance.setup: relevance.setup.o $(HFILES)
	$(CC) $(CFLAGS) -o ../bin/relevance.setup relevance.setup.o $(LIBS)

# # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # # #

clean:
	/bin/rm -f a.out core *.o *~ $(BINARIES) 

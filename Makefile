# Makefile for ddfs-tools
#
VERSION = 1.1.0
CC = gcc
CFLAGS = -W -O2
TARGETS = readdisk writedisk readfiles writefiles hexdiff
WINTARGETS = $(TARGETS:=.exe)
SOURCES = rwdisk.c readdisk.c writedisk.c readfiles.c writefiles.c \
	hexdiff.c getline.c
OBJECTS = $(SOURCES:.c=.o)
DEPENDENCIES =  $(SOURCES:.c=.d)

.PHONY: default clean all test touch dist windist

default: all

clean:
	rm -f $(TARGETS) $(WINTARGETS) $(OBJECTS) $(DEPENDENCIES) *~ test/*~

all: $(TARGETS)

strip: all
	strip $(TARGETS)

winstrip: all
	strip $(WINTARGETS)

indent:
	indent *.c *.h

test: all
	cd test; ./test.sh; cd ..

touch:
	touch *; touch test/*;

dist: clean touch
	cd ..; tar zcvf ddfs-$(VERSION).tgz ddfs-$(VERSION); \
        cd ddfs-$(VERSION); mv ../ddfs-$(VERSION).tgz .;

windist: clean touch winstrip
	mkdir ddfs-$(VERSION); cp *.exe ddfs-$(VERSION); \
        cp AUTHORS AUTHORS.txt; cp CHANGELOG CHANGELOG.txt; \
        cp COPYING COPYING.txt; cp INSTALL INSTALL.txt; cp README README.txt; \
        unix2dos *.txt; mv *.txt ddfs-$(VERSION); \
        cp -r test ddfs-$(VERSION); \
        zip -r ddfs-$(VERSION)-win32.zip ddfs-$(VERSION); \
        rm -rf ddfs-$(VERSION)

# include dependencies
include $(SOURCES:.c=.d)

# generate dependencies
%.d: %.c
	$(CC) -MM $(CFLAGS) $< > $@.$$$$; \
	sed 's,\($*\)\.o[ :]*,\1.o $@ : ,g' < $@.$$$$ > $@; \
	rm -f $@.$$$$

# compile objects
%.c.o:
	$(CC) -c $(CFLAGS) $< -o $@

# link targets
readdisk: readdisk.c rwdisk.o 
	$(CC) $(CFLAGS) -DREADDISK_MAIN readdisk.c rwdisk.o -o readdisk 

writedisk: writedisk.c rwdisk.o getline.o writefiles.o
	$(CC) $(CFLAGS) -DWRITEDISK_MAIN writedisk.c rwdisk.o getline.o  \
	writefiles.o -o writedisk

readfiles: readfiles.c rwdisk.o
	$(CC) $(CFLAGS) -DREADFILES_MAIN readfiles.c rwdisk.o -o readfiles

writefiles: writefiles.c rwdisk.o getline.o
	$(CC) $(CFLAGS) -DWRITEFILES_MAIN writefiles.c rwdisk.o getline.o -o \
	writefiles

hexdiff: hexdiff.o rwdisk.o
	$(CC) $(CFLAGS) hexdiff.c rwdisk.o -o hexdiff



/*
 * hexdiff.c
 *
 * This file is a part of ddfs-tools.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * (C) 2005 Jesper Blynel <jesper@blynel.dk>
 * 
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rwdisk.h"

int main(int argc, char **argv)
{
  int verbose = 0;
  char *filename1;
  char *filename2;
  FILE *file1;
  FILE *file2;
  byte *buf1;
  byte *buf2;
  int buffersize = 16;
  unsigned int pos;
  int bytecount1;
  int bytecount2;
  int ok;
  int i;
  int offset = 0;
  int retval = 0;

  /* parse command line arguments */
  if (argc < 3) {
    fprintf(stdout, "Usage: %s [-v] <file1> <file2> [<offset>]\n", argv[0]);
    exit(EXIT_FAILURE);
  } else if (!strcmp(argv[1], "-v")) {
    verbose = 1;
    argv++;
    argc--;
  }

  if (argc < 4) {
    filename1 = argv[1];
    filename2 = argv[2];
  } else {
    filename1 = argv[1];
    filename2 = argv[2];
    offset = atoi(argv[3]);
    fprintf(stdout, "offset = %i\n", offset);
  }

  /* check if filesizes match */
  if (get_filesize(filename1) != get_filesize(filename2)) {
    fprintf(stderr, "Error: Filesizes do not match\n");
    fprintf(stderr, "%s: %i bytes\n", filename1, get_filesize(filename1));
    fprintf(stderr, "%s: %i bytes\n", filename2, get_filesize(filename2));
    exit(EXIT_FAILURE);
  }

  /* open files */
  if ((file1 = fopen(filename1, "rb")) == NULL) {
    fprintf(stderr, "Error reading file: %s\n", filename1);
    exit(EXIT_FAILURE);
  }
  if ((file2 = fopen(filename2, "rb")) == NULL) {
    fprintf(stderr, "Error reading file: %s\n", filename2);
    exit(EXIT_FAILURE);
  }

  /* allocate buffers */
  buf1 = (byte *) malloc(buffersize * sizeof(char));
  buf2 = (byte *) malloc(buffersize * sizeof(char));
  if (buf1 == NULL || buf2 == NULL) {
    fprintf(stderr,"Error: memory allocation failed\n");
    exit(EXIT_FAILURE);
  }

  if (offset > 0) {

    /* seek offset */
    fseek(file1, offset, SEEK_SET);
    fseek(file2, offset, SEEK_SET);
    pos = offset;
  } else {
    pos = 0;
  }

  ok = 1;

  while (ok) {
    bytecount1 = fread(buf1, 1, buffersize, file1);
    bytecount2 = fread(buf2, 1, buffersize, file2);

    if (bytecount1 != bytecount2) {
      fprintf(stdout, "0x%08X different filesizes\n", pos);
      ok = 0;
    } else if (memcmp(buf1, buf2, buffersize) != 0) {

      for (i = 0; i < buffersize; i++) {
	if (buf1[i] != buf2[i])
	  break;
      }
      fprintf(stdout, "0x%X:\n< ", (pos + i));

      for (i = 0; i < buffersize; i++) {
	fprintf(stdout, "%02x ", buf1[i]);
      }
      fprintf(stdout, "\n> ");

      for (i = 0; i < buffersize; i++) {
	fprintf(stdout, "%02x ", buf2[i]);
      }
      fprintf(stdout, "\n  ");

      for (i = 0; i < buffersize; i++) {
	if (buf1[i] != buf2[i]) {
	  fprintf(stdout, "^^ ");
	} else {
	  fprintf(stdout, "   ");
	}
      }
      fprintf(stdout, "\n");
      retval = 1;

    } else if (bytecount1 == 0) {
      if (verbose) {
	fprintf(stderr,"hexdiff: %s and %s are identical\n", 
		filename1, filename2);
      }
      ok = 0;
    }

    pos += buffersize;
  }

  /* clean up */
  free(buf2);
  free(buf1);
  fclose(file2);
  fclose(file1);

  return retval;
}

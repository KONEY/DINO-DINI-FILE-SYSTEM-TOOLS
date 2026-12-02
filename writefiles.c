/*
 * writefiles.c 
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

#ifdef WIN32
#include "getline.h"
#else
#define _GNU_SOURCE
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include "rwdisk.h"
#include "writefiles.h"

int writefiles(int argc, char **argv)
{
  byte *buf;
  FILE *file;
  char *indir;
  char *outfile;
  char *line;
  char filename[FILENAME_SIZE + 1];
  char cwd[MAX_PATH];
  int pos;
  int size;
  int offset;
  int len;
  int headersize;
  int bodysize;
  int filesize;
  int nfiles;
  int n;

  /* parse command line arguments */
  if (argc != 3) {
    fprintf(stderr, "Usage: %s <dir> <file>\n", argv[0]);
    exit(EXIT_FAILURE);
  } else {
    indir = argv[1];
    outfile = argv[2];
  }

  /* save current directory */
  if (getcwd(cwd, MAX_PATH) == NULL) {
    fprintf(stderr, "Error getting current directory name\n");
    exit(EXIT_FAILURE);
  }

  /* enter indir */
  if (chdir(indir) < 0) {
    fprintf(stderr, "Error entering directory: %s\n", indir);
    exit(EXIT_FAILURE);
  }

  /* open .files.txt */
  file = fopen(FILES_FILE, "r");
  if (file == NULL) {
    fprintf(stderr, "Error reading: %s\n", FILES_FILE);
    exit(EXIT_FAILURE);
  }

  /* allocate line */
  n = MAX_PATH;
  line = (char *) malloc(n * sizeof(char));
  if (line == NULL) {
    fprintf(stderr,"Error: memory allocation failed\n");
    exit(EXIT_FAILURE);
  }

  /* get size by adding filesizes */
  bodysize = 0;
  nfiles = 0;

  while ((len = getline(&line, &n, file)) > 0) {

    /* skip comments */
    if (line[0] != '#') {

      /* strip newline */
      if (line[len - 1] == '\n') {
	line[len - 1] = '\0';
      }

      /* strip carriage return */
      if (line[len - 2] == '\r') {
	line[len - 2] = '\0';
      }

      /* check size */
      if (strlen(line) > FILENAME_SIZE) {
	fprintf(stderr, "Error: %s - filenames greater than ", line);
	fprintf(stderr, "%i characters not allowed\n", FILENAME_SIZE);
	exit(EXIT_FAILURE);
      }

      /* copy to filename */
      strncpy(filename, line, FILENAME_SIZE + 1);

      /* update bodysize */
      bodysize += get_filesize(filename);

      /* update filecount */
      nfiles++;
    }
  }
  headersize = nfiles * FILEENTRY_SIZE;
  size = 4 + headersize + bodysize;

  fprintf(stdout, "-----------------------------------------");
  fprintf(stdout, "------------------------\n");
  fprintf(stdout, "size   0x%05x = %6i bytes\n", size, size);
  fprintf(stdout, "header 0x%05x = %6i bytes\n", headersize, headersize);
  fprintf(stdout, "body   0x%05x = %6i bytes\n", bodysize, bodysize);
  fprintf(stdout, "-----------------------------------------");
  fprintf(stdout, "------------------------\n");

  /* allocate buffer */
  buf = (byte *) malloc(size * sizeof(byte));
  if (buf == NULL) {
    fprintf(stderr,"Error: memory allocation failed\n");
    exit(EXIT_FAILURE);
  }

  /* build file-filetable */
  SetLong(buf, headersize);
  rewind(file);

  pos = 4;
  offset = 0;

  while ((len = getline(&line, &n, file)) > 0) {

    /* skip comments */
    if (line[0] != '#') {

      /* strip newline */
      if (line[len - 1] == '\n') {
	line[len - 1] = '\0';
      }

      /* strip carriage return */
      if (line[len - 2] == '\r') {
	line[len - 2] = '\0';
      }

      /* copy to filename */
      strncpy(filename, line, FILENAME_SIZE + 1);

      /* write fileentry to buf */
      write_filefileentry(buf, pos, filename, offset);
      pos += FILEENTRY_SIZE;
      offset += get_filesize(filename);
    } 
  }

  fclose(file);

  /* verify file-filetable */
  verify_filefiletable(buf, size, headersize);

  /* read files */
  pos = 4;

  while (pos < 4 + headersize) {
    parse_filefileentry(buf, pos, filename, &offset);
    offset += 4 + headersize;
    filesize = get_filesize(filename);
    read_file(buf, filename, offset, filesize);
    pos += FILEENTRY_SIZE;
  }

  /* prettyprint file-filetable */
  prettyprint_filefiletable(buf, size, headersize);

  /* leave directory */
  if (chdir(cwd) < 0) {
    fprintf(stderr, "Error entering directory: %s\n", cwd);
    exit(EXIT_FAILURE);
  }

  /* write outfile */
  n = write_file(buf, outfile, 0, size);
  if (n != size) {
    fprintf(stderr, "Error writing %s - only %i bytes written\n", outfile, n);
    exit(EXIT_FAILURE);
  }
  
  /* clean up */
  free(buf);
  free(line);

  return 0;
}

#ifdef WRITEFILES_MAIN
int main(int argc, char **argv)
{
  return writefiles(argc, argv);
}
#endif				// WRITEFILES_MAIN

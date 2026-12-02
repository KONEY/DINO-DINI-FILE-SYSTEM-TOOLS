/*
 * writedisk.c 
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
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include <sys/stat.h>
#include "rwdisk.h"
#include "writefiles.h"

int writedisk(int argc, char **argv)
{
  byte *buf;
  FILE *file;
  char *indir;
  char *outfile;
  char *line;
  char filename[FILENAME_SIZE + 1];
  char cwd[MAX_PATH];
  char filesdir[FILENAME_SIZE + 2];
  int pos;
  int size;
  int offset;
  int n;
  int len;
  int deep = 0;
  struct stat statbuf;

  /* parse command line arguments */
  if (argc != 3 && argc != 4) {
    fprintf(stderr, "Usage: %s [-d] <dir> <adf-image>\n", argv[0]);
    exit(EXIT_FAILURE);
  } else if (argc == 4) {
    if (strcmp(argv[1], "-d")) {
      fprintf(stderr, "Unknown option: %s\n", argv[1]);
      fprintf(stderr, "Usage: %s [-d] <dir> <adf-image>\n", argv[0]);
      exit(EXIT_FAILURE);
    }
    deep = 1;
    argv++;
  }
  indir = argv[1];
  outfile = argv[2];

  /* save current directory */
  if (getcwd(cwd, MAX_PATH) == NULL) {
    fprintf(stderr, "Error getting current directory name\n");
    exit(EXIT_FAILURE);
  }

  /* allocate zero-initialized floppy buffer */
  buf = (byte *) calloc(DD_FLOPPY_SIZE, sizeof(byte));
  if (buf == NULL) {
    fprintf(stderr,"Error: memory allocation failed\n");
    exit(EXIT_FAILURE);
  }

  /* enter directory */
  if (chdir(indir) < 0) {
    fprintf(stderr, "Error entering directory: %s\n", indir);
    exit(EXIT_FAILURE);
  }

  /* read bootblock */
  read_file(buf, BOOTBLOCK_FILE, BOOTBLOCK_OFFSET, BOOTBLOCK_SIZE);

  /* check header */
  if (strncmp((const char *) buf, "DOS\0", 4) != 0) {
    fprintf(stdout, "Warning: Not a Dino Dini disk (anymore)!\n");
  }

  /* check checksum! */
  if ((unsigned int) GetLong(buf + 4) != compute_checksum(buf)) {
    fprintf(stdout, "Warning: Wrong bootblock checksum ...");
    fflush(stdout);
    SetLong(buf + 4, compute_checksum(buf));
    fprintf(stdout, " fixed\n");
  } else {
    fprintf(stdout, "bootblock checksum ok!\n");
  }

  /* clear filename */
  memset(filename, 0, FILENAME_SIZE + 1);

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

  /* if deep - check for directories created by readfiles */
  if (deep) {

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
	strncpy(filename, line, strlen(line) + 1);

	/* create directory name */
	sprintf(filesdir, ".%s", filename);

	/* writefiles if directory exists */
	if (stat(filesdir, &statbuf) == 0 && S_ISDIR(statbuf.st_mode)) {
	  argc = 3;
	  argv[1] = filesdir;
	  argv[2] = filename;
	  fprintf(stdout, "------------------------------------------------------\n");
	  fprintf(stdout, "writefiles %s %s\n", argv[1], argv[2]);
	  writefiles(argc, argv);
	}
	
	pos += FILEENTRY_SIZE;
      }
    }
  }

  /* build filetable */

  if (deep) {
    rewind(file);
  }

  pos = FILETABLE_OFFSET;
  offset = FILES_BLOCKOFFSET;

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
      strncpy(filename, line, strlen(line) + 1);

      /* get filesize */
      size = get_filesize(filename);

      /* write fileentry to buf */
      write_fileentry(buf, pos, filename, offset, size);
      pos += FILEENTRY_SIZE;
      offset += size / BSIZE + (size % BSIZE ? 1 : 0);
    }
  }

  fclose(file);

  /* verify filetable */
  verify_filetable(buf);

  /* prettyprint filetable */
  prettyprint_filetable(buf);

  /* read files */
  pos = FILETABLE_OFFSET;

  while (buf[pos] != 0 && pos < FILETABLE_OFFSET + FILETABLE_SIZE) {
    parse_fileentry(buf, pos, filename, &offset, &size);
    read_file(buf, filename, offset, size);
    pos += FILEENTRY_SIZE;
  }

  /* leave directory */
  if (chdir(cwd) < 0) {
    fprintf(stderr, "Error entering directory: %s\n", cwd);
    exit(EXIT_FAILURE);
  }

  /* write outfile */
  fprintf(stdout, "------------------------------------------------------\n");

  n = write_file(buf, outfile, 0, DD_FLOPPY_SIZE);
  if (n != DD_FLOPPY_SIZE) {
    fprintf(stderr, "Error writing %s - only %i bytes written\n", outfile, n);
    exit(EXIT_FAILURE);
  }

  /* clean up */
  free(line);
  free(buf);

  return 0;
}

#ifdef WRITEDISK_MAIN
int main(int argc, char **argv)
{
  return writedisk(argc, argv);
}
#endif				// WRITEDISK_MAIN

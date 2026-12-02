/* 
 * rwdisk.c 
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
 * Copyright 2005 (C) Jesper Blynel <jesper@blynel.dk>
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#include "rwdisk.h"

/* read from file to buffer */
int read_file(byte * buf, char *filename, int offset, int size)
{
  FILE *file;
  int filesize;
  int n;

  filesize = get_filesize(filename);

  if ((file = fopen(filename, "rb")) == NULL) {
    fprintf(stderr, "Error reading file: %s\n", filename);
    exit(EXIT_FAILURE);
  }

  n = fread(&buf[offset], 1, size, file);

  if (n != size) {
    fprintf(stderr, "Error reading %s - only read %i bytes\n", filename, n);
    exit(EXIT_FAILURE);
  }

  fprintf(stdout, "read   %6i bytes from %s\n", n, filename);

  fclose(file);

  return n;
}

/* write from buffer to file */
int write_file(byte * buf, char *filename, int offset, int size)
{
  FILE *file;
  int n;

  if ((file = fopen(filename, "wb")) == NULL) {
    fprintf(stderr, "Error writing file: %s\n", filename);
    exit(EXIT_FAILURE);
  }

  n = fwrite(&buf[offset], 1, size, file);

  fprintf(stdout, "wrote  %6i bytes to %s\n", n, filename);

  fclose(file);

  return n;
}

/* get filesize - using stat */
int get_filesize(char *filename)
{
  struct stat statbuf;

  if (stat(filename, &statbuf) != 0) {
    fprintf(stderr, "Error: ");
    switch (errno) {
    case EACCES:
      fprintf(stderr, "Permission denied: ");
      break;
    case ENOENT:
      fprintf(stderr, "File not found: ");
      break;
    default:
      fprintf(stderr, "Errno = %i: ", errno);
      break;
    }
    fprintf(stderr, "%s\n", filename);

    exit(EXIT_FAILURE);
  }

  return statbuf.st_size;
}

/* compute bootblock checksum */
unsigned int compute_checksum(byte * buf)
{
  unsigned int checksum, newchecksum, precsum;
  unsigned int i;

  /* save checksum */
  checksum = GetLong(buf + 4);

  /* clear checksum */
  memset(buf + 4, 0, 4);

  newchecksum = 0;
  for (i = 0; i < BOOTBLOCK_SIZE / sizeof(unsigned int); i++) {
    precsum = newchecksum;
    if ((newchecksum += GetLong(buf + i * 4)) < precsum) {
      ++newchecksum;
    }
  }
  newchecksum = ~newchecksum;

  /* restore checksum */
  SetLong(buf + 4, checksum);

  /* return new checksum */
  return newchecksum;
}

/* parse fileentry at pos in buffer and return filename, offset, and size */
void parse_fileentry(byte * buf, int pos, char *filename, int *offset,
		     int *size)
{
  memcpy(filename, &buf[pos], FILENAME_SIZE);
  *offset = BSIZE * ((buf[pos + 12] << 4) + (buf[pos + 13] >> 4));
  *size = ((buf[pos + 13] & 0x0F) << 16) + (buf[pos + 14] << 8) +
      buf[pos + 15];
}

/* write fileentry at pos in buffer given filename, offset, and size */
void write_fileentry(byte * buf, int pos, char *filename, int offset, int size)
{
  memcpy(&buf[pos], filename, FILENAME_SIZE);
  buf[pos + 12] = offset >> 4;
  buf[pos + 13] = offset << 4 | (0x0F & size >> 16);
  buf[pos + 14] = size >> 8;
  buf[pos + 15] = size;
}

/* print filetable to stdout */
void prettyprint_filetable(byte * buf)
{
  char filename[FILENAME_SIZE + 1];
  int pos = FILETABLE_OFFSET;
  int size;
  int offset;

  filename[FILENAME_SIZE] = '\0';

  fprintf(stdout, "------------------------------------------------------\n");
  fprintf(stdout, "filename      begin    end      size\n");
  fprintf(stdout, "------------------------------------------------------\n");

  while (buf[pos] != 0 && pos < FILETABLE_OFFSET + FILETABLE_SIZE) {
    parse_fileentry(buf, pos, filename, &offset, &size);
    fprintf(stdout, "%-12s", filename);
    fprintf(stdout, "  0x%05x  0x%05x", offset, offset + size);
    fprintf(stdout, "  0x%05x = %6i bytes\n", size, size);
    pos += FILEENTRY_SIZE;
  }

  fprintf(stdout, "------------------------------------------------------\n");
  fprintf(stdout, "total    %4i blocks = %6i bytes\n",
	  DD_FLOPPY_SIZE / BSIZE, DD_FLOPPY_SIZE);
  fprintf(stdout, "used     %4i blocks = %6i bytes\n", offset / BSIZE, offset);
  fprintf(stdout, "free     %4i blocks = %6i bytes\n",
	  (DD_FLOPPY_SIZE - offset) / BSIZE, DD_FLOPPY_SIZE - offset);
  fprintf(stdout, "------------------------------------------------------\n");
}

/* verify filetable */
void verify_filetable(byte *buf)
{
  char filename[FILENAME_SIZE + 1];
  int pos = FILETABLE_OFFSET;
  int size;
  int offset;
  int prevpos = FILETABLE_OFFSET + FILETABLE_SIZE;

  filename[FILENAME_SIZE] = '\0';

  while (buf[pos] != 0 && pos < FILETABLE_OFFSET + FILETABLE_SIZE) {
    parse_fileentry(buf, pos, filename, &offset, &size);
    
    if (offset < prevpos || offset < FILETABLE_OFFSET + FILETABLE_SIZE ||
	offset + size >= DD_FLOPPY_SIZE) {
      fprintf(stderr, "Error: Illegal fileentry\n");
      fprintf(stderr, "%-12s", filename);
      fprintf(stderr, "  0x%05x  0x%05x", offset, offset + size);
      fprintf(stderr, "  0x%05x = %6i bytes\n", size, size);
      exit(EXIT_FAILURE);
    }
    
    prevpos = offset + size;
    pos += FILEENTRY_SIZE;
  }
}



/* parse file-fileentry at pos in buffer and return filename and offset */
void parse_filefileentry(byte * buf, int pos, char *filename, int *offset)
{
  memcpy(filename, &buf[pos], FILENAME_SIZE);
  *offset = GetLong(buf + pos + FILENAME_SIZE);
}

/* write fileentry at pos in buffer given filename and filesize */
void write_filefileentry(byte * buf, int pos, char *filename, int offset)
{
  memcpy(&buf[pos], filename, FILENAME_SIZE);
  SetLong(buf + pos + FILENAME_SIZE, offset);
}

/* parse possible iff-header, and if ok return filesize and image dimentions */
void parse_iffheader(byte * buf, int pos, int *isiff, int *filesize,
		     int *width, int *height)
{
  if (strncmp("FORM", (char *) &buf[pos], 4) == 0) {
    /* iff-file */
    *isiff = 1;

    /* next 4 bytes contain size - 8 */
    *filesize = GetLong(buf + pos + 4) + 8;

    /* byte 20-21 contains image width and byte 22-23 image height */
    *width = GetShort(buf + pos + 20);
    *height = GetShort(buf + pos + 22);
  } else {
    *isiff = 0;
  }
}

/* print file-filetable to stdout */
void prettyprint_filefiletable(byte * buf, int size, int headersize)
{
  char filename[FILENAME_SIZE + 1];
  int pos = 4;
  int filesize;
  int offset;
  int width;
  int height;
  int isiff;

  filename[FILENAME_SIZE] = '\0';

  fprintf(stdout, "----------------------------------------");
  fprintf(stdout, "-------------------------\n");
  fprintf(stdout, "filename      begin    end      filesize");
  fprintf(stdout, "                imagesize\n");
  fprintf(stdout, "----------------------------------------");
  fprintf(stdout, "-------------------------\n");

  while (pos < 4 + headersize) {
    parse_filefileentry(buf, pos, filename, &offset);
    offset += 4 + headersize;
    parse_iffheader(buf, offset, &isiff, &filesize, &width, &height);

    if (!isiff) {

      /* find filesize */
      if (pos < 4 + headersize - FILEENTRY_SIZE) {

	/* subtract offset from next offset to get filesize */
	filesize = GetLong(buf + pos + FILEENTRY_SIZE + FILENAME_SIZE) -
	    (offset - 4 - headersize);
      } else {

	/* subtract offset from total size to get filesize */
	filesize = size - offset;
      }
    }

    fprintf(stdout, "%-12s", filename);
    fprintf(stdout, "  0x%05x  0x%05x", pos, pos + filesize);
    fprintf(stdout, "  0x%05x = %6i bytes", filesize, filesize);
    if (isiff) {
      fprintf(stdout, "  %i x %i\n", width, height);
    } else {
      fprintf(stdout, "  data\n");
    }

    pos += FILEENTRY_SIZE;
  }

  fprintf(stdout, "----------------------------------------");
  fprintf(stdout, "-------------------------\n");
}

/* verify file-filetable */
void verify_filefiletable(byte * buf, int size, int headersize) {

  char filename[FILENAME_SIZE + 1];
  int pos = 4;
  int offset;

  filename[FILENAME_SIZE] = '\0';

  while (pos < 4 + headersize) {
    parse_filefileentry(buf, pos, filename, &offset);
    offset += 4 + headersize;

    if (offset >= size) {
      fprintf(stderr, "Error: Illegal filefileentry at pos: %i\n", pos);
      exit(EXIT_FAILURE);
    }
    pos += FILEENTRY_SIZE;
  }
}

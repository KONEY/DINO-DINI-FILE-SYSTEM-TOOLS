/* 
 * rwdisk.h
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

#ifndef _RWDISK_H
#define _RWDISK_H

#define BSIZE               512
#define SECTOR              11
#define TRACK               2
#define CYL                 80
#define DD_FLOPPY_SIZE      BSIZE * SECTOR * TRACK * CYL

#define BOOTBLOCK_OFFSET    0
#define BOOTBLOCK_SIZE      2*BSIZE
#define FILETABLE_OFFSET    2*BSIZE
#define FILETABLE_SIZE      BSIZE*4
#define FILEENTRY_SIZE      16
#define FILENAME_SIZE       12
#define FILES_BLOCKOFFSET   11

#define byte                unsigned char

#define BOOTBLOCK_FILE      ".bootblock"
#define FILETABLE_FILE      ".filetable"
#define FILES_FILE          ".files.txt"

#ifdef WIN32
#define PATH_SEPERATOR      "\\"
#else
#define PATH_SEPERATOR       "/"
#define MAX_PATH             260
#endif

#define GetShort(p) ((p)[0]<<8 | (p)[1])
#define GetLong(p) (GetShort(p) << 16 | GetShort(p+2))

#define SetShort(p,v) { (p)[0] = v >> 8;  (p)[1] = v; }
#define SetLong(p,v) { SetShort(p, v >> 16); SetShort(p+2, v); }

/* read from file to buffer - returns number of bytes read */
extern int read_file(byte * buf, char *filename, int offset, int size);

/* write from buffer to file - return number of bytes written */
extern int write_file(byte * buf, char *filename, int offset, int size);

/* get file-size */
int get_filesize(char *filename);

/* compute bootblock checksum */
extern unsigned int compute_checksum(byte * buf);

/* parse fileentry at pos in buffer and return filename, offset, and size */
extern void parse_fileentry(byte * buf, int pos, char *filename,
			    int *offset, int *size);

/* write fileentry at pos in buffer given filename, offset, and size */
extern void write_fileentry(byte * buf, int pos, char *filename,
			    int offset, int size);

/* print filetable to stdout */
extern void prettyprint_filetable(byte * buf);

/* verify filetable */
extern void verify_filetable(byte *buf);

/* parse file-fileentry at pos in buffer and return filename and offset */
extern void parse_filefileentry(byte * buf, int pos, char *filename,
				int *offset);

/* write fileentry at pos in buffer given filename and filesize */
extern void write_filefileentry(byte * buf, int pos, char *filename,
				int filesize);

/* parse possible iff-header, and if ok return filesize and image dimentions */
extern void parse_iffheader(byte * buf, int pos, int *isiff, int *filesize,
			    int *width, int *height);

/* print file-filetable to stdout */
extern void prettyprint_filefiletable(byte * buf, int size, int offset);

/* verify file-filetable */
extern void verify_filefiletable(byte * buf, int size, int headersize);

/* readdisk */
extern int readdisk(int argc, char **argv);

/* writedisk */
extern int readdisk(int argc, char **argv);

/* readfiles */
extern int readfiles(int argc, char **argv);

/* writefiles */
extern int writefiles(int argc, char **argv);

#endif				// _RWDISK_H

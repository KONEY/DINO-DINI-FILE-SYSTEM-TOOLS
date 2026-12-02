DINO DINI FILE SYSTEM TOOLS
---------------------------

Tools for extracting files from Player Manager, Kick Off 2 + Add-ons and Goal!

For latest realease and more information visit:

http://www.kickoffworld.net/wiki/index.php?title=Dino_Dini_File_System

PROGRAMS INCLUDED
-----------------

  readdisk.exe   - extracts files from adf-image to directory
  writedisk.exe  - writes back adf-image from files in directory
  readfiles.exe  - extracts files within file to directory
  writefiles.exe - writes back file from files in directory to single file
  hexdiff.exe    - prints out differences in binary files

  All programs are to be used from the shell (DOS-prompt). To to able to
  execute the program from any directory either add this directory to
  your PATH in 'My Computer'->'System'->'Advanced'->'Environment
  Variables' or copy them to a directory in your PATH.

DESCRIPTIONS 
------------

readdisk.exe

  Usage: readdisk.exe <adf-image>

  Description:

  UAE's readdisk only understands DOS-disks. This is the readdisk for 
  Dino Dini adf-images. Every file on the disk plus the bootblock and the
  filetable and a file which lists the files is written to a directory. 
 
  Example: readdisk.exe kickoff2.adf 
             
           - resulting files are written to directory 'kickoff2' 

  Notes:

  Should work on :  Player Mananger, Data Disks, Kick Off 2 + add-ons and Goal

  Doesn't work on:  Kick Off and Kick Off - Extra Time

writedisk.exe

  Usage: writedisk.exe [-d] <dir> <adf-image>

  Description:

  writedisk takes a directory created by readdisk and creates an
  <adf-image> containing the bootblock, the filetable and the files. The
  files to be written are listed in a text-file call '.files.txt'. To
  add more files to the adf-image copy the files to the directory and
  add a line with the name of each new file to '.files.txt'. Note: The
  order is important. In Player Manager 'manager.prg' should be the
  first file and in Kick Off 2 'kickoff2.prg' should be the first
  file. To be safe add additional files below the existing ones.

  Options: -d  - Deep write. Will check for directories created by readfiles 
                 and call writefiles on these directories before writing the 
                 adf-image

  Example: readdisk.exe kickoff2.adf  

           ...hack the files...

           writedisk.exe kickoff2 mykickoff2.adf

readfiles.exe

  Usage: readfiles.exe <file>

  Description:

  readfiles can extract files within files and "hidden" files from Dino
  Dini games. The files 'sprites.dat' and 'pitches.dat' on the Kick Off
  2 floppy are examples of files within files. Furthermore if you do an
  uncompressed savestate when Kick Off 2 is running in an emulator you
  can find more files. Open the savestate in a hexeditor and look for
  filenames which differ from the one's extracted with readdisk. When
  you find a candidate do a search using this filename until you find
  something looking like a filetable. The filetable syntax is slightly
  different from the global filetables syntax. Save a chunk of the
  save-state starting with the filetable to a seperat file. Use
  readdfiles on this file. readfiles will create a directory with the
  extracted files. You can modify the files (for example the sprites or
  the pitches) and write them back to a single file using writefiles.

  Example: readdisk.exe kickoff2.adf
           cd kickoff2
           readfiles.exe pitches.dat
           readfiles.exe sprites.dat

  The file 'test.dat' in the test directory contains files extracted from
  a Kick Off 2 savestate.

  Example: readfiles.exe test.dat

writefiles.exe

  Usage: writefiles.exe <dir> <file>

  Description:

  writefiles takes a directory created by readfiles and creates a single
  file containing files. The files to be written are listed in a
  text-file call '.files.txt'. To add more files copy them to the
  directory and add a line with the name of each new file to
  '.files.txt'.

  Example: readdisk.exe kickoff2.adf
           cd kickoff2
           readfiles.exe pitches.dat
           cd .pitches.dat
           ...modify pitch bitmaps..
           cd ..
           writefiles .pitches.dat pitches.dat
           cd ..
           writedisk kickoff2 mykickoff2.adf           

hexdiff.exe

  Usage: hexdiff.exe [-v] <file1> <file2> [<offset>]

  Options: -v  - verbose. Print message if files are identical.

  Description:

  hexdiff is a very stupid 'diff' for hexfiles. It takes two files,
  compares them 16 bytes at a time, starting at offset <offset>, and
  prints out differences. It does not look for similarites at diffrent
  positions. Useless (and slow) if the files differ a lot, but usefull
  for almost identical files.

  Example: hexdiff.exe test.adf test2.adf

--

Copyright 2005 (C) Jesper Blynel <jesper@blynel.dk>

This software is released under the terms of the Gnu Public Licence (GPL). 
See COPYING for more information.



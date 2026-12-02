@echo on
..\readdisk test.adf
@echo off 
PAUSE

@echo on
..\readfiles test\pitches.dat
@echo off 
PAUSE

@echo on
..\readfiles test\sprites.dat
@echo off
PAUSE
del /S /Q test\pitches.dat

@echo on
..\writefiles test\.pitches.dat test\pitches.dat
@echo off
PAUSE
del /S /Q test\sprites.dat

@echo on
..\writefiles test\.sprites.dat test\sprites.dat
@echo off
PAUSE 

@echo on
..\writedisk -d test test2.adf
@echo off
PAUSE
rmdir /S /Q test 

@echo on
..\hexdiff -v test.adf test2.adf
@echo off
PAUSE 
del /S /Q test2.adf

@echo on
..\readfiles test.dat
@echo off 
PAUSE 

@echo on
..\writefiles .test.dat test2.dat
@echo off 
PAUSE 

@echo on
..\hexdiff -v test.dat test2.dat
@echo off
PAUSE
rmdir /S /Q .test.dat
del /S /Q test2.dat

@echo on

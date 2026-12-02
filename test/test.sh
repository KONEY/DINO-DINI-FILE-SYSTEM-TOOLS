#!/bin/sh 

rm -rf test2.adf .test.dat test2.dat test.log

# readdisk test
../readdisk test.adf > test.log
if [ $? = "0" ]; then
    echo "readdisk.....OK"
else
    echo "readdisk.....ERROR"
    exit 1
fi

# readfiles test
../readfiles test/pitches.dat  > test.log
if [ $? = "0" ]; then
    echo "readfiles....OK"
else
    echo "readfiles....ERROR"
    exit 1
fi

rm -f test/pitches.dat

# readfiles test
../readfiles test/sprites.dat > test.log
if [ $? = "0" ]; then
    echo "readfiles....OK"
else
    echo "readfiles....ERROR"
    exit 1
fi

rm -f test/sprites.dat

# writefiles test
rm -f test/pitches.dat
../writefiles test/.pitches.dat test/pitches.dat > test.log
if [ $? = "0" ]; then
    echo "writefiles...OK"
else
    echo "writefiles...ERROR"
    exit 1
fi

# writefiles test
rm -f test/sprites.dat
../writefiles test/.sprites.dat test/sprites.dat > test.log
if [ $? = "0" ]; then
    echo "writefiles...OK"
else
    echo "writefiles...ERROR"
    exit 1
fi

# writedisk test
../writedisk -d test test2.adf  > test.log
if [ $? = "0" ]; then
    echo "writedisk....OK"
else
    echo "writedisk....ERROR"
    exit 1
fi

# clean up
rm -rf test 

# hexdiff test
../hexdiff test.adf test2.adf > test.log

if [ $? = "0" ]; then
    echo "hexdiff......OK"
    rm -rf test2.adf
else
    echo "hexdiff......WARNING: test.adf and test2.adf differ"
    echo "see test.log for more information"
    exit 1
fi

# readfiles test
../readfiles test.dat  > test.log
if [ $? = "0" ]; then
    echo "readfiles....OK"
else
    echo "readfiles....ERROR"
    exit 1
fi

# writefiles test
../writefiles .test.dat test2.dat  > test.log
if [ $? = "0" ]; then
    echo "writefiles...OK"
else
    echo "writefiles...ERROR"
    exit 1
fi

# hexdiff test
../hexdiff test.dat test2.dat > test.log

if [ $? = "0" ]; then
    echo "hexdiff......OK"
    rm -rf .test.dat
    rm -rf test2.dat
else
    echo "hexdiff......WARNING: test.dat and test2.dat differ"
    echo "see test.log for more information"
    exit 1
fi

rm -f test.log
echo "TEST PASSED"

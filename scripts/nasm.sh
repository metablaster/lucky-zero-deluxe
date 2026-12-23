#!/usr/bin/bash

#
# Build all assembly files in the source directory using nasm and
# place the object files in the intermediate directory.
#

Assembler=$1
ProjectDir=$2
Configuration=$3
Platform=$4
VariantFlags=$5
PlatformFlags=$6
Intermediate=$ProjectDir/intermediate/$Configuration$Platform

for file in $(find "$ProjectDir/source" -maxdepth 1 -type f -name *.asm | xargs -r -n1 basename -s .asm); do
Arguments="$VariantFlags $PlatformFlags -o $Intermediate/$file.o -l $Intermediate/$file.lst $ProjectDir/source/$file.asm"
echo "Assembling: $file.asm"
"$Assembler" $Arguments
done

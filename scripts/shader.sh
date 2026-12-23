#!/usr/bin/bash

#
# Build all shader files in the shaders directory using glslc and
# place the compiled SPIR-V files in the shaders directory.
#

Compiler=$1
Options=$2
ProjectDir=$3

# TODO: Add support for shader variants and platforms
ShadersDir=$ProjectDir/shaders

for file in $(find "$ProjectDir/shaders" -maxdepth 1 -type f -name *.vert | xargs -r -n1 basename -s .vert); do
Arguments="$Options $ShadersDir/$file.vert -o $ProjectDir/shaders/$file.vert.spv"
echo "Shader compile: $file.vert"
"$Compiler" $Arguments
done

for file in $(find "$ProjectDir/shaders" -maxdepth 1 -type f -name *.frag | xargs -r -n1 basename -s .frag); do
Arguments="$Options $ShadersDir/$file.frag -o $ProjectDir/shaders/$file.frag.spv"
echo "Shader compile: $file.frag"
"$Compiler" $Arguments
done

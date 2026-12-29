#!/usr/bin/bash

print_help=false
release_mode=false

base_path="./Shaders"
output_path="./Content/Shaders"

# Add shaders to compile
shaders=(
   TestShader.glsl.comp
   TestShader.glsl.vert
   TestShader.glsl.frag

   # ImGui
   ImGui/ImGui.glsl.frag
   ImGui/ImGui.glsl.vert
)

while getopts "hr" opt; do
   case $opt in
      h) print_help=true ;;
      r) release_mode=true ;;
   esac
done

if [ $print_help = true ]; then
   echo "h - help message, r - release"
else
   if [ ! -d $output_path ]; then
      echo "Creating: $output_path"
      mkdir $output_path
   fi

   for file in ${shaders[@]}; do
      file_path=$(realpath $base_path/$file)
      file_output_path=$(realpath -m $output_path/$file.spv)

      # echo "Building: $file"
      echo "Building: $file_output_path"

      # Create directory structure if don't exists
      file_output_dir=$(dirname $file_output_path)
      if [ ! -d $file_output_dir ]; then
         mkdir -p $file_output_dir
      fi

      build_args=""

      if [ $release_mode = true ]; then
         build_args="-g0"
      else
         build_args="-gVS -Od"
      fi

      # Build shader
      glslangValidator -V --target-env vulkan1.3 "$file_path" -o "$file_output_path" $build_args
      compile_result=$?

      # In release mode optimize spir-v
      if [ $release_mode = true -a $compile_result -eq 0 ]; then
         echo "Optimizing: $file"
         spirv-opt -O $file_output_path -o $file_output_path
      fi
   done
fi
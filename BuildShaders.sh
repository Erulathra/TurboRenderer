#!/usr/bin/bash

print_help=false
release_mode=false

base_path="./Shaders"
output_path="./Content/Shaders"

# Add shaders to compile
shaders=(
   "TestShader.hlsl"

   "ImGui/ImGui.vert.hlsl"
   "ImGui/ImGui.frag.hlsl"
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

   for shader_file in ${shaders[@]}; do
      file_path=$(realpath $base_path/$shader_file)
      shader_name=${shader_file%.hlsl}
      file_output_path=$(realpath -m $output_path/$shader_name.spv)

      # echo "Building: $file"
      echo "Building: $file_output_path"

      # Create directory structure if don't exists
      file_output_dir=$(dirname $file_output_path)
      if [ ! -d $file_output_dir ]; then
         mkdir -p $file_output_dir
      fi

      build_args=""

      # handle debug/release modes
      if [ $release_mode = true ]; then
         build_args="$build_args -O3"
      else
         build_args="$build_args -Od -Zi -fspv-debug=vulkan-with-source"
      fi

      # add typical arguments
      build_args="$build_args -spirv -T lib_6_6 -WX -Zpc -fspv-target-env=vulkan1.3 -fvk-use-scalar-layout"

      # Build shader
      dxc "$file_path" -Fo "$file_output_path" $build_args
      compile_result=$?
   done
fi
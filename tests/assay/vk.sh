#!/bin/sh
# vk.sh -- assay the transcribed Vulkan types against the Khronos headers.
#
# lt_vk.h restates the part of vulkan_core.h a compute dispatch needs, and
# a wrong offset there is silent memory corruption. One source is compiled
# over each header and the two layouts are diffed.
#
#   sh tests/assay/vk.sh

set -u

VKH="${VULKAN_HEADERS:-}"
[ -f "$VKH/vulkan/vulkan_core.h" ] \
    || { echo "assay: no Vulkan-Headers, set VULKAN_HEADERS to their include directory, skipping"; exit 0; }

case $(uname -s) in MINGW*|MSYS*|CYGWIN*) X=.exe ;; *) X= ;; esac
mkdir -p obj/assay

${CC:-gcc} -std=c99 -O2 -Iinclude -Itables -o "obj/assay/vk$X" tests/assay/vk.c \
    || exit 1
${CC:-gcc} -std=c99 -O2 -DLT_VKREF -DVK_USE_64_BIT_PTR_DEFINES=0 -I"$VKH" \
    -o "obj/assay/vkref$X" tests/assay/vk.c || exit 1

"./obj/assay/vk$X"    > obj/assay/vk.got  || exit 1
"./obj/assay/vkref$X" > obj/assay/vk.want || exit 1

if diff obj/assay/vk.want obj/assay/vk.got > obj/assay/vk.diff; then
    n=$(wc -l < obj/assay/vk.want)
    printf 'assay: %s type layouts match vulkan_core.h\n' "$n"
    exit 0
fi
echo "assay: lt_vk.h disagrees with vulkan_core.h"
sed 's/^/  /' obj/assay/vk.diff
exit 1

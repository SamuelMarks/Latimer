# PTX corpus. Trees Booth compiles to sm_89 so pscan has something real to
# lower. A tree line is a path, then the glob and the include roots under it.
#
# ggml-cuda is llama.cpp d08c787, 67 translation units. Booth ef30796 takes 41
# of them to PTX and 170 .entry points come out.

isa     ptx
format  corpus
source  booth-nvidia-ptx

tree /c/dev/llama.cpp/ggml  src/ggml-cuda/*.cu,+src/ggml-cuda,+include,+src

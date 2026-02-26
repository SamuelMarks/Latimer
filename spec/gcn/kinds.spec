# What an amdhsa.kernels[].args[].value_kind means to a launch.
#
# The names are the ones that actually occur. by_value and global_buffer are
# read straight out of the 1153 hsaco in the corpus, every one of them built
# by AMD's own toolchain. The six hidden names are the ones src/be/amd writes
# into its own note, and that note was accepted by an MI300X.
#
# Anything not listed here is refused rather than guessed at, because a
# parameter filled wrong is a translation bug that is not one.

isa     gcn
format  kinds
source  amdhsa-metadata-observed

kind by_value              -> value
kind global_buffer         -> buffer
kind hidden_block_count_x  -> runtime
kind hidden_block_count_y  -> runtime
kind hidden_block_count_z  -> runtime
kind hidden_group_size_x   -> runtime
kind hidden_group_size_y   -> runtime
kind hidden_group_size_z   -> runtime

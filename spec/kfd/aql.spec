# The packets a command processor reads and the signal it writes back.
# Layouts are read by offset rather than through a struct, because every
# byte of a packet arrives from a program the device does not trust.

isa     kfd
format  aql
source  rocr-hsa.h@9509af4b982420ba27465c537d6df0a1ab217416

packet dispatch  64
field  dispatch  header                    0   2
field  dispatch  setup                     2   2
field  dispatch  workgroup_size_x          4   2
field  dispatch  workgroup_size_y          6   2
field  dispatch  workgroup_size_z          8   2
field  dispatch  reserved0                10   2
field  dispatch  grid_size_x              12   4
field  dispatch  grid_size_y              16   4
field  dispatch  grid_size_z              20   4
field  dispatch  private_segment_size     24   4
field  dispatch  group_segment_size       28   4
field  dispatch  kernel_object            32   8
field  dispatch  kernarg_address          40   8
field  dispatch  reserved2                48   8
field  dispatch  completion_signal        56   8

packet barrier   64
field  barrier   header                    0   2
field  barrier   reserved0                 2   2
field  barrier   reserved1                 4   4
field  barrier   dep_signal0               8   8
field  barrier   dep_signal1              16   8
field  barrier   dep_signal2              24   8
field  barrier   dep_signal3              32   8
field  barrier   dep_signal4              40   8
field  barrier   reserved2                48   8
field  barrier   completion_signal        56   8

packet agent     64
field  agent     header                    0   2
field  agent     type                      2   2
field  agent     reserved0                 4   4
field  agent     return_address            8   8
field  agent     arg0                     16   8
field  agent     arg1                     24   8
field  agent     arg2                     32   8
field  agent     arg3                     40   8
field  agent     reserved2                48   8
field  agent     completion_signal        56   8

bits   type            0   8
bits   barrier_bit     8   1
bits   acquire         9   2
bits   release        11   2
bits   dims            0   2

const  pt_vendor       0
const  pt_invalid      1
const  pt_dispatch     2
const  pt_barrier_and  3
const  pt_agent        4
const  pt_barrier_or   5

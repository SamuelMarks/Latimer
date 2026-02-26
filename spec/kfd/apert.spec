# One node's apertures, as GET_PROCESS_APERTURES_NEW writes them into the
# array userspace pointed at. The struct is nested, so gen/mkkfd.py does not
# reach it; the offsets below were measured the same way, by compiling
# offsetof against the header named here.

isa     kfd
format  aql
source  linux-kfd_ioctl.h-1.14

packet apert   56
field  apert   lds_base                  0   8
field  apert   lds_limit                 8   8
field  apert   scratch_base             16   8
field  apert   scratch_limit            24   8
field  apert   gpuvm_base               32   8
field  apert   gpuvm_limit              40   8
field  apert   gpu_id                   48   4
field  apert   pad                      52   4

packet evdata  48
field  evdata  data0                     0   8
field  evdata  data1                     8   8
field  evdata  data2                    16   8
field  evdata  data3                    24   8
field  evdata  ext                      32   8
field  evdata  event_id                 40   4
field  evdata  pad                      44   4

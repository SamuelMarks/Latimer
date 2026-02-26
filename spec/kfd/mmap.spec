# How a KFD mmap offset is put together, and how big a doorbell page is.
# These live in the kernel's private header rather than the uapi one, so
# they cannot be probed the way spec/kfd/ioctl.spec is; they are read out
# of the source named below.
#
#   BITS[63:62] type, BITS[61:46] gpu_id, BITS[45:0] offset in pages

isa     kfd
format  aql
source  linux-kfd_priv.h@6.18

bits   type              62   2
bits   gpu               46  16
bits   page               0  46

const  type_mmio          0
const  type_reserved      1
const  type_events        2
const  type_doorbell      3

const  dbell_page      8192
const  dbell_size         8
const  dbell_max       1024

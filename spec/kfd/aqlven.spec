# The AMD vendor AQL packet that carries a PM4 indirect buffer, and the ACQUIRE_MEM inside it.

isa     kfd
format  aql
source  rocr-amd_aql_queue.cpp+amd_gpu_pm4.h@e5498ba92dad7099d2027bd22bd7295ca1caf833

packet pm4ib    64
field  pm4ib    header                    0   2
field  pm4ib    venhdr                    2   2
field  pm4ib    ibhdr                     4   4
field  pm4ib    iblo                      8   4
field  pm4ib    ibhi                     12   4
field  pm4ib    ibctl                    16   4
field  pm4ib    remain                   20   4
field  pm4ib    reserved0                24   8
field  pm4ib    reserved1                32   8
field  pm4ib    reserved2                40   8
field  pm4ib    reserved3                48   8
field  pm4ib    completion_signal        56   8

packet acqmem   32
field  acqmem   header                    0   4
field  acqmem   coher_cntl                4   4
field  acqmem   coher_size                8   4
field  acqmem   coher_size_hi            12   4
field  acqmem   coher_base               16   4
field  acqmem   coher_base_hi            20   4
field  acqmem   reserved6                24   4
field  acqmem   gcr_cntl                 28   4

bits   ib_base_lo         2  30
bits   ib_base_hi         0  16
bits   ib_size            0  20
bits   ib_valid          23   1
bits   size_hi            0   8
bits   base_hi            0  24
bits   tc_wb_action      18   1
bits   tc_action         23   1
bits   sh_kcache_action  27   1
bits   sh_icache_action  29   1
bits   gli_inv            0   2
bits   glk_inv            7   1
bits   glv_inv            8   1
bits   gl1_inv            9   1
bits   gl2_inv           14   1

const  fmt_pm4ib          1
const  pm4_type3          3
const  granule_shift      8
const  size_all           0xFFFFFFFF
const  size_hi_all        0xFF
const  dw_coher           7
const  dw_gcr             8

# What the driver's virtual memory allocator calls things, and where it reads
# each field of the two structures a caller hands it.
#
# NVIDIA publish the names and not the numbers, so the numbers were asked of
# the installed driver rather than recalled. pythia/tools/vmprobe puts the
# questions and writes obj/nvx/vmm.jrnl.
#
# The allocation type and the location type were found by handing cuMemCreate
# a zeroed buffer with one word set at a time and keeping the combinations it
# accepted. Only word nought set to one is accepted, which names PINNED, and
# only word two carries a location type, which places location at byte eight
# rather than byte four. Of the location types cuMemCreate takes, one refuses a
# non-zero id with INVALID_DEVICE and so is the only one addressing a device.
#
# The access flags were separated by what they let through rather than by what
# cuMemGetAccess reads back, which would only repeat the question. Nought
# refuses a copy either way, one lets a read out and refuses a write in, three
# lets both through. Two and everything above four are refused outright, so the
# enumeration has exactly three members.
#
# The size came from setting one byte at a time past the first sixteen: the
# driver reads through byte thirty-one and ignores everything after it.
#
# The two granularity options both answer 2 MB on this card, so which is the
# minimum and which the recommended is not observable here. Their numbering is
# NVIDIA's published documentation and is recorded as such.

isa     nv
format  aql
source  probed-driver-sm89

const  mem_allocation_type_invalid            0
const  mem_allocation_type_pinned             1

const  mem_location_type_invalid              0
const  mem_location_type_device               1
const  mem_location_type_host                 2
const  mem_location_type_host_numa            3

const  mem_handle_type_none                   0

const  mem_access_flags_prot_none             0
const  mem_access_flags_prot_read             1
const  mem_access_flags_prot_readwrite        3

const  mem_alloc_granularity_minimum          0
const  mem_alloc_granularity_recommended      1

const  prop_size                             32
const  prop_type_off                          0
const  prop_handle_off                        4
const  prop_loc_type_off                      8
const  prop_loc_id_off                       12
const  prop_win32_off                        16
const  prop_flags_off                        24

const  desc_size                             12
const  desc_loc_type_off                      0
const  desc_loc_id_off                        4
const  desc_flags_off                         8

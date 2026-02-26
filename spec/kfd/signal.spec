# The signal a completed dispatch writes back. The handle in an AQL packet
# is the address of one of these.

isa     kfd
format  aql
source  rocr-amd_hsa_signal.h@9509af4b982420ba27465c537d6df0a1ab217416

packet signal   64
field  signal   kind                      0   8
field  signal   value                     8   8
field  signal   event_mailbox_ptr        16   8
field  signal   event_id                 24   4
field  signal   reserved1                28   4
field  signal   start_ts                 32   8
field  signal   end_ts                   40   8
field  signal   queue_ptr                48   8
field  signal   reserved3                56   8

const  kind_invalid          0
const  kind_user             1

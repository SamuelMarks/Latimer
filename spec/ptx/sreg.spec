isa     ptx
format  sreg
source  ptx-isa-8.0

sreg  %tid.x     -> lid.x
sreg  %tid.y     -> lid.y
sreg  %tid.z     -> lid.z
sreg  %ntid.x    -> lsz.x
sreg  %ntid.y    -> lsz.y
sreg  %ntid.z    -> lsz.z
sreg  %ctaid.x   -> gid.x
sreg  %ctaid.y   -> gid.y
sreg  %ctaid.z   -> gid.z
sreg  %nctaid.x  -> gsz.x
sreg  %nctaid.y  -> gsz.y
sreg  %nctaid.z  -> gsz.z
sreg  %laneid    -> lane

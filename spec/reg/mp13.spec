# mp0 13.0.0 registers the model names, offsets and fields read out of
# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries
# semantics, p is plain storage, w refuses by name.

isa     reg
format  reg
source  linux-mp_13_0_0_offset.h+mp_13_0_0_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

block   mp0 13 0 0

reg     MP0_SMN_C2PMSG_33                                    0 0x0061 w 0x00000000
reg     MP0_SMN_C2PMSG_35                                    0 0x0063 w 0x00000000
reg     MP0_SMN_C2PMSG_36                                    0 0x0064 w 0x00000000
reg     MP0_SMN_C2PMSG_58                                    0 0x007a w 0x00000000
reg     MP0_SMN_C2PMSG_64                                    0 0x0080 w 0x00000000
reg     MP0_SMN_C2PMSG_67                                    0 0x0083 w 0x00000000
reg     MP0_SMN_C2PMSG_69                                    0 0x0085 w 0x00000000
reg     MP0_SMN_C2PMSG_70                                    0 0x0086 w 0x00000000
reg     MP0_SMN_C2PMSG_71                                    0 0x0087 w 0x00000000
reg     MP0_SMN_C2PMSG_73                                    0 0x0089 w 0x00000000
reg     MP0_SMN_C2PMSG_81                                    0 0x0091 w 0x00000000
reg     MP0_SMN_C2PMSG_92                                    0 0x009c w 0x00000000
reg     MP0_SMN_C2PMSG_101                                   0 0x00a5 w 0x00000000
reg     MP0_SMN_C2PMSG_102                                   0 0x00a6 w 0x00000000
reg     MP0_SMN_C2PMSG_103                                   0 0x00a7 w 0x00000000

bits    MP0_SMN_C2PMSG_33                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_35                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_36                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_58                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_64                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_67                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_69                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_70                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_71                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_73                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_81                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_92                                    CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_101                                   CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_102                                   CONTENT                                   0 32
bits    MP0_SMN_C2PMSG_103                                   CONTENT                                   0 32

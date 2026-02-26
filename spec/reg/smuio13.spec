# smuio 13.0.6 registers the model names, offsets and fields read out of
# the kernel's own asic_reg headers by gen/mkreg.py. Kind s carries
# semantics, p is plain storage, w refuses by name.

isa     reg
format  reg
source  linux-smuio_13_0_6_offset.h+smuio_13_0_6_sh_mask.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

block   smuio 13 0 6

reg     GOLDEN_TSC_COUNT_UPPER                               1 0x002d s 0x00000000
reg     GOLDEN_TSC_COUNT_LOWER                               1 0x002e s 0x00000000

bits    GOLDEN_TSC_COUNT_UPPER                               GoldenTscCountUpper                       0 24
bits    GOLDEN_TSC_COUNT_LOWER                               GoldenTscCountLower                       0 32

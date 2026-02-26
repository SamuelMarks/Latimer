# AMDGCN targets, in release order. The generator emits the enum from this,
# so nothing downstream depends on the order a C header happens to declare.

target gfx900    Vega
target gfx90a    MI250, CDNA2
target gfx942    MI300X, CDNA3
target gfx1030   Navi 21, RDNA2
target gfx1100   Navi 31, RDNA3
target gfx1150   RDNA3.5
target gfx1151   RDNA3.5
target gfx1200   RDNA4

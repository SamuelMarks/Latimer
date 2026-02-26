# What the model owns rather than quotes: its VRAM, its BAR, where its BIOS
# scratch registers start, the version its scheduler firmware answers, and the
# strap the rev id comes from. None of these is a fact about silicon; each is a
# property of this device.
#
# bios_scratch is what the video BIOS puts in firmwareinfo's
# bios_scratch_reg_startaddr, and amdgpu_atombios.c indexes off it with
# RREG32(bios_scratch_reg_offset + N). RREG32 takes a dword index into the
# register aperture, so this is one too, and it is the index this device's own
# register file answers regBIF_BX0_BIOS_SCRATCH_0 at: nbio's second segment
# base 0x14 in spec/reg/gfx1100.spec plus the 0x38 nbio_4_3_0_offset.h gives
# that register. Choosing it makes +N land on BIOS_SCRATCH_N for all sixteen,
# which is what the driver's arithmetic assumes. Nothing about AMD's own
# builder is being claimed; this is a declaration, and spec/reg/nbio43.want is
# what keeps it answerable.

isa     reg
format  pkt
source  latimer

const  vram_mb          32
const  bar_bytes        524288
const  bios_scratch     0x4c
const  mes_version      127
const  mes_api_version  1
const  rev_id           0
const  gc_num_se        1
const  gc_num_sa_per_se 1
const  gc_num_wgp0      1
const  gc_num_wgp1      0
const  gc_num_rb_per_se 1
const  gc_wave_size     32
const  gc_lds_size      64
const  gc_max_waves     16
const  gc_num_gl2c      1
const  gc_num_gprs      128
const  gc_num_gl2a      1
const  gc_num_sc_per_se 1
const  gc_num_packer    1

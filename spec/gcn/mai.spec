# Generated from llvm-mc by gen/mkspec.py. Do not edit.
# AMDGCN VOP3P-MAI: the matrix cores, one wave-wide multiply-accumulate.

isa     gcn
format  mai
width   64
match   31:23 = 0b110100111      in gfx90a..gfx942
source  llvm-mc

field   blgp    63:61
field   acc     60:59
field   src2    58:50
field   src1    49:41
field   src0    40:32
field   op      22:16
field   acccd   15
field   abid    14:11
field   cbsz    10:8
field   vdst    7:0

insn v_mfma_f32_32x32x1f32  op=0x40  in gfx90a
insn v_mfma_f32_16x16x1f32  op=0x41  in gfx90a
insn v_mfma_f32_4x4x1f32    op=0x42  in gfx90a
insn v_mfma_f32_32x32x2f32  op=0x44  in gfx90a
insn v_mfma_f32_16x16x4f32  op=0x45  in gfx90a
insn v_mfma_f32_32x32x4f16  op=0x48  in gfx90a
insn v_mfma_f32_16x16x4f16  op=0x49  in gfx90a
insn v_mfma_f32_4x4x4f16    op=0x4A  in gfx90a
insn v_mfma_f32_32x32x8f16  op=0x4C  in gfx90a
insn v_mfma_f32_16x16x16f16 op=0x4D  in gfx90a
insn v_mfma_i32_32x32x4i8   op=0x50  in gfx90a
insn v_mfma_i32_16x16x4i8   op=0x51  in gfx90a
insn v_mfma_i32_4x4x4i8     op=0x52  in gfx90a
insn v_mfma_i32_32x32x8i8   op=0x54  in gfx90a
insn v_mfma_i32_16x16x16i8  op=0x55  in gfx90a
insn v_mfma_f32_32x32x4bf16_1k op=0x63  in gfx90a
insn v_mfma_f32_16x16x4bf16_1k op=0x64  in gfx90a
insn v_mfma_f32_4x4x4bf16_1k op=0x65  in gfx90a
insn v_mfma_f32_32x32x8bf16_1k op=0x66  in gfx90a
insn v_mfma_f32_16x16x16bf16_1k op=0x67  in gfx90a
insn v_mfma_f32_32x32x2bf16 op=0x68  in gfx90a
insn v_mfma_f32_16x16x2bf16 op=0x69  in gfx90a
insn v_mfma_f32_4x4x2bf16   op=0x6B  in gfx90a
insn v_mfma_f32_32x32x4bf16 op=0x6C  in gfx90a
insn v_mfma_f32_16x16x8bf16 op=0x6D  in gfx90a
insn v_mfma_f64_16x16x4f64  op=0x6E  in gfx90a
insn v_mfma_f64_4x4x4f64    op=0x6F  in gfx90a

insn v_mfma_f32_16x16x8_xf32 op=0x3E  in gfx942
insn v_mfma_f32_32x32x4_xf32 op=0x3F  in gfx942
insn v_mfma_f32_32x32x1_2b_f32 op=0x40  in gfx942
insn v_mfma_f32_16x16x1_4b_f32 op=0x41  in gfx942
insn v_mfma_f32_4x4x1_16b_f32 op=0x42  in gfx942
insn v_mfma_f32_32x32x2_f32 op=0x44  in gfx942
insn v_mfma_f32_16x16x4_f32 op=0x45  in gfx942
insn v_mfma_f32_32x32x4_2b_f16 op=0x48  in gfx942
insn v_mfma_f32_16x16x4_4b_f16 op=0x49  in gfx942
insn v_mfma_f32_4x4x4_16b_f16 op=0x4A  in gfx942
insn v_mfma_f32_32x32x8_f16 op=0x4C  in gfx942
insn v_mfma_f32_16x16x16_f16 op=0x4D  in gfx942
insn v_mfma_i32_32x32x4_2b_i8 op=0x50  in gfx942
insn v_mfma_i32_16x16x4_4b_i8 op=0x51  in gfx942
insn v_mfma_i32_4x4x4_16b_i8 op=0x52  in gfx942
insn v_mfma_i32_32x32x16_i8 op=0x56  in gfx942
insn v_mfma_i32_16x16x32_i8 op=0x57  in gfx942
insn v_mfma_f32_32x32x4_2b_bf16 op=0x5D  in gfx942
insn v_mfma_f32_16x16x4_4b_bf16 op=0x5E  in gfx942
insn v_mfma_f32_4x4x4_16b_bf16 op=0x5F  in gfx942
insn v_mfma_f32_32x32x8_bf16 op=0x60  in gfx942
insn v_mfma_f32_16x16x16_bf16 op=0x61  in gfx942
insn v_smfmac_f32_16x16x32_f16 op=0x62  in gfx942
insn v_smfmac_f32_32x32x16_f16 op=0x64  in gfx942
insn v_smfmac_f32_16x16x32_bf16 op=0x66  in gfx942
insn v_smfmac_f32_32x32x16_bf16 op=0x68  in gfx942
insn v_smfmac_i32_16x16x64_i8 op=0x6A  in gfx942
insn v_smfmac_i32_32x32x32_i8 op=0x6C  in gfx942
insn v_mfma_f64_16x16x4_f64 op=0x6E  in gfx942
insn v_mfma_f64_4x4x4_4b_f64 op=0x6F  in gfx942
insn v_mfma_f32_16x16x32_bf8_bf8 op=0x70  in gfx942
insn v_mfma_f32_16x16x32_bf8_fp8 op=0x71  in gfx942
insn v_mfma_f32_16x16x32_fp8_bf8 op=0x72  in gfx942
insn v_mfma_f32_16x16x32_fp8_fp8 op=0x73  in gfx942
insn v_mfma_f32_32x32x16_bf8_bf8 op=0x74  in gfx942
insn v_mfma_f32_32x32x16_bf8_fp8 op=0x75  in gfx942
insn v_mfma_f32_32x32x16_fp8_bf8 op=0x76  in gfx942
insn v_mfma_f32_32x32x16_fp8_fp8 op=0x77  in gfx942
insn v_smfmac_f32_16x16x64_bf8_bf8 op=0x78  in gfx942
insn v_smfmac_f32_16x16x64_bf8_fp8 op=0x79  in gfx942
insn v_smfmac_f32_16x16x64_fp8_bf8 op=0x7A  in gfx942
insn v_smfmac_f32_16x16x64_fp8_fp8 op=0x7B  in gfx942
insn v_smfmac_f32_32x32x32_bf8_bf8 op=0x7C  in gfx942
insn v_smfmac_f32_32x32x32_bf8_fp8 op=0x7D  in gfx942
insn v_smfmac_f32_32x32x32_fp8_bf8 op=0x7E  in gfx942
insn v_smfmac_f32_32x32x32_fp8_fp8 op=0x7F  in gfx942

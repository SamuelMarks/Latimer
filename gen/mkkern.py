#!/usr/bin/env python3
# mkkern.py -- emit spec/kfd/kern.spec: the numbers the kernel computes for a
# GC 11.0.0 node from named constants, re-derived by pulling those constants
# out of the kernel tree named on the command line and evaluating the kernel's
# own macros in a probe. Every value names the file it came from below. What
# the kernel reads off the card or its firmware is not here and is refused by
# name in src/dev/core.
#
#   python3 gen/mkkern.py <linux tree> [v6.6] > spec/kfd/kern.spec

import os
import re
import subprocess
import sys
import tempfile

TREE = sys.argv[1] if len(sys.argv) > 1 else "."
TAG = sys.argv[2] if len(sys.argv) > 2 else "unversioned"

AMD = "drivers/gpu/drm/amd/"
FILES = {
    "flat":  AMD + "amdkfd/kfd_flat_memory.c",
    "gmc":   AMD + "amdgpu/amdgpu_gmc.h",
    "vm":    AMD + "amdgpu/amdgpu_vm.h",
    "gart":  AMD + "amdgpu/amdgpu_gart.h",
    "gmc11": AMD + "amdgpu/gmc_v11_0.c",
    "kdev":  AMD + "amdkfd/kfd_device.c",
    "bif":   AMD + "include/asic_reg/bif/bif_5_0_enum.h",
    "gfx11": AMD + "amdgpu/gfx_v11_0.c",
    "gfx":   AMD + "amdgpu/amdgpu_gfx.c",
    "drv":   AMD + "amdgpu/amdgpu_drv.c",
    "dfile": "include/drm/drm_file.h",
    "ddrv":  "drivers/gpu/drm/drm_drv.c",
    "crat":  AMD + "amdkfd/kfd_crat.c",
    "crath": AMD + "amdkfd/kfd_crat.h",
    "topoh": AMD + "amdkfd/kfd_topology.h",
    "gcdef": AMD + "include/asic_reg/gc/gc_11_0_0_default.h",
    "page":  "arch/x86/include/asm/page_types.h",
}

TXT = {}


def text(k):
    if k not in TXT:
        with open(os.path.join(TREE, FILES[k]), "r", encoding="utf-8", errors="replace") as f:
            TXT[k] = f.read()
    return TXT[k]


def grab(k, pat):
    m = re.search(pat, text(k), re.S)
    if not m:
        sys.exit("mkkern: %s: nothing matches %r" % (FILES[k], pat))
    return m.group(1)


def macro(k, name):
    m = re.search(r"^#define %s\b.*?(?<!\\)$" % re.escape(name), text(k), re.M | re.S)
    if not m:
        sys.exit("mkkern: %s: no macro %s" % (FILES[k], name))
    return m.group(0)


def gather():
    d = {}
    d["PAGE_SHIFT"] = grab("page", r"#define PAGE_SHIFT\s+(\d+)")
    d["HOLE_START"] = grab("gmc", r"#define AMDGPU_GMC_HOLE_START\s+(0x[0-9A-Fa-f]+ULL)")
    d["HOLE_END"] = grab("gmc", r"#define AMDGPU_GMC_HOLE_END\s+(0x[0-9A-Fa-f]+ULL)")
    d["VA_RESERVED"] = grab("vm", r"#define AMDGPU_VA_RESERVED_SIZE\s+(\([^)]*\))")
    d["GPU_PAGE"] = grab("gart", r"#define AMDGPU_GPU_PAGE_SIZE\s+(\d+)")
    d["VM_GB"] = grab("gmc11", r"amdgpu_vm_adjust_size\(adev, (\d+ \* \d+),")
    d["GFXV"] = grab("kdev", r"IP_VERSION\(11, 0, 0\):\s*gfx_target_version = (\d+);")
    d["DBSZ"] = grab("kdev", r"kfd->device_info.doorbell_size = (\d+);")
    d["SDMAQ"] = grab("kdev", r"IP_VERSION\(6, 0, 0\):(?:\s*case IP_VERSION\(6, 0, \d\):)*\s*"
                      r"kfd->device_info.num_sdma_queues_per_engine = (\d+);")
    d["WATCH"] = grab("kdev", r"kfd->device_info.num_of_watch_points = (\d+);")
    d["SIMD"] = grab("bif", r"NUM_SIMD_PER_CU\s*=\s*(0x[0-9A-Fa-f]+)")
    blk = grab("gfx11", r"case IP_VERSION\(11, 0, 0\):(?:\s*case IP_VERSION\([\d, ]+\):)*"
                        r"((?:(?!case ).)*?adev->gfx.mec.num_queue_per_pipe = \d+;)")
    d["MEC"] = re.search(r"mec.num_mec = (\d+)", blk).group(1)
    d["PIPES"] = re.search(r"mec.num_pipe_per_mec = (\d+)", blk).group(1)
    d["QUEUES"] = re.search(r"mec.num_queue_per_pipe = (\d+)", blk).group(1)
    d["KCQ"] = grab("gfx", r"if \(amdgpu_num_kcq == -1\) \{\s*return (\d+);")
    d["DRM_MAJOR"] = grab("drv", r"#define KMS_DRIVER_MAJOR\s+(\d+)")
    d["DRM_MINOR"] = grab("drv", r"#define KMS_DRIVER_MINOR\s+(\d+)")
    d["DRM_PATCH"] = grab("drv", r"#define KMS_DRIVER_PATCHLEVEL\s+(\d+)")
    d["MINOR_RENDER"] = grab("dfile", r"DRM_MINOR_RENDER = (\d+)")
    d["MINOR_SPAN"] = grab("ddrv", r"(\d+) \* type,")
    d["PCIE_WEIGHT"] = grab("crat", r"CRAT_IOLINK_TYPE_PCIEXPRESS\)\s*props->weight = (\d+);")
    d["LINK_FLAGS"] = grab("crath", r"#define CRAT_IOLINK_FLAGS_ENABLED\s+(\(1 << 0\))")
    d["PROC_ID"] = grab("crat", r"gpu_processor_id_low = (0x[0-9A-Fa-f]+);")
    d["GB_ADDR"] = grab("gcdef", r"#define regGB_ADDR_CONFIG_DEFAULT\s+(0x[0-9A-Fa-f]+)")
    d["WATCH_LO"] = grab("topoh", r"#define HSA_DBG_WATCH_ADDR_MASK_LO_BIT_GFX10\s+(\d+)")
    d["WATCH_HI"] = grab("topoh", r"#define HSA_DBG_WATCH_ADDR_MASK_HI_BIT\s+\\\s*(\(\d+ << HSA_DBG_WATCH_ADDR_MASK_HI_BIT_SHIFT\))")
    return d


PROBE = r'''
#include <stdio.h>
#include <stdint.h>
#include <linux/kfd_sysfs.h>
#define PAGE_SIZE (1UL << PAGE_SHIFT)
%(macros)s
static uint64_t mn(uint64_t a, uint64_t b) { return a < b ? a : b; }
static uint64_t mx(uint64_t a, uint64_t b) { return a > b ? a : b; }
static unsigned lg(unsigned v) { unsigned n = 0; while (v > 1) { v >>= 1; n++; } return n; }
int main(void)
{
    uint64_t lds_b = MAKE_LDS_APP_BASE_V9(), scr_b = MAKE_SCRATCH_APP_BASE_V9();
    uint64_t vm = (uint64_t)(%(VM_GB)s) << 30, max_pfn = vm >> lg(%(GPU_PAGE)s);
    uint64_t gpuvm_size = mn(max_pfn << lg(%(GPU_PAGE)s), %(HOLE_START)s);
    uint64_t vsz = max_pfn * %(GPU_PAGE)s - %(VA_RESERVED)s;
    uint64_t hi_off = vsz > %(HOLE_START)s ? %(HOLE_END)s : 0;
    uint64_t hi_max = vsz > %(HOLE_START)s ? (%(HOLE_END)s | vsz) : 0;
    uint32_t cap = (HSA_CAP_DOORBELL_TYPE_2_0 << HSA_CAP_DOORBELL_TYPE_TOTALBITS_SHIFT)
        | HSA_CAP_TRAP_DEBUG_SUPPORT | HSA_CAP_TRAP_DEBUG_WAVE_LAUNCH_TRAP_OVERRIDE_SUPPORTED
        | HSA_CAP_TRAP_DEBUG_WAVE_LAUNCH_MODE_SUPPORTED
        | HSA_CAP_TRAP_DEBUG_PRECISE_MEMORY_OPERATIONS_SUPPORTED
        | HSA_CAP_WATCH_POINTS_SUPPORTED
        | ((lg(%(WATCH)s) << HSA_CAP_WATCH_POINTS_TOTALBITS_SHIFT) & HSA_CAP_WATCH_POINTS_TOTALBITS_MASK);
    uint32_t dbg = %(WATCH_LO)s | %(WATCH_HI)s;
    printf("lds_base %%llu\n", (unsigned long long)lds_b);
    printf("lds_limit %%llu\n", (unsigned long long)MAKE_LDS_APP_LIMIT(lds_b));
    printf("scratch_base %%llu\n", (unsigned long long)scr_b);
    printf("scratch_limit %%llu\n", (unsigned long long)MAKE_SCRATCH_APP_LIMIT(scr_b));
    printf("gpuvm_base %%llu\n", (unsigned long long)PAGE_SIZE);
    printf("gpuvm_limit %%llu\n", (unsigned long long)(gpuvm_size - 1));
    printf("va_offset %%llu\n", (unsigned long long)%(VA_RESERVED)s);
    printf("va_max %%llu\n", (unsigned long long)mn(vsz, %(HOLE_START)s));
    printf("va_high_off_hi %%llu\n", (unsigned long long)(hi_off >> 32));
    printf("va_high_off_lo %%llu\n", (unsigned long long)(hi_off & 0xffffffffu));
    printf("va_high_max_hi %%llu\n", (unsigned long long)(hi_max >> 32));
    printf("va_high_max_lo %%llu\n", (unsigned long long)(hi_max & 0xffffffffu));
    printf("va_align %%llu\n", (unsigned long long)mx(PAGE_SIZE, %(GPU_PAGE)s));
    printf("gfx_target_version %%s\n", "%(GFXV)s");
    printf("doorbell_size %%s\n", "%(DBSZ)s");
    printf("sdma_queues_per_engine %%s\n", "%(SDMAQ)s");
    printf("watch_points %%s\n", "%(WATCH)s");
    printf("simd_per_cu %%lu\n", (unsigned long)%(SIMD)s);
    printf("cp_queues %%u\n", (unsigned)(%(PIPES)s * %(QUEUES)s) - (unsigned)%(KCQ)s);
    printf("drm_major %%s\n", "%(DRM_MAJOR)s");
    printf("drm_minor %%s\n", "%(DRM_MINOR)s");
    printf("drm_patch %%s\n", "%(DRM_PATCH)s");
    printf("render_minor %%u\n", (unsigned)(%(MINOR_SPAN)s * %(MINOR_RENDER)s));
    printf("link_weight_pcie %%s\n", "%(PCIE_WEIGHT)s");
    printf("link_flags %%lu\n", (unsigned long)%(LINK_FLAGS)s);
    printf("simd_id_base %%lu\n", (unsigned long)%(PROC_ID)s);
    printf("gb_addr_config %%lu\n", (unsigned long)%(GB_ADDR)s);
    printf("capability %%lu\n", (unsigned long)cap);
    printf("debug_prop %%lu\n", (unsigned long)dbg);
    return 0;
}
'''


def main():
    d = gather()
    d["macros"] = "\n".join(["#define PAGE_SHIFT " + d["PAGE_SHIFT"]]
                            + [macro("flat", n) for n in ("MAKE_LDS_APP_BASE_V9", "MAKE_SCRATCH_APP_BASE_V9",
                                                          "MAKE_LDS_APP_LIMIT", "MAKE_SCRATCH_APP_LIMIT")])
    t = tempfile.mkdtemp()
    c, x = os.path.join(t, "p.c"), os.path.join(t, "p")
    with open(c, "w", encoding="utf-8") as f:
        f.write(PROBE % d)
    subprocess.run(["cc", "-std=c99", "-Wall", "-o", x, c], check=True)
    out = subprocess.run([x], check=True, capture_output=True, text=True).stdout
    o = sys.stdout.write
    o("# What the kernel would say about a GC 11.0.0 node when the answer is a\n")
    o("# formula over named constants: the process apertures (kfd_flat_memory.c),\n")
    o("# the DRM device info address ranges (amdgpu_kms.c over amdgpu_gmc.h,\n")
    o("# amdgpu_vm.h and gmc_v11_0.c), gfx_target_version and the queue counts\n")
    o("# (kfd_device.c, gfx_v11_0.c, amdgpu_gfx.c, amdgpu_amdkfd.c), the DRM\n")
    o("# driver version and render minor (amdgpu_drv.c, drm_file.h, drm_drv.c),\n")
    o("# the PCIe link weight and flags (kfd_crat.c, kfd_crat.h), the first GPU\n")
    o("# processor id (kfd_crat.c), the capability and debug words\n")
    o("# (kfd_topology.c over kfd_sysfs.h and kfd_topology.h), and the reset\n")
    o("# value of GB_ADDR_CONFIG (gc_11_0_0_default.h). Re-derived by\n")
    o("# gen/mkkern.py evaluating the kernel's own macros.\n\n")
    o("isa     kfd\nformat  aql\nsource  linux-%s-gc11.0.0-formulae\n\n" % TAG)
    for ln in out.split("\n"):
        w = ln.split()
        if len(w) == 2:
            o("const  %-24s %s\n" % (w[0], w[1]))


main()

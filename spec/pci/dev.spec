# What this device declares at the PCIe boundary. Not a fact about silicon:
# amdgpu has no Navi 31 entry, it matches vendor 0x1002 with the device id
# wildcarded and one of three class codes and takes the ASIC from IP
# discovery, so this claims to be an AMD display device and nothing more and
# spec/reg/disc.spec says what it is. The vendor id, the class shift and mask
# and the three BAR indices are read out of the driver at
# 7d0a66e4bb9081d75c82ec4957c50034cb0ea449, in k_amdgpu_drv.c around the
# wildcard entries at the end of pciidlist and in k_amdgpu_device.c where the
# register aperture is chosen and the VRAM and doorbell BARs are released for
# resizing. Everything they settle is still a declaration and the choices
# below are ours.

isa     pci
format  pkt
source  freebsd-pcireg.h+latimer

# ---- Who this device says it is ----
#
# The driver matches PCI_CLASS_DISPLAY_VGA, PCI_CLASS_DISPLAY_OTHER or
# PCI_CLASS_ACCELERATOR_PROCESSING, each shifted left eight and compared under
# class_mask. This device answers as a display controller, which is what a
# gfx1100 is and what the amdgpu probe path expects when it re-reads the class
# to decide whether drm_firmware_drivers_only applies.
#
# The device id is wildcarded by the driver and is not declared here.
# Whoever writes the config space image picks one, and it must appear in
# neither pciidlist nor amdgpu_unsupported_pciidlist: an id in the first binds
# a hardcoded asic_type instead of CHIP_IP_DISCOVERY, and an id in the second
# is refused with -ENODEV as belonging to radeon.

const   vendor_id              0x1002
# The three the driver matches, read out of FreeBSD's pcireg.h, which is
# BSD-2-Clause. It splits the class from the subclass where Linux joins them,
# so PCIC_DISPLAY 0x03 with PCIS_DISPLAY_VGA 0x00 is 0x0300, with
# PCIS_DISPLAY_OTHER 0x80 is 0x0380, and PCIC_ACCEL 0x12 with
# PCIS_ACCEL_PROCESSING 0x00 is 0x1200. The values are PCI-SIG's rather than
# anybody's to own; the header this tree reads them from is the licence
# question, and Linux's pci_ids.h is GPL-2.0 with no exception.

const   class_display_vga      0x0300
const   class_display_other    0x0380
const   class_accel            0x1200
const   class_shift                 8
const   class_mask           0xffffff
const   header_type              0x00

# ---- The apertures, found by hardcoded index rather than by matching ----

const   bar_vram                    0
const   bar_dbell                   2
const   bar_mmio                    5

# ---- The capability list this device offers ----
#
# Offsets are ours. The list starts above the 64 byte header and each entry is
# placed on a dword boundary after the one before it: power management is 8
# bytes, the PCI Express capability is 0x34, and MSI-X is 12 and ends the
# list. Resizable BAR is the first extended capability, so this device answers
# the full 4096 bytes of config space rather than 256.
#
# One more finding for whoever writes that image. amdgpu_device_resize_fb_bar
# looks for a vendor-specific extended capability first and warns that the
# system cannot reach extended config space when it finds none. The warning
# does not stop the probe, and the payload AMD puts in that capability has no
# source on disk, so no vendor-specific capability is declared here.

const   cfg_bytes                4096
const   cap_first                0x40
const   cap_pm_at                0x40
const   cap_exp_at               0x48
const   cap_msix_at              0x80
const   ext_first               0x100
const   ext_rebar_at            0x100

# ---- What those capabilities say ----
#
# The PCIe capability is a version 2 endpoint because the driver reads Device
# Capabilities 2 for the atomic completer bits, which a version 1 capability
# does not have. One MSI-X vector, because amdgpu_irq_init asks for exactly
# one and uses vector 0; the Table Size field holds one less than that.

const   exp_vers                    2
const   exp_type                    0
const   msix_nvec                   1
const   msix_qsize                  0

# ---- The image this device presents, which is ours ----
#
# The device id is zero because this is not a product. The driver wildcards
# it, zero is in neither pciidlist nor amdgpu_unsupported_pciidlist, and level
# 2 already publishes zero as the node's device id, so the two surfaces agree
# rather than each picking a number.
#
# Of the three classes above this device declares class_display_other. It and
# class_display_vga both reach CHIP_IP_DISCOVERY and both satisfy the
# drm_firmware_drivers_only test at the top of amdgpu_pci_probe, and
# display_other is the one that does not also hand a device with no display
# output to the VGA arbiter.
#
# No revision is declared here. spec/reg/model.spec already carries rev_id as
# the strap level 3 reads back, and one number in two files is one too many.

const   device_id              0x0000
const   subsys_vendor          0x1002
const   subsys_id              0x0000

# ---- The apertures, and where MSI-X lives ----
#
# BAR 0 is as wide as the VRAM spec/reg/model.spec declares and BAR 5 as wide
# as its bar_bytes, so the two levels cannot disagree about an aperture, and
# BAR 2 is the doorbell page spec/kfd/mmap.spec sizes.
#
# MSI-X gets BAR 4, the slot that is free precisely because BAR 0 and BAR 2
# are 64-bit and take two each. It cannot go in BAR 5: level 3 decodes all
# 512 KiB of that as registers, so a table placed in it would either shadow a
# register or need the register aperture to grow, and level 4 does not get to
# resize level 3. One page, the table at the bottom and the pending bit array
# half way up.

const   bar_msix                    4
const   msix_bytes               4096
const   msix_table_at               0
const   msix_pba_at              2048

# ---- The expansion ROM, which is where the video BIOS is presented ----
#
# amdgpu_get_bios_dgpu tries ATRM, then VFCT, then the VRAM copy, then
# amdgpu_read_bios, and only that last one is reachable on a machine with no
# ACPI method and no posted card, so the ROM BAR is the path this device has
# to answer. pci_map_rom assigns the window, sets the enable bit in the dword
# at 0x30 and reads the image out of it, and pci_get_rom_size walks the images
# from there, so the header at offset zero and the PCIR structure it points at
# are what the PCI core demands before amdgpu sees a byte.
#
# Four kilobytes, which is ours. The image spec/reg/vbios.spec describes is one
# kilobyte and the ROM window has to be a power of two no smaller than it; the
# address field starts at bit 11 so 2048 is the floor the header allows, and a
# page is the size everything else here is measured in. The whole window is
# backed rather than only the image, so a read past the last block answers with
# zeroes the way a real part with a short image does rather than refusing.

const   rom_bytes                4096

# ---- What the capabilities declare, also ours ----
#
# Power management version 3 is what a PCI Express function reports. The link
# is sixteen lanes at 16 GT/s, a claim about this device and not a reading off
# a board. Maximum payload 128 bytes is the smallest a function may report and
# the one nothing has to negotiate. Function level reset is offered, because
# reset is the point.

const   pm_version                  3
const   exp_payload                 0
const   exp_lnk_speed               4
const   exp_lnk_width              16

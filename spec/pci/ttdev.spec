# What the Tenstorrent function declares at the PCIe boundary. The counterpart
# of spec/pci/dev.spec and read the same way: some of it is established and the
# rest is a choice, and each block below says which it is.
#
# The vendor and device ids are tt-umd's, in
# device/api/umd/device/pcie/pci_ids.h and device/cpuset_lib.hpp, which is
# Apache-2.0 and so may be read into this tree. tt-kmd is the natural place to
# learn the rest of the surface and it is not on this disk, so nothing here
# comes from it and the lines it would have settled are refused below rather
# than guessed. The aperture sizes and the link are tt-isa's and spec/tt/pcie.spec
# holds them.
#
# Unlike amdgpu there is no matching table on disk to answer to. What is known
# about how the stack finds the part is that tt-umd looks for the vendor id and
# nothing else: cpuset_lib.cpp compares hwloc's vendor_id against 0x1e52, and
# scripts/iommu_detect.sh runs lspci filtered on the vendor alone. So the class
# code gates nothing that can be read here, and it is a declaration.

isa     pci
format  pkt
source  tt-umd@e5012a19146929302556ab30350ecb3cb65ff286+freebsd-pcireg.h+latimer

# ---- Who this device says it is ----
#
# One vendor and three parts. Wormhole B0 and Blackhole A0 are the two the ISA
# documentation covers and the two this model presents; Grendel is named by the
# same header and has no documented PCI Express tile here, so it is carried as
# an id and refused as a part.

const   vendor_id                 0x1e52
const   dev_wormhole              0x401e
const   dev_blackhole             0xb140
const   dev_grendel               0xfeed

# ---- The class, which is ours ----
#
# An accelerator with no display output. PCIC_ACCEL 0x12 with
# PCIS_ACCEL_PROCESSING 0x00 is 0x1200, read out of FreeBSD's pcireg.h under
# BSD-2-Clause for the same reason spec/pci/dev.spec reads its three from there:
# the values are PCI-SIG's and Linux's pci_ids.h is GPL-2.0.
#
# Nothing on this disk states what a real Wormhole or Blackhole reports, and the
# reasoning that gets to 0x1200 is ours rather than a reading. It is a
# declaration and the model would take a correction from one line of lspci.

const   class_accel               0x1200
const   header_type                 0x00
const   subsys_vendor             0x1e52
const   subsys_id                 0x0000

# ---- The apertures, by index rather than by size ----
#
# tt-umd's QUERY_MAPPINGS answers resource 0, 1 and 2, and pci_device.cpp maps
# those as bar 0, bar 2 and bar 4. Three resources at those three indices is
# only possible if each is a 64-bit memory BAR taking two slots, which is what
# is declared here; the sizes come from spec/tt/pcie.spec.
#
# Bar 0 and bar 4 are prefetchable and bar 2 is not. That is a choice, and the
# reason for it is that bar 2 is control registers the document restricts to
# aligned 32-bit accesses, while Blackhole's bar 4 is 32 GiB and has to be
# placed above four gigabytes by a host that is willing to prefetch it.

const   bar_win                        0
const   bar_ctl                        2
const   bar_noc                        4

# ---- The capability list ----
#
# Power management then PCI Express, and the chain ends there. Offsets are ours
# and each entry is on a dword boundary after the one before it.

const   cfg_bytes                   4096
const   cap_first                   0x40
const   cap_pm_at                   0x40
const   cap_exp_at                  0x48
const   ext_first                  0x100

# ---- What those capabilities say ----
#
# A version 2 endpoint. The link is what tt-isa states for each part: sixteen
# lanes at 16 GT/s for Wormhole's PCI Express 4.0 x16 and at 32 GT/s for
# Blackhole's 5.0 x16, which are LNKCAP speed encodings 4 and 5. Maximum
# payload 128 bytes and power management version 3 are ours, and are the values
# a function reports when it negotiates nothing.

const   exp_vers                       2
const   exp_type                       0
const   exp_payload                    0
const   exp_lnk_width                 16
const   wh_lnk_speed                   4
const   bh_lnk_speed                   5
const   pm_version                     3

# ---- What is refused, and what would settle each one ----
#
# No MSI and no MSI-X capability is declared, and the capability chain ends at
# the PCI Express capability rather than continuing to one. Nothing read here
# states which the function offers or how many vectors it has. What is on disk
# is one step below that question and does not answer it: the Blackhole DMA
# engine raises completion by writing a host physical address programmed into
# its channel registers in bar 2, and tt-umd polls the transfer size register
# rather than taking an interrupt at all. tt-kmd would settle it.
#
# No function level reset is declared, and the Device Capabilities FLR bit is
# clear. The reset the stack asks for is TENSTORRENT_IOCTL_RESET_DEVICE, whose
# modes include a PCI Express link reset, an ASIC reset and a device management
# controller reset, with configuration state saved and written back around
# them. That contract is a link reset plus a save and restore, which is a
# different thing from FLR, and declaring FLR because amdgpu wanted one would
# be modelling the wrong device.
#
# No expansion ROM. The device carries its firmware in SPI flash reached
# through the ARC tile, which is where tt-umd's SPI device classes read and
# write it, so there is no video BIOS analogue behind a ROM window and no
# probe path that depends on one.
#
# No Resizable BAR. Blackhole's bar 4 is 32 GiB and a host that cannot place it
# is a real case, so the capability is plausible and nothing here states that
# the part offers it.

const   msix_nvec                      0
const   rom_bytes                      0

# What a Tenstorrent part answers when tt-umd asks the kernel driver about it, one value per line, each with its own source.

isa     tt
format  devprop
vendor  tt
source  tt-umd@e5012a19146929302556ab30350ecb3cb65ff286+latimer

# ---- How a line reads ----
#
# The same as spec/kfd/node.spec. TARGET is a part spec/tt/noc.spec carries,
# and KIND is ttdev for the fields of TENSTORRENT_IOCTL_GET_DEVICE_INFO, ttdrv
# for TENSTORRENT_IOCTL_GET_DRIVER_INFO and ttsys for the sysfs attributes
# pci_device.cpp reads. Those are the questions tt-umd asks, in
# device/pcie/ioctl.h and device/pcie/pci_device.cpp, and they are not a GPU
# node's, so none of AMD's names appear.
#
# tt-kmd is not on this disk. The subsystem ids, the DMA buffer ceiling, the
# driver version and what sysfs says about the function have no line, and
# refuse by name until a card or tt-kmd gives one.

val worm  ttdev vendor_id      0x1e52   tt-umd device/cpuset_lib.hpp:59
val worm  ttdev device_id      0x401e   tt-umd device/api/umd/device/pcie/pci_ids.h:13
val worm  ttdev bus_dev_fn     0        latimer
val worm  ttdev pci_domain     0        latimer

val black ttdev vendor_id      0x1e52   tt-umd device/cpuset_lib.hpp:59
val black ttdev device_id      0xb140   tt-umd device/api/umd/device/pcie/pci_ids.h:14
val black ttdev bus_dev_fn     0        latimer
val black ttdev pci_domain     0        latimer

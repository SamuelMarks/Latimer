# The video BIOS amdgpu reads during probe. An `at` is a byte range read at a
# fixed offset, a `lit` is bytes compared somewhere, a `packet` is a structure
# laid down inside the image, and a `slot` is one entry of a master table in
# the order the header declares it. Where a table lands is Latimer's choice
# and is not in this file.
#
# A slot is `zero` where no path reachable on a discrete gfx1100 looks it up,
# `carry` with the revision the driver's own acceptance test settles, or
# `refuse` with a code and the answer that was wanted.

isa     rom
format  rom
source  linux-amdgpu_bios.c+atom.c+pci_rom.c+atombios.h+atomfirmware.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

# ---- Fixed offsets in the image ----

at      romsig        0x00   2
at      imgsize       0x02   1
at      pcirptr       0x18   2
at      nstrings      0x2F   1
at      atisig        0x30  10
at      hdrptr        0x48   2
at      vbdate        0x50  14
at      strstart      0x6E   2
at      partno        0x80  43
at      busmem        0x94  20

# ---- Bytes the driver compares ----

lit     atisig  0x20 0x37 0x36 0x31 0x32 0x39 0x35 0x35 0x32 0x30
lit     atom    0x41 0x54 0x4F 0x4D
lit     pcir    0x50 0x43 0x49 0x52

# ---- Structures ----

packet  cth      4
field   cth     structuresize                 0  2
field   cth     format_revision               2  1
field   cth     content_revision              3  1

packet  pcir    22
field   pcir    signature                     0  4
field   pcir    image_length                 16  2
field   pcir    indicator                    21  1

packet  romhdr  40
field   romhdr  atom_bios_string              4  4
field   romhdr  bios_segment_address          8  2
field   romhdr  protectedmodeoffset          10  2
field   romhdr  configfilenameoffset         12  2
field   romhdr  crc_block_offset             14  2
field   romhdr  vbios_bootupmessageoffset    16  2
field   romhdr  int10_offset                 18  2
field   romhdr  pcibusdevinitcode            20  2
field   romhdr  iobaseaddress                22  2
field   romhdr  subsystem_vendor_id          24  2
field   romhdr  subsystem_id                 26  2
field   romhdr  pci_info_offset              28  2
field   romhdr  masterhwfunction_offset      30  2
field   romhdr  masterdatatable_offset       32  2
field   romhdr  reserved                     34  2
field   romhdr  pspdirtableoffset            36  4

packet  fwinfo  72
field   fwinfo  firmware_revision             4  4
field   fwinfo  bootup_sclk_in10khz           8  4
field   fwinfo  bootup_mclk_in10khz          12  4
field   fwinfo  firmware_capability          16  4
field   fwinfo  main_call_parser_entry       20  4
field   fwinfo  bios_scratch_reg_startaddr   24  4
field   fwinfo  bootup_vddc_mv               28  2
field   fwinfo  bootup_vddci_mv              30  2
field   fwinfo  bootup_mvddc_mv              32  2
field   fwinfo  bootup_vddgfx_mv             34  2
field   fwinfo  mem_module_id                36  1
field   fwinfo  coolingsolution_id           37  1
field   fwinfo  mc_baseaddr_high             40  4
field   fwinfo  mc_baseaddr_low              44  4

# ---- Constants ----

const   rom_magic         0xAA55
const   pcir_magic        0x52494350
const   pcir_last         0x80
const   min_size          0x49
const   block             512
const   slot_base         4
const   slot_width        2
const   data_fwi_ptr      0x0C
const   data_iio_ptr      0x32
const   iio_nop           0
const   iio_start         1
const   pn_max            43
const   asic_init_done    0x00000200
const   scratch_asic      7
const   fw_posted         0x00000001

# The ROM header, the two master tables and the indirect io access table each
# carry a revision no code path on disk reads. atom_rom_header_v2_2 is the
# layout laid down here and 2.2 is the revision its own name gives it. The
# master tables and the indirect io table are named without one, so the image
# claims none for them and their slot entries say so.

const   romhdr_frev       2
const   romhdr_crev       2

# ---- The master data table, in the order the header declares it ----

slot data  0 utilitypipeline        zero
slot data  1 multimedia_info        zero
slot data  2 smc_dpm_info           zero
slot data  3 sw_datatable3          zero
slot data  4 firmwareinfo           carry 3 1
slot data  5 sw_datatable5          zero
slot data  6 lcd_info               zero
slot data  7 sw_datatable7          zero
slot data  8 smu_info               refuse vnorev navi31-smu_info-frev-crev
slot data  9 sw_datatable9          zero
slot data 10 sw_datatable10         zero
slot data 11 vram_usagebyfirmware   refuse vnorev navi31-vram_usagebyfirmware-frev-crev
slot data 12 gpio_pin_lut           zero
slot data 13 sw_datatable13         zero
slot data 14 gfx_info               refuse vnorev navi31-gfx_info-frev-crev
slot data 15 powerplayinfo          zero
slot data 16 sw_datatable16         zero
slot data 17 sw_datatable17         zero
slot data 18 sw_datatable18         zero
slot data 19 sw_datatable19         zero
slot data 20 sw_datatable20         zero
slot data 21 sw_datatable21         zero
slot data 22 displayobjectinfo      zero
slot data 23 indirectioaccess       carry 0 0
slot data 24 umc_info               refuse vnorev navi31-umc_info-frev-crev
slot data 25 sw_datatable25         zero
slot data 26 sw_datatable26         zero
slot data 27 dce_info               zero
slot data 28 vram_info              refuse vnorev navi31-vram_info-frev-crev
slot data 29 sw_datatable29         zero
slot data 30 integratedsysteminfo   zero
slot data 31 asic_profiling_info    zero
slot data 32 voltageobject_info     zero
slot data 33 sw_datatable33         zero
slot data 34 sw_datatable34         zero

# ---- The master command table, in the order the header declares it ----

slot cmd  0 asic_init                    refuse vnorev navi31-asic_init-atom-bytecode
slot cmd  1 cmd_function1                zero
slot cmd  2 cmd_function2                zero
slot cmd  3 cmd_function3                zero
slot cmd  4 digxencodercontrol           zero
slot cmd  5 cmd_function5                zero
slot cmd  6 cmd_function6                zero
slot cmd  7 cmd_function7                zero
slot cmd  8 cmd_function8                zero
slot cmd  9 cmd_function9                zero
slot cmd 10 setengineclock               zero
slot cmd 11 setmemoryclock               zero
slot cmd 12 setpixelclock                zero
slot cmd 13 enabledisppowergating        zero
slot cmd 14 cmd_function14               zero
slot cmd 15 cmd_function15               zero
slot cmd 16 cmd_function16               zero
slot cmd 17 cmd_function17               zero
slot cmd 18 cmd_function18               zero
slot cmd 19 cmd_function19               zero
slot cmd 20 cmd_function20               zero
slot cmd 21 cmd_function21               zero
slot cmd 22 cmd_function22               zero
slot cmd 23 cmd_function23               zero
slot cmd 24 cmd_function24               zero
slot cmd 25 cmd_function25               zero
slot cmd 26 cmd_function26               zero
slot cmd 27 cmd_function27               zero
slot cmd 28 cmd_function28               zero
slot cmd 29 cmd_function29               zero
slot cmd 30 cmd_function30               zero
slot cmd 31 cmd_function31               zero
slot cmd 32 cmd_function32               zero
slot cmd 33 cmd_function33               zero
slot cmd 34 blankcrtc                    zero
slot cmd 35 enablecrtc                   zero
slot cmd 36 cmd_function36               zero
slot cmd 37 cmd_function37               zero
slot cmd 38 cmd_function38               zero
slot cmd 39 cmd_function39               zero
slot cmd 40 cmd_function40               zero
slot cmd 41 getsmuclockinfo              zero
slot cmd 42 selectcrtc_source            zero
slot cmd 43 cmd_function43               zero
slot cmd 44 cmd_function44               zero
slot cmd 45 cmd_function45               zero
slot cmd 46 setdceclock                  zero
slot cmd 47 getmemoryclock               zero
slot cmd 48 getengineclock               zero
slot cmd 49 setcrtc_usingdtdtiming       zero
slot cmd 50 externalencodercontrol       zero
slot cmd 51 cmd_function51               zero
slot cmd 52 cmd_function52               zero
slot cmd 53 cmd_function53               zero
slot cmd 54 processi2cchanneltransaction zero
slot cmd 55 cmd_function55               zero
slot cmd 56 cmd_function56               zero
slot cmd 57 cmd_function57               zero
slot cmd 58 cmd_function58               zero
slot cmd 59 cmd_function59               zero
slot cmd 60 computegpuclockparam         zero
slot cmd 61 cmd_function61               zero
slot cmd 62 cmd_function62               zero
slot cmd 63 dynamicmemorysettings        zero
slot cmd 64 memorytraining               zero
slot cmd 65 cmd_function65               zero
slot cmd 66 cmd_function66               zero
slot cmd 67 setvoltage                   zero
slot cmd 68 cmd_function68               zero
slot cmd 69 readefusevalue               zero
slot cmd 70 cmd_function70               zero
slot cmd 71 cmd_function71               zero
slot cmd 72 cmd_function72               zero
slot cmd 73 cmd_function73               zero
slot cmd 74 cmd_function74               zero
slot cmd 75 cmd_function75               zero
slot cmd 76 dig1transmittercontrol       zero
slot cmd 77 cmd_function77               zero
slot cmd 78 processauxchanneltransaction zero
slot cmd 79 cmd_function79               zero
slot cmd 80 getvoltageinfo               zero

/* Generated from spec/tt/noc.spec by gen/ltgen.ml. Do not edit. */
/* The grid came out of the diagram the documentation draws itself with. */

#ifndef LT_NOC_IDS_H
#define LT_NOC_IDS_H

#include <stdint.h>

#define LT_NOC_NKIND    9u
#define LT_NOC_NPART    2u
#define LT_NOC_MAXW    17u
#define LT_NOC_MAXH    12u
#define LT_NOC_MAXT   204u

typedef enum {
    LT_NK_EMPTY      =  0,
    LT_NK_TENSIX     =  1,
    LT_NK_DRAM       =  2,
    LT_NK_ETH        =  3,
    LT_NK_PCIE       =  4,
    LT_NK_ARC        =  5,
    LT_NK_ROUTER     =  6,
    LT_NK_SECURITY   =  7,
    LT_NK_L2CPU      =  8,
    LT_NK_COUNT      =  9
} lt_nkin_t;

typedef enum {
    LT_NP_WORM       =  0,
    LT_NP_BLACK      =  1,
    LT_NP_COUNT      =  2
} lt_npart_t;

#define LT_NC_NIU0_AT                  4289855488ull
#define LT_NC_NIU1_AT                  4289921024ull
#define LT_NC_WH_NIU_SPAN                    4096ull
#define LT_NC_WH_CMDBUF                      1024ull
#define LT_NC_WH_NCMDBUF                        4ull
#define LT_NC_BH_NIU_SPAN                    8192ull
#define LT_NC_BH_CMDBUF                      2048ull
#define LT_NC_BH_NCMDBUF                        4ull
#define LT_NC_WH_FLIT                          32ull
#define LT_NC_WH_MAXLEN                      8192ull
#define LT_NC_WH_BELEN                         32ull
#define LT_NC_BH_FLIT                          64ull
#define LT_NC_BH_MAXLEN                     16384ull
#define LT_NC_BH_BELEN                         64ull
#define LT_NC_MMIOLEN                           4ull
#define LT_NC_WH_MMIO_AT               4278190080ull
#define LT_NC_ALGN_C4                           4ull
#define LT_NC_ALGN_C16                         16ull
#define LT_NC_ALGN_C32                         32ull
#define LT_NC_ALGN_DA16                        16ull
#define LT_NC_ALGN_DA32                        32ull
#define LT_NC_NOC_CMD_RD                        0ull
#define LT_NC_NOC_CMD_AT                        1ull
#define LT_NC_NOC_CMD_WR                        2ull
#define LT_NC_NOC_CMD_RSVD                      3ull
#define LT_NC_VC_UNI_A                          0ull
#define LT_NC_VC_UNI_B                          1ull
#define LT_NC_VC_BRCST                          2ull
#define LT_NC_VC_RESP                           3ull

#define LT_NB_NOC_TYPE             0x00020000u
#define LT_NB_NOC_WR_BE            0x00010002u
#define LT_NB_NOC_WR_INL           0x00010003u
#define LT_NB_NOC_RESP             0x00010004u
#define LT_NB_NOC_BRCST            0x00010005u
#define LT_NB_NOC_LINKED           0x00010006u
#define LT_NB_NOC_VC_STAT          0x00010007u
#define LT_NB_NOC_PATH_RSV         0x00010008u
#define LT_NB_NOC_DROP_ACK         0x00010009u
#define LT_NB_NOC_SVC_BUD          0x0001000Du
#define LT_NB_NOC_SVC_CLS          0x0002000Eu
#define LT_NB_NOC_BRCST_XY         0x00010010u
#define LT_NB_NOC_BRCST_SI         0x00010011u
#define LT_NB_NOC_ARB_PRI          0x0004001Bu
#define LT_NB_BH_L1_ACC            0x0001001Fu
#define LT_NB_WH_UNI_ADDR          0x00240000u
#define LT_NB_WH_UNI_X             0x00060024u
#define LT_NB_WH_UNI_Y             0x0006002Au
#define LT_NB_WH_BC_ENDX           0x00060024u
#define LT_NB_WH_BC_ENDY           0x0006002Au
#define LT_NB_WH_BC_STX            0x00060030u
#define LT_NB_WH_BC_STY            0x00060036u
#define LT_NB_BH_UNI_X             0x00060000u
#define LT_NB_BH_UNI_Y             0x00060006u
#define LT_NB_BH_BC_ENDX           0x00060000u
#define LT_NB_BH_BC_ENDY           0x00060006u
#define LT_NB_BH_BC_STX            0x0006000Cu
#define LT_NB_BH_BC_STY            0x00060012u

typedef struct {
    const char *name;
    const char *src;
    uint8_t     w;
    uint8_t     h;
    uint8_t     abits;
    uint16_t    at;
} lt_ngeo_t;

typedef struct {
    const char *name;
    uint64_t    val;
    const char *src;
} lt_ncst_t;

extern const lt_ngeo_t   lt_noc_geo[];
extern const uint8_t     lt_noc_grid[];
extern const uint32_t    lt_noc_gridn;
extern const uint64_t    lt_noc_size[LT_NOC_NPART][LT_NK_COUNT];
extern const uint64_t    lt_noc_niu[LT_NOC_NPART][LT_NK_COUNT];
extern const uint8_t     lt_noc_hniu[LT_NOC_NPART][LT_NK_COUNT];
extern const char *const lt_noc_kind[];
extern const lt_ncst_t   lt_noc_cst[];
extern const uint32_t    lt_noc_cstn;
extern const char *const lt_noc_src;

#endif

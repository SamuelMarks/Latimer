/*
 * lt_kfd.h — the KFD ioctl surface, the render node beside it, and the
 * sysfs tree the runtime reads its topology out of.
 *
 * What a process that thinks it is talking to /dev/kfd reaches. Numbers,
 * sizes and field offsets are generated from the kernel's own headers;
 * this is only the way in.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_KFD_H
#define LT_KFD_H

#include "lt.h"
#include "lt_dvc.h"
#include "kfd_ids.h"

/* ---- Ceilings ---- */

#define LT_MAX_KBUF   4096u
#define LT_MAX_KFD    8u
#define LT_MAX_KEVW   64u
#define LT_MAX_KPATH  64u

/* ---- What a caller sees ---- */

#define LT_KFD_PATH   "/dev/kfd"
#define LT_KFD_FD0    0x4B000000
#define LT_DRM_PATH   "/dev/dri/renderD"
#define LT_DRM_FD0    0x4D000000
#define LT_TOP_PATH   "/sys/devices/virtual/kfd/kfd/topology/"

#if defined(__aarch64__)
#define LT_KUTOP      (1ull << 48)   /* per linux tree/arch/arm64/include/asm/processor.h:55 */
#elif defined(__riscv)
#define LT_KUTOP      (1ull << 56)   /* per linux tree/arch/riscv/include/asm/pgtable.h:1075 */
#else
#define LT_KUTOP      (1ull << 47)   /* per linux tree/arch/x86/include/asm/page_64_types.h:54 */
#endif

#define LT_KE_OK       0
#define LT_KE_PERM    (-1)
#define LT_KE_NOENT   (-2)
#define LT_KE_BADF    (-9)
#define LT_KE_NOMEM   (-12)
#define LT_KE_FAULT   (-14)
#define LT_KE_BUSY    (-16)
#define LT_KE_NODEV   (-19)
#define LT_KE_INVAL   (-22)
#define LT_KE_NOSYS   (-38)

/* ---- Rule 9 departure: the thread that watches the doorbell page ---- */

typedef void *(*lt_thrfn_t)(void *);

/* ---- src/dev/ioc: /dev/kfd ---- */

lt_res_t    lt_kdini(void);
int         lt_kopen(const char *path);
int         lt_kis(int fd);
int         lt_kclos(int fd);
int         lt_kioc(int fd, uint32_t req, void *arg);
void        lt_kfid(uint32_t fid);
int         lt_kmmap(int fd, uint64_t off, uint64_t len, uint64_t *kind);
int         lt_kring(lt_dvst_t *d, uint64_t dboff, uint64_t widx);
lt_kioc_t   lt_kwhich(uint32_t nr);
const char *lt_kname(lt_kioc_t k);
uint32_t    lt_knmiss(void);

/* ---- src/dev/ioc: /dev/dri/renderD<N> ---- */

int         lt_ropen(const char *path);
int         lt_ris(int fd);
int         lt_rclos(int fd);
int         lt_rioc(int fd, uint32_t req, void *arg);
int         lt_rmmap(int fd, uint64_t off, uint64_t len, uint64_t *poff);
const char *lt_rname(uint32_t nr);

/* ---- src/dev/ioc: the topology tree ---- */

uint32_t    lt_ktnum(void);
const char *lt_ktpth(uint32_t i);
int         lt_ktrd(const char *path, char *buf, uint32_t n);

/* ---- Inside src/dev/ioc ---- */

int lt_khnd(lt_kioc_t k, uint8_t *a);

#endif /* LT_KFD_H */

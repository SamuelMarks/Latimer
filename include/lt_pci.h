/*
 * lt_pci.h — the PCIe boundary.
 *
 * Configuration space and the capabilities behind it, what this device
 * declares itself to be when a driver enumerates it, and the six BAR slots
 * and the expansion ROM an address is decoded against. Layouts and identity
 * are generated from spec/pci; the function that answers with them is
 * src/dev/pci.
 *
 * (c) 2026 Zane Hambly.
 */

#ifndef LT_PCI_H
#define LT_PCI_H

#include "lt.h"
#include "lt_dvc.h"
#include "pci_ids.h"
#include "pdev_ids.h"

/* ---- Ceilings ---- */

#define LT_MAX_PBAR  6u
#define LT_PROM      LT_MAX_PBAR
#define LT_MAX_PSLT  (LT_MAX_PBAR + 1u)
#define LT_MAX_PVEC  4u
#define LT_MAX_PIRQ  1024u

/* ---- Which aperture an address landed in ---- */

typedef enum {
    LT_PA_NONE = 0,
    LT_PA_VRAM,
    LT_PA_DBELL,
    LT_PA_MSIX,
    LT_PA_MMIO,
    LT_PA_ROM,
    LT_PA_COUNT
} lt_pap_t;

/* ---- What one access off the bus decoded to ---- */

typedef struct {
    uint64_t off;
    uint32_t bar;
    uint32_t len;
    lt_pap_t apr;
} lt_pacc_t;

/* ---- src/dev/pci ---- */

uint32_t  lt_pfld(uint32_t w, uint32_t b);
uint32_t  lt_pput(uint32_t w, uint32_t b, uint32_t v);
uint32_t  lt_pmsk(uint32_t b);

lt_res_t  lt_pini(lt_dvst_t *d);
void      lt_prst(void);
int       lt_pup(void);

uint32_t  lt_pcrd(uint32_t off, uint32_t len);
lt_res_t  lt_pcwr(uint32_t off, uint32_t len, uint32_t v);

lt_res_t  lt_pbdec(uint64_t addr, uint32_t len, lt_pacc_t *t);
uint64_t  lt_pbat(uint32_t bar);
uint64_t  lt_pbsz(uint32_t bar);
int       lt_pmen(void);
int       lt_pbme(void);

int       lt_prmen(void);
uint32_t  lt_prsz(void);
uint32_t  lt_prrd(uint64_t off, uint32_t len);

uint32_t  lt_pmxr(uint64_t off);
lt_res_t  lt_pmxw(uint64_t off, uint32_t v);
uint32_t  lt_pirq(void);
uint32_t  lt_pnflr(void);
lt_res_t  lt_pflr(void);

#endif /* LT_PCI_H */

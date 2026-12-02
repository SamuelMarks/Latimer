/*
 * trobust.c — malformed input.
 *
 * Every byte of a guest binary is hostile. These are the cases that would
 * otherwise be read off the end of somebody's allocation.
 *
 * (c) 2026 Zane Hambly.
 */

#include "tharns.h"
#include "lt_dev.h"

static uint8_t  buf[8192];
static lt_img_t img;

static const uint32_t code2[2] = { 0xBF810000u, 0xBF800000u };

static uint32_t good(void)
{
    return th_img(buf, sizeof buf, LT_ISA_GCN, 3, 0x41u, code2, 2);
}

static void wr16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}

static void wr64(uint8_t *p, uint64_t v)
{
    for (int i = 0; i < 8; i++) p[i] = (uint8_t)((v >> (i * 8)) & 0xFFu);
}

static void rob01(void)
{
    static const uint8_t tiny[8] = { 0x7F, 'E', 'L', 'F', 2, 1, 1, 0 };
    CHEQI(lt_load(&img, tiny, sizeof tiny), LT_ETRUNC);
    PASS();
}
TH_REG("rob", 1, "shorter than an ELF header", rob01)

static void rob02(void)
{
    uint32_t n = good();
    buf[1] = 'X';
    CHEQI(lt_load(&img, buf, n), LT_EBAD);
    PASS();
}
TH_REG("rob", 2, "bad magic", rob02)

static void rob03(void)
{
    uint32_t n = good();
    buf[4] = 1;
    CHEQI(lt_load(&img, buf, n), LT_EBAD);
    PASS();
}
TH_REG("rob", 3, "32-bit class refused", rob03)

static void rob04(void)
{
    uint32_t n = good();
    buf[5] = 2;
    CHEQI(lt_load(&img, buf, n), LT_EBAD);
    PASS();
}
TH_REG("rob", 4, "big-endian refused", rob04)

static void rob05(void)
{
    uint32_t n = good();
    buf[16] = 9;
    CHEQI(lt_load(&img, buf, n), LT_EBAD);
    PASS();
}
TH_REG("rob", 5, "unknown e_type refused", rob05)

static void rob06(void)
{
    uint32_t n = good();
    wr64(buf + 40, 0xFFFFFFF0u);
    CHEQI(lt_load(&img, buf, n), LT_ETRUNC);
    PASS();
}
TH_REG("rob", 6, "section table off the end", rob06)

static void rob07(void)
{
    uint32_t n = good();
    wr16(buf + 60, 60000);
    CHEQI(lt_load(&img, buf, n), LT_EFULL);
    PASS();
}
TH_REG("rob", 7, "section count over the ceiling", rob07)

static void rob08(void)
{
    uint32_t n = good();
    wr16(buf + 62, 99);
    CHEQI(lt_load(&img, buf, n), LT_EBAD);
    PASS();
}
TH_REG("rob", 8, "shstrndx out of range", rob08)

static void rob09(void)
{
    uint32_t n  = good();
    uint32_t sh = (uint32_t)buf[40] | ((uint32_t)buf[41] << 8)
                | ((uint32_t)buf[42] << 16) | ((uint32_t)buf[43] << 24);

    wr64(buf + sh + 64 + 32, 0xFFFFFF00u);
    CHEQI(lt_load(&img, buf, n), LT_ETRUNC);
    PASS();
}
TH_REG("rob", 9, "a section larger than the image", rob09)

static void rob10(void)
{
    uint32_t n  = good();
    uint32_t sh = (uint32_t)buf[40] | ((uint32_t)buf[41] << 8)
                | ((uint32_t)buf[42] << 16) | ((uint32_t)buf[43] << 24);

    buf[sh + 2 * 64 + 40] = 77;
    CHEQI(lt_load(&img, buf, n), LT_EBAD);
    PASS();
}
TH_REG("rob", 10, "symtab linked to a missing strtab", rob10)

static void rob11(void)
{
    CHEQI(lt_load(&img, (const uint8_t *)"", 0u), LT_ETRUNC);
    PASS();
}
TH_REG("rob", 11, "an empty image", rob11)

/* ---- A real cubin, damaged ---- */

static uint8_t  cub[65536];
static uint32_t clen;

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | (uint16_t)((uint16_t)p[1] << 8));
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)rd16(p) | ((uint32_t)rd16(p + 2) << 16);
}

static uint64_t rd64(const uint8_t *p)
{
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}

static int cload(void)
{
    FILE  *f = fopen("tests/kernels/tri_vadd.cubin", "rb");
    size_t n;

    if (f == NULL) return 0;
    memset(cub, 0, sizeof cub);
    n = fread(cub, 1u, sizeof cub, f);
    fclose(f);
    clen = (uint32_t)n;
    return clen > 1024u && cuInit(0u) == CUDA_SUCCESS;
}

static uint8_t *shp(uint32_t i)
{
    return cub + rd64(cub + 40) + (uint64_t)i * 64u;
}

static uint32_t sfind(const char *name)
{
    uint32_t       ns = rd16(cub + 60);
    const uint8_t *st = cub + rd64(shp(rd16(cub + 62)) + 24);

    for (uint32_t i = 0; i < ns; i++)
        if (strcmp((const char *)st + rd32(shp(i)), name) == 0) return i;
    return ns;
}

static uint32_t nvirec(uint32_t s, uint8_t att)
{
    uint64_t o = rd64(shp(s) + 24);
    uint64_t n = rd64(shp(s) + 32);
    uint64_t p = 0;

    while (p + 4u <= n) {
        uint8_t  f = cub[o + p];
        uint64_t l = rd16(cub + o + p + 2u);

        if (f == 4u && cub[o + p + 1u] == att) return (uint32_t)(o + p);
        p += (f == 4u) ? 4u + l : 4u;
    }
    return 0u;
}

static uint32_t symfn(void)
{
    uint32_t i = sfind(".symtab");
    uint64_t o, z;

    if (i >= rd16(cub + 60)) return 0u;
    o = rd64(shp(i) + 24);
    z = rd64(shp(i) + 32);
    for (uint64_t k = 0; k + 24u <= z; k += 24u)
        if ((cub[o + k + 4u] & 0x0Fu) == 2u) return (uint32_t)(o + k);
    return 0u;
}

static void rob12(void)
{
    static const char stub[2] = { 0x7F, 0 };
    void *m = NULL;

    CHEQI(cuInit(0u), CUDA_SUCCESS);
    CHEQI(cuModuleLoadData(&m, stub), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 12, "an ELF magic that stops after one byte", rob12)

static void rob13(void)
{
    void *m = NULL;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    wr64(cub + 40, 0x40000000u);
    CHEQI(cuModuleLoadData(&m, cub), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 13, "a cubin whose section table is past the ceiling", rob13)

static void rob14(void)
{
    void    *m = NULL;
    uint32_t i;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    i = sfind(".text.vector_add");
    CHNE(i, rd16(cub + 60));
    wr64(shp(i) + 24, 0x00300000u);
    CHEQI(cuModuleLoadData(&m, cub), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 14, "a section header pointing outside the image", rob14)

static void rob15(void)
{
    void *m = NULL;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    memset(cub + 512, 0, sizeof cub - 512u);
    CHEQI(cuModuleLoadData(&m, cub), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 15, "a cubin cut short of its section table", rob15)

static void rob16(void)
{
    void    *m = NULL;
    uint32_t i;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    i = sfind(".strtab");
    CHNE(i, rd16(cub + 60));
    memset(cub + rd64(shp(i) + 24), 'A', (size_t)rd64(shp(i) + 32));
    CHEQI(cuModuleLoadData(&m, cub), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 16, "a string table that never terminates", rob16)

static void rob17(void)
{
    void    *m = NULL, *f = NULL;
    uint32_t at;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    at = nvirec(sfind(".nv.info.vector_add"), 0x17u);
    CHNE(at, 0u);
    wr16(cub + at + 2, 0xFFFF);
    CHEQI(cuModuleLoadData(&m, cub), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "vector_add"), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 17, "an .nv.info record longer than the section holding it", rob17)

static void rob18(void)
{
    void    *m = NULL, *f = NULL;
    uint32_t at;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    at = nvirec(sfind(".nv.info.vector_add"), 0x17u);
    CHNE(at, 0u);
    wr16(cub + at + 10, 0xFF00);
    CHEQI(cuModuleLoadData(&m, cub), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "vector_add"), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 18, "a parameter that starts past the parameter block", rob18)

static void rob19(void)
{
    void    *m = NULL, *f = NULL;
    uint32_t at;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    at = symfn();
    CHNE(at, 0u);
    wr64(cub + at + 16, 0x00100000u);
    CHEQI(cuModuleLoadData(&m, cub), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "vector_add"), CUDA_ERROR_INVALID_IMAGE);
    PASS();
}
TH_REG("rob", 19, "a kernel body that runs off the end of the image", rob19)

static void rob20(void)
{
    void    *m = NULL, *f = NULL;
    uint32_t i;

    if (!cload()) SKIP("no tri_vadd.cubin here");
    i = sfind(".text.vector_add");
    CHNE(i, rd16(cub + 60));
    cub[(size_t)(shp(i) - cub) + 47u] = 0xFFu;
    CHEQI(cuModuleLoadData(&m, cub), CUDA_SUCCESS);
    CHEQI(cuModuleGetFunction(&f, m, "vector_add"), CUDA_SUCCESS);
    PASS();
}
TH_REG("rob", 20, "a register count the front end never believed", rob20)

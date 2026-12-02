/*
 * rocr.c — ROCm's own hsa-runtime64 against Palare, one step at a time:
 * init, one GPU agent, a queue, a code object, a dispatch, sixteen sums.
 * Stops at the first step that does not pass and says which.
 *
 * (c) 2026 Zane Hambly.
 */

#define _POSIX_C_SOURCE 200809L
#include <hsa.h>
#include <hsa_ext_amd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 16u

static hsa_agent_t  GPU, CPU;
static int          NGPU, NCPU;
static hsa_region_t KARG, FINE;
static int          HAVEK, HAVEF;

static void say(int step, const char *what, hsa_status_t st)
{
    const char *s = NULL;
    (void)hsa_status_string(st, &s);
    printf("step %d %-32s %s (%d)\n", step, what, st == HSA_STATUS_SUCCESS ? "ok" : "FAILED",
           (int)st);
    if (st != HSA_STATUS_SUCCESS && s != NULL) printf("        %s\n", s);
    fflush(stdout);
}

static hsa_status_t isaname(hsa_isa_t isa, void *d)
{
    char name[128] = { 0 };
    (void)d;
    (void)hsa_isa_get_info_alt(isa, HSA_ISA_INFO_NAME, name);
    printf("        isa %s\n", name);
    return HSA_STATUS_SUCCESS;
}

static hsa_status_t agents(hsa_agent_t a, void *d)
{
    hsa_device_type_t t;
    char name[64] = { 0 };
    (void)d;
    (void)hsa_agent_get_info(a, HSA_AGENT_INFO_DEVICE, &t);
    (void)hsa_agent_get_info(a, HSA_AGENT_INFO_NAME, name);
    printf("        agent %s %s\n", t == HSA_DEVICE_TYPE_GPU ? "gpu" : "cpu", name);
    if (t == HSA_DEVICE_TYPE_GPU) { GPU = a; NGPU++; (void)hsa_agent_iterate_isas(a, isaname, NULL); }
    if (t == HSA_DEVICE_TYPE_CPU) { CPU = a; NCPU++; }
    return HSA_STATUS_SUCCESS;
}

static hsa_status_t regions(hsa_region_t r, void *d)
{
    hsa_region_segment_t seg;
    uint32_t fl = 0u;
    (void)d;
    (void)hsa_region_get_info(r, HSA_REGION_INFO_SEGMENT, &seg);
    if (seg != HSA_REGION_SEGMENT_GLOBAL) return HSA_STATUS_SUCCESS;
    (void)hsa_region_get_info(r, HSA_REGION_INFO_GLOBAL_FLAGS, &fl);
    if ((fl & HSA_REGION_GLOBAL_FLAG_KERNARG) && !HAVEK) { KARG = r; HAVEK = 1; }
    if ((fl & HSA_REGION_GLOBAL_FLAG_FINE_GRAINED) && !HAVEF) { FINE = r; HAVEF = 1; }
    return HSA_STATUS_SUCCESS;
}

static void qerr(hsa_status_t st, hsa_queue_t *q, void *d)
{
    (void)q; (void)d;
    say(3, "queue error callback", st);
    exit(3);
}

static uint8_t *slurp(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    uint8_t *p;
    long k;
    if (f == NULL) return NULL;
    (void)fseek(f, 0, SEEK_END);
    k = ftell(f);
    (void)fseek(f, 0, SEEK_SET);
    p = malloc((size_t)k);
    if (p == NULL || fread(p, 1, (size_t)k, f) != (size_t)k) { fclose(f); free(p); return NULL; }
    fclose(f);
    *n = (size_t)k;
    return p;
}

static int dispatch(hsa_queue_t *q, uint64_t ko, void *karg, hsa_signal_t sig)
{
    uint64_t idx = hsa_queue_add_write_index_screlease(q, 1);
    hsa_kernel_dispatch_packet_t *p =
        (hsa_kernel_dispatch_packet_t *)q->base_address + (idx % q->size);
    uint16_t hdr;
    memset(p, 0, sizeof *p);
    p->setup = 1u << HSA_KERNEL_DISPATCH_PACKET_SETUP_DIMENSIONS;
    p->workgroup_size_x = 8; p->workgroup_size_y = 1; p->workgroup_size_z = 1;
    p->grid_size_x = N; p->grid_size_y = 1; p->grid_size_z = 1;
    p->kernel_object = ko;
    p->kernarg_address = karg;
    p->completion_signal = sig;
    hdr = (uint16_t)(HSA_PACKET_TYPE_KERNEL_DISPATCH << HSA_PACKET_HEADER_TYPE)
        | (uint16_t)(HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCACQUIRE_FENCE_SCOPE)
        | (uint16_t)(HSA_FENCE_SCOPE_SYSTEM << HSA_PACKET_HEADER_SCRELEASE_FENCE_SCOPE);
    __atomic_store_n(&p->header, hdr, __ATOMIC_RELEASE);
    hsa_signal_store_screlease(q->doorbell_signal, (hsa_signal_value_t)idx);
    for (int i = 0; i < 10000; i++) {
        struct timespec ts = { 0, 1000000L };
        if (hsa_signal_load_scacquire(sig) == 0) return 0;
        nanosleep(&ts, NULL);
    }
    return -1;
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "tests/kernels/tri_vadd.hsaco";
    hsa_status_t st;
    hsa_queue_t *q = NULL;
    hsa_code_object_reader_t rd;
    hsa_executable_t exe;
    hsa_executable_symbol_t sym;
    hsa_signal_t sig;
    uint64_t ko = 0u, *ka = NULL;
    uint32_t kasz = 0u, qmin = 0u;
    float *a, *b, *c;
    uint8_t *img;
    size_t n = 0u;
    int bad = 0;

    st = hsa_init();
    say(1, "hsa_init", st);
    if (st != HSA_STATUS_SUCCESS) return 1;
    st = hsa_iterate_agents(agents, NULL);
    say(1, "hsa_iterate_agents", st);
    printf("        %d gpu agent(s), %d cpu agent(s)\n", NGPU, NCPU);
    if (st != HSA_STATUS_SUCCESS || NGPU != 1) { puts("stop: step 1"); return 1; }

    (void)hsa_agent_get_info(GPU, HSA_AGENT_INFO_QUEUE_MIN_SIZE, &qmin);
    st = hsa_queue_create(GPU, qmin < 64u ? 64u : qmin, HSA_QUEUE_TYPE_MULTI, qerr, NULL,
                          UINT32_MAX, UINT32_MAX, &q);
    say(2, "hsa_queue_create", st);
    if (st != HSA_STATUS_SUCCESS) { puts("stop: step 2"); return 2; }

    img = slurp(path, &n);
    if (img == NULL) { printf("cannot read %s\n", path); return 3; }
    st = hsa_code_object_reader_create_from_memory(img, n, &rd);
    say(3, "code_object_reader", st);
    if (st == HSA_STATUS_SUCCESS)
        st = hsa_executable_create_alt(HSA_PROFILE_BASE, HSA_DEFAULT_FLOAT_ROUNDING_MODE_DEFAULT,
                                       NULL, &exe);
    say(3, "hsa_executable_create_alt", st);
    if (st == HSA_STATUS_SUCCESS)
        st = hsa_executable_load_agent_code_object(exe, GPU, rd, NULL, NULL);
    say(3, "load_agent_code_object", st);
    if (st == HSA_STATUS_SUCCESS) st = hsa_executable_freeze(exe, NULL);
    say(3, "hsa_executable_freeze", st);
    if (st == HSA_STATUS_SUCCESS)
        st = hsa_executable_get_symbol_by_name(exe, "vector_add.kd", &GPU, &sym);
    say(3, "get_symbol_by_name", st);
    if (st == HSA_STATUS_SUCCESS) {
        (void)hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_OBJECT, &ko);
        (void)hsa_executable_symbol_get_info(sym, HSA_EXECUTABLE_SYMBOL_INFO_KERNEL_KERNARG_SEGMENT_SIZE, &kasz);
        printf("        kernel_object %#llx kernarg %u\n", (unsigned long long)ko, kasz);
    }
    if (st != HSA_STATUS_SUCCESS) { puts("stop: step 3 (load)"); return 3; }

    (void)hsa_agent_iterate_regions(GPU, regions, NULL);
    (void)hsa_agent_iterate_regions(CPU, regions, NULL);
    printf("        kernarg region %s, fine region %s\n", HAVEK ? "found" : "none", HAVEF ? "found" : "none");
    if (!HAVEK || !HAVEF) { puts("stop: step 3 (regions)"); return 3; }
    st = hsa_memory_allocate(KARG, kasz < 64u ? 64u : kasz, (void **)&ka);
    say(3, "kernarg allocate", st);
    if (st == HSA_STATUS_SUCCESS) st = hsa_memory_allocate(FINE, N * sizeof(float), (void **)&a);
    if (st == HSA_STATUS_SUCCESS) st = hsa_memory_allocate(FINE, N * sizeof(float), (void **)&b);
    if (st == HSA_STATUS_SUCCESS) st = hsa_memory_allocate(FINE, N * sizeof(float), (void **)&c);
    say(3, "data allocate", st);
    if (st != HSA_STATUS_SUCCESS) { puts("stop: step 3 (memory)"); return 3; }
    for (uint32_t i = 0u; i < N; i++) { a[i] = (float)i; b[i] = (float)(2u * i); c[i] = -1.0f; }
    ka[0] = (uint64_t)(uintptr_t)a; ka[1] = (uint64_t)(uintptr_t)b;
    ka[2] = (uint64_t)(uintptr_t)c; ka[3] = N; ka[4] = 8u;

    st = hsa_signal_create(1, 0, NULL, &sig);
    say(3, "hsa_signal_create", st);
    if (st != HSA_STATUS_SUCCESS) { puts("stop: step 3 (signal)"); return 3; }
    if (dispatch(q, ko, ka, sig) != 0) { puts("step 3 dispatch                        FAILED (signal never came down)"); puts("stop: step 3 (dispatch)"); return 3; }
    for (uint32_t i = 0u; i < N; i++) if (c[i] != a[i] + b[i]) bad++;
    printf("step 3 %-32s %s (%d of %u wrong)\n", "sixteen sums", bad == 0 ? "ok" : "FAILED", bad, N);
    if (bad != 0) { puts("stop: step 3 (results)"); return 3; }
    (void)hsa_signal_destroy(sig);
    (void)hsa_queue_destroy(q);
    (void)hsa_shut_down();
    puts("all three steps passed");
    return 0;
}

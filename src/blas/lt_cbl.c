/*
 * lt_cbl.c — the cuBLAS calls Latimer answers itself.
 *
 * Nine level-1 routines run as Booth-generated PTX through the virtual
 * device, and every one of them says so on the way past.
 *
 * (c) 2026 Zane Hambly.
 */

#include "lt_cbl.h"
#include "lt_ent.h"
#include "lt_dev.h"
#include "lt_why.h"
#include "lt_obs.h"
#include "blas_sub.h"
#include <string.h>
#include <assert.h>
#include <math.h>

/* ---- Ceilings ---- */

#define CB_NRT   12u
#define CB_LANE  64u
#define CB_NCHK  65535u
#define CB_MAXCH 32771u
#define CB_MAXBT 1048576u

#define K_AXPY   0u
#define K_SCAL   1u
#define K_COPY   2u
#define K_SWAP   3u
#define K_ROT    4u
#define K_DOT    5u
#define K_ASUM   6u
#define K_NRM2   7u
#define K_IMAX   8u
#define K_GEMM   9u
#define K_HGEMM  10u
#define K_STRSM  11u

/* ---- The kernels ---- */

static const char *const P_SAXPY =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry saxpy (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .f32 param2,\n"
    "\t.param .u32 param3\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<7>;\n"
    "\t.reg .u64  %rd<9>;\n"
    "\t.reg .f32  %f<6>;\n"
    "\t.reg .pred %p<2>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.f32 %f1, [param2];\n"
    "\tld.param.u32 %r1, [param3];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.lt.s32 %p1, %r6, %r1;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB2;\n"
    "$BB1:\n"
    "\tcvt.u64.u32 %rd4, %r6;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd2;\n"
    "\tcvt.u64.u32 %rd6, %r6;\n"
    "\tmad.lo.u64 %rd5, %rd6, 4, %rd1;\n"
    "\tld.global.f32 %f2, [%rd5];\n"
    "\tmul.rn.f32 %f3, %f1, %f2;\n"
    "\tcvt.u64.u32 %rd8, %r6;\n"
    "\tmad.lo.u64 %rd7, %rd8, 4, %rd2;\n"
    "\tld.global.f32 %f4, [%rd7];\n"
    "\tadd.rn.f32 %f5, %f3, %f4;\n"
    "\tst.global.f32 [%rd3], %f5;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SSCAL =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry sscal (\n"
    "\t.param .u64 param0,\n"
    "\t.param .f32 param1,\n"
    "\t.param .u32 param2\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<7>;\n"
    "\t.reg .u64  %rd<6>;\n"
    "\t.reg .f32  %f<4>;\n"
    "\t.reg .pred %p<2>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.f32 %f1, [param1];\n"
    "\tld.param.u32 %r1, [param2];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.lt.s32 %p1, %r6, %r1;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB2;\n"
    "$BB1:\n"
    "\tcvt.u64.u32 %rd3, %r6;\n"
    "\tmad.lo.u64 %rd2, %rd3, 4, %rd1;\n"
    "\tcvt.u64.u32 %rd5, %r6;\n"
    "\tmad.lo.u64 %rd4, %rd5, 4, %rd1;\n"
    "\tld.global.f32 %f2, [%rd4];\n"
    "\tmul.rn.f32 %f3, %f1, %f2;\n"
    "\tst.global.f32 [%rd2], %f3;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SCOPY =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry scopy (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .u32 param2\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<7>;\n"
    "\t.reg .u64  %rd<7>;\n"
    "\t.reg .f32  %f<2>;\n"
    "\t.reg .pred %p<2>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.u32 %r1, [param2];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.lt.s32 %p1, %r6, %r1;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB2;\n"
    "$BB1:\n"
    "\tcvt.u64.u32 %rd4, %r6;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd2;\n"
    "\tcvt.u64.u32 %rd6, %r6;\n"
    "\tmad.lo.u64 %rd5, %rd6, 4, %rd1;\n"
    "\tld.global.f32 %f1, [%rd5];\n"
    "\tst.global.f32 [%rd3], %f1;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SSWAP =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry sswap (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .u32 param2\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<7>;\n"
    "\t.reg .u64  %rd<11>;\n"
    "\t.reg .f32  %f<3>;\n"
    "\t.reg .pred %p<2>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.u32 %r1, [param2];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.lt.s32 %p1, %r6, %r1;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB2;\n"
    "$BB1:\n"
    "\tcvt.u64.u32 %rd4, %r6;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd1;\n"
    "\tld.global.f32 %f1, [%rd3];\n"
    "\tcvt.u64.u32 %rd6, %r6;\n"
    "\tmad.lo.u64 %rd5, %rd6, 4, %rd1;\n"
    "\tcvt.u64.u32 %rd8, %r6;\n"
    "\tmad.lo.u64 %rd7, %rd8, 4, %rd2;\n"
    "\tld.global.f32 %f2, [%rd7];\n"
    "\tst.global.f32 [%rd5], %f2;\n"
    "\tcvt.u64.u32 %rd10, %r6;\n"
    "\tmad.lo.u64 %rd9, %rd10, 4, %rd2;\n"
    "\tst.global.f32 [%rd9], %f1;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SROT =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry srot (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .f32 param2,\n"
    "\t.param .f32 param3,\n"
    "\t.param .u32 param4\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<7>;\n"
    "\t.reg .u64  %rd<11>;\n"
    "\t.reg .f32  %f<11>;\n"
    "\t.reg .pred %p<2>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.f32 %f1, [param2];\n"
    "\tld.param.f32 %f2, [param3];\n"
    "\tld.param.u32 %r1, [param4];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.lt.s32 %p1, %r6, %r1;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB2;\n"
    "$BB1:\n"
    "\tcvt.u64.u32 %rd4, %r6;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd1;\n"
    "\tld.global.f32 %f3, [%rd3];\n"
    "\tcvt.u64.u32 %rd6, %r6;\n"
    "\tmad.lo.u64 %rd5, %rd6, 4, %rd2;\n"
    "\tld.global.f32 %f4, [%rd5];\n"
    "\tcvt.u64.u32 %rd8, %r6;\n"
    "\tmad.lo.u64 %rd7, %rd8, 4, %rd1;\n"
    "\tmul.rn.f32 %f5, %f1, %f3;\n"
    "\tmul.rn.f32 %f6, %f2, %f4;\n"
    "\tadd.rn.f32 %f7, %f5, %f6;\n"
    "\tst.global.f32 [%rd7], %f7;\n"
    "\tcvt.u64.u32 %rd10, %r6;\n"
    "\tmad.lo.u64 %rd9, %rd10, 4, %rd2;\n"
    "\tmul.rn.f32 %f8, %f1, %f4;\n"
    "\tmul.rn.f32 %f9, %f2, %f3;\n"
    "\tsub.rn.f32 %f10, %f8, %f9;\n"
    "\tst.global.f32 [%rd9], %f10;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SDOT =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry sdot (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .u64 param2,\n"
    "\t.param .u32 param3\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<9>;\n"
    "\t.reg .u64  %rd<9>;\n"
    "\t.reg .f32  %f<6>;\n"
    "\t.reg .pred %p<3>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.u64 %rd3, [param2];\n"
    "\tld.param.u32 %r1, [param3];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.eq.u32 %p1, %r6, 0;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB5;\n"
    "$BB1:\n"
    "\tmov.u32 %r7, 0;\n"
    "\tmov.f32 %f1, 0f00000000;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\tsetp.lt.s32 %p2, %r7, %r1;\n"
    "\t@%p2 bra $BB3;\n"
    "\tbra $BB4;\n"
    "$BB3:\n"
    "\tcvt.u64.u32 %rd5, %r7;\n"
    "\tmad.lo.u64 %rd4, %rd5, 4, %rd1;\n"
    "\tld.global.f32 %f3, [%rd4];\n"
    "\tcvt.u64.u32 %rd7, %r7;\n"
    "\tmad.lo.u64 %rd6, %rd7, 4, %rd2;\n"
    "\tld.global.f32 %f4, [%rd6];\n"
    "\tmul.rn.f32 %f5, %f3, %f4;\n"
    "\tadd.rn.f32 %f2, %f1, %f5;\n"
    "\tadd.u32 %r8, %r7, 1;\n"
    "\tmov.u32 %r7, %r8;\n"
    "\tmov.f32 %f1, %f2;\n"
    "\tbra $BB2;\n"
    "$BB4:\n"
    "\tadd.u64 %rd8, %rd3, 0;\n"
    "\tst.global.f32 [%rd8], %f1;\n"
    "\tbra $BB5;\n"
    "$BB5:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SASUM =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry sasum (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .u32 param2\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<9>;\n"
    "\t.reg .u64  %rd<6>;\n"
    "\t.reg .f32  %f<5>;\n"
    "\t.reg .pred %p<3>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.u32 %r1, [param2];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.eq.u32 %p1, %r6, 0;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB5;\n"
    "$BB1:\n"
    "\tmov.u32 %r7, 0;\n"
    "\tmov.f32 %f1, 0f00000000;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\tsetp.lt.s32 %p2, %r7, %r1;\n"
    "\t@%p2 bra $BB3;\n"
    "\tbra $BB4;\n"
    "$BB3:\n"
    "\tcvt.u64.u32 %rd4, %r7;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd1;\n"
    "\tld.global.f32 %f3, [%rd3];\n"
    "\tabs.f32 %f4, %f3;\n"
    "\tadd.rn.f32 %f2, %f1, %f4;\n"
    "\tadd.u32 %r8, %r7, 1;\n"
    "\tmov.u32 %r7, %r8;\n"
    "\tmov.f32 %f1, %f2;\n"
    "\tbra $BB2;\n"
    "$BB4:\n"
    "\tadd.u64 %rd5, %rd2, 0;\n"
    "\tst.global.f32 [%rd5], %f1;\n"
    "\tbra $BB5;\n"
    "$BB5:\n"
    "\texit;\n"
    "}\n";

static const char *const P_SNRM2 =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry snrm2 (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .u32 param2\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<9>;\n"
    "\t.reg .u64  %rd<6>;\n"
    "\t.reg .f32  %f<6>;\n"
    "\t.reg .pred %p<3>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.u32 %r1, [param2];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.eq.u32 %p1, %r6, 0;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB5;\n"
    "$BB1:\n"
    "\tmov.u32 %r7, 0;\n"
    "\tmov.f32 %f1, 0f00000000;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\tsetp.lt.s32 %p2, %r7, %r1;\n"
    "\t@%p2 bra $BB3;\n"
    "\tbra $BB4;\n"
    "$BB3:\n"
    "\tcvt.u64.u32 %rd4, %r7;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd1;\n"
    "\tld.global.f32 %f3, [%rd3];\n"
    "\tmul.rn.f32 %f4, %f3, %f3;\n"
    "\tadd.rn.f32 %f2, %f1, %f4;\n"
    "\tadd.u32 %r8, %r7, 1;\n"
    "\tmov.u32 %r7, %r8;\n"
    "\tmov.f32 %f1, %f2;\n"
    "\tbra $BB2;\n"
    "$BB4:\n"
    "\tadd.u64 %rd5, %rd2, 0;\n"
    "\tsqrt.approx.f32 %f5, %f1;\n"
    "\tst.global.f32 [%rd5], %f5;\n"
    "\tbra $BB5;\n"
    "$BB5:\n"
    "\texit;\n"
    "}\n";

static const char *const P_ISAMAX =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    "\n"
    ".entry isamax (\n"
    "\t.param .u64 param0,\n"
    "\t.param .u64 param1,\n"
    "\t.param .u32 param2\n"
    ")\n"
    "{\n"
    "\t.reg .u32  %r<11>;\n"
    "\t.reg .u64  %rd<6>;\n"
    "\t.reg .f32  %f<5>;\n"
    "\t.reg .pred %p<4>;\n"
    "\n"
    "$BB0:\n"
    "\tld.param.u64 %rd1, [param0];\n"
    "\tld.param.u64 %rd2, [param1];\n"
    "\tld.param.u32 %r1, [param2];\n"
    "\tmov.u32 %r2, %ctaid.x;\n"
    "\tmov.u32 %r3, %ntid.x;\n"
    "\tmul.lo.u32 %r4, %r2, %r3;\n"
    "\tmov.u32 %r5, %tid.x;\n"
    "\tadd.u32 %r6, %r4, %r5;\n"
    "\tsetp.eq.u32 %p1, %r6, 0;\n"
    "\t@%p1 bra $BB1;\n"
    "\tbra $BB7;\n"
    "$BB1:\n"
    "\tmov.u32 %r9, 0;\n"
    "\tmov.f32 %f1, 0f00000000;\n"
    "\tmov.u32 %r7, 0;\n"
    "\tbra $BB2;\n"
    "$BB2:\n"
    "\tsetp.lt.s32 %p2, %r9, %r1;\n"
    "\t@%p2 bra $BB3;\n"
    "\tbra $BB6;\n"
    "$BB3:\n"
    "\tcvt.u64.u32 %rd4, %r9;\n"
    "\tmad.lo.u64 %rd3, %rd4, 4, %rd1;\n"
    "\tld.global.f32 %f3, [%rd3];\n"
    "\tabs.f32 %f4, %f3;\n"
    "\tsetp.gt.f32 %p3, %f4, %f1;\n"
    "\t@%p3 bra $BB4;\n"
    "\tmov.f32 %f2, %f1;\n"
    "\tmov.u32 %r8, %r7;\n"
    "\tbra $BB5;\n"
    "$BB4:\n"
    "\tmov.f32 %f2, %f4;\n"
    "\tmov.u32 %r8, %r9;\n"
    "\tbra $BB5;\n"
    "$BB5:\n"
    "\tadd.u32 %r10, %r9, 1;\n"
    "\tmov.u32 %r9, %r10;\n"
    "\tmov.f32 %f1, %f2;\n"
    "\tmov.u32 %r7, %r8;\n"
    "\tbra $BB2;\n"
    "$BB6:\n"
    "\tadd.u64 %rd5, %rd2, 0;\n"
    "\tst.global.u32 [%rd5], %r7;\n"
    "\tbra $BB7;\n"
    "$BB7:\n"
    "\texit;\n"
    "}\n";
static const char *const P_SGEMM =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry sgemm (\n"
    "	.param .u64 param0,\n"
    "	.param .u64 param1,\n"
    "	.param .u64 param2,\n"
    "	.param .f32 param3,\n"
    "	.param .f32 param4,\n"
    "	.param .u32 param5,\n"
    "	.param .u32 param6,\n"
    "	.param .u32 param7,\n"
    "	.param .u32 param8,\n"
    "	.param .u32 param9,\n"
    "	.param .u32 param10,\n"
    "	.param .u32 param11,\n"
    "	.param .u32 param12,\n"
    "	.param .u32 param13\n"
    ")\n"
    "{\n"
    "	.reg .u32  %r<26>;\n"
    "	.reg .u64  %rd<14>;\n"
    "	.reg .f32  %f<12>;\n"
    "	.reg .pred %p<5>;\n"
    "$BB0:\n"
    "	ld.param.u64 %rd1, [param0];\n"
    "	ld.param.u64 %rd2, [param1];\n"
    "	ld.param.u64 %rd3, [param2];\n"
    "	ld.param.f32 %f1, [param3];\n"
    "	ld.param.f32 %f2, [param4];\n"
    "	ld.param.u32 %r1, [param5];\n"
    "	ld.param.u32 %r2, [param6];\n"
    "	ld.param.u32 %r3, [param7];\n"
    "	ld.param.u32 %r4, [param8];\n"
    "	ld.param.u32 %r5, [param9];\n"
    "	ld.param.u32 %r6, [param10];\n"
    "	ld.param.u32 %r7, [param11];\n"
    "	ld.param.u32 %r8, [param12];\n"
    "	ld.param.u32 %r9, [param13];\n"
    "	mov.u32 %r10, %ctaid.x;\n"
    "	mov.u32 %r11, %ntid.x;\n"
    "	mul.lo.u32 %r12, %r10, %r11;\n"
    "	mov.u32 %r13, %tid.x;\n"
    "	add.u32 %r14, %r12, %r13;\n"
    "	mov.u32 %r15, %ctaid.y;\n"
    "	setp.lt.s32 %p1, %r14, %r1;\n"
    "	@%p1 bra $BB1;\n"
    "	bra $BB10;\n"
    "$BB1:\n"
    "	setp.lt.s32 %p2, %r15, %r2;\n"
    "	@%p2 bra $BB2;\n"
    "	bra $BB9;\n"
    "$BB2:\n"
    "	mov.u32 %r16, 0;\n"
    "	mov.f32 %f3, 0f00000000;\n"
    "	bra $BB3;\n"
    "$BB3:\n"
    "	setp.lt.s32 %p3, %r16, %r3;\n"
    "	@%p3 bra $BB4;\n"
    "	bra $BB5;\n"
    "$BB4:\n"
    "	mul.lo.u32 %r18, %r14, %r4;\n"
    "	mul.lo.u32 %r19, %r16, %r5;\n"
    "	add.u32 %r20, %r18, %r19;\n"
    "	cvt.u64.u32 %rd5, %r20;\n"
    "	mad.lo.u64 %rd4, %rd5, 4, %rd1;\n"
    "	ld.global.f32 %f5, [%rd4];\n"
    "	mul.lo.u32 %r21, %r16, %r6;\n"
    "	mul.lo.u32 %r22, %r15, %r7;\n"
    "	add.u32 %r23, %r21, %r22;\n"
    "	cvt.u64.u32 %rd7, %r23;\n"
    "	mad.lo.u64 %rd6, %rd7, 4, %rd2;\n"
    "	ld.global.f32 %f6, [%rd6];\n"
    "	mul.rn.f32 %f7, %f5, %f6;\n"
    "	add.rn.f32 %f4, %f3, %f7;\n"
    "	add.u32 %r17, %r16, 1;\n"
    "	mov.u32 %r16, %r17;\n"
    "	mov.f32 %f3, %f4;\n"
    "	bra $BB3;\n"
    "$BB5:\n"
    "	mul.lo.u32 %r24, %r15, %r8;\n"
    "	add.u32 %r25, %r14, %r24;\n"
    "	mul.rn.f32 %f8, %f1, %f3;\n"
    "	setp.eq.u32 %p4, %r9, 1;\n"
    "	@%p4 bra $BB6;\n"
    "	bra $BB7;\n"
    "$BB6:\n"
    "	cvt.u64.u32 %rd9, %r25;\n"
    "	mad.lo.u64 %rd8, %rd9, 4, %rd3;\n"
    "	st.global.f32 [%rd8], %f8;\n"
    "	bra $BB8;\n"
    "$BB7:\n"
    "	cvt.u64.u32 %rd11, %r25;\n"
    "	mad.lo.u64 %rd10, %rd11, 4, %rd3;\n"
    "	cvt.u64.u32 %rd13, %r25;\n"
    "	mad.lo.u64 %rd12, %rd13, 4, %rd3;\n"
    "	ld.global.f32 %f9, [%rd12];\n"
    "	mul.rn.f32 %f10, %f2, %f9;\n"
    "	add.rn.f32 %f11, %f8, %f10;\n"
    "	st.global.f32 [%rd10], %f11;\n"
    "	bra $BB8;\n"
    "$BB8:\n"
    "	bra $BB9;\n"
    "$BB9:\n"
    "	bra $BB10;\n"
    "$BB10:\n"
    "	exit;\n"
    "}\n";

static const char *const P_HG0 =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry hgemm (\n"
    "	.param .u64 param0,\n"
    "	.param .u64 param1,\n"
    "	.param .u64 param2,\n"
    "	.param .u64 param3,\n"
    "	.param .f32 param4,\n"
    "	.param .f32 param5,\n"
    "	.param .u32 param6,\n"
    "	.param .u32 param7,\n"
    "	.param .u32 param8,\n"
    "	.param .u32 param9,\n"
    "	.param .u32 param10,\n"
    "	.param .u32 param11,\n"
    "	.param .u32 param12,\n"
    "	.param .u32 param13,\n"
    "	.param .u32 param14,\n"
    "	.param .u32 param15,\n"
    "	.param .u32 param16,\n"
    "	.param .u32 param17,\n"
    "	.param .u32 param18,\n"
    "	.param .u32 param19\n"
    ")\n"
    "{\n"
    "	.reg .b32  %r<281>;\n"
    "	.reg .u64  %rd<19>;\n"
    "	.reg .f32  %f<209>;\n"
    "	.reg .pred %p<23>;\n"
    "$L0_0:\n"
    "	ld.param.u64 %rd1, [param0];\n"
    "	ld.param.u64 %rd2, [param1];\n"
    "	ld.param.u64 %rd3, [param2];\n"
    "	ld.param.u64 %rd4, [param3];\n"
    "	ld.param.f32 %f1, [param4];\n"
    "	ld.param.f32 %f2, [param5];\n"
    "	ld.param.u32 %r1, [param6];\n"
    "	ld.param.u32 %r2, [param7];\n"
    "	ld.param.u32 %r3, [param8];\n"
    "	ld.param.u32 %r4, [param9];\n"
    "	ld.param.u32 %r5, [param10];\n"
    "	ld.param.u32 %r6, [param11];\n"
    "	ld.param.u32 %r7, [param12];\n"
    "	ld.param.u32 %r8, [param13];\n"
    "	ld.param.u32 %r9, [param14];\n"
    "	ld.param.u32 %r10, [param15];\n"
    "	ld.param.u32 %r11, [param16];\n"
    "	ld.param.u32 %r12, [param17];\n"
    "	ld.param.u32 %r13, [param18];\n"
    "	ld.param.u32 %r14, [param19];\n"
    "	mov.u32 %r15, %ctaid.x;\n"
    "	mov.u32 %r16, %ntid.x;\n"
    "	mul.lo.u32 %r17, %r15, %r16;\n"
    "	mov.u32 %r18, %tid.x;\n"
    "	add.u32 %r19, %r17, %r18;\n"
    "	mov.u32 %r20, %ctaid.y;\n"
    "	setp.lt.s32 %p1, %r19, %r1;\n"
    "	@%p1 bra $L0_1;\n"
    "	bra $L0_54;\n"
    "$L0_1:\n"
    "	setp.lt.s32 %p2, %r20, %r2;\n"
    "	@%p2 bra $L0_2;\n"
    "	bra $L0_53;\n"
    "$L0_2:\n"
    "	mov.u32 %r21, 0;\n"
    "	mov.f32 %f3, 0f00000000;\n"
    "	bra $L0_3;\n"
    "$L0_3:\n"
    "	setp.lt.s32 %p3, %r21, %r3;\n"
    "	@%p3 bra $L0_4;\n"
    "	bra $L0_5;\n"
    "$L0_4:\n"
    "	mul.lo.u32 %r23, %r19, %r4;\n"
    "	add.u32 %r24, %r12, %r23;\n"
    "	mul.lo.u32 %r25, %r21, %r5;\n"
    "	add.u32 %r26, %r24, %r25;\n"
    "	mul.lo.u32 %r27, %r21, %r6;\n"
    "	add.u32 %r28, %r13, %r27;\n"
    "	mul.lo.u32 %r29, %r20, %r7;\n"
    "	add.u32 %r30, %r28, %r29;\n"
    "	shr.s32 %r31, %r26, 1;\n"
    "	cvt.s64.s32 %rd6, %r31;\n"
    "	mad.lo.u64 %rd5, %rd6, 4, %rd1;\n"
    "	ld.global.u32 %r32, [%rd5];\n"
    "	and.b32 %r33, %r26, 1;\n"
    "	mul.lo.u32 %r34, %r33, 16;\n"
    "	shr.u32 %r35, %r32, %r34;\n"
    "	and.b32 %r36, %r35, 65535;\n"
    "	shr.s32 %r37, %r30, 1;\n"
    "	cvt.s64.s32 %rd8, %r37;\n"
    "	mad.lo.u64 %rd7, %rd8, 4, %rd2;\n"
    "	ld.global.u32 %r38, [%rd7];\n"
    "	and.b32 %r39, %r30, 1;\n"
    "	mul.lo.u32 %r40, %r39, 16;\n"
    "	shr.u32 %r41, %r38, %r40;\n"
    "	and.b32 %r42, %r41, 65535;\n"
    "	sub.u32 %r43, 15, %r10;\n"
    "	shl.b32 %r44, 1, %r10;\n"
    "	sub.u32 %r45, %r44, 1;\n"
    "	shl.b32 %r46, 1, %r43;\n"
    "	sub.u32 %r47, %r46, 1;\n"
    "	shr.u32 %r48, %r36, %r43;\n"
    "	and.b32 %r49, %r48, %r45;\n"
    "	and.b32 %r50, %r36, %r47;\n"
    "	add.u32 %r51, %r49, %r45;\n"
    "	shr.u32 %r52, %r51, %r10;\n"
    "	shl.b32 %r53, %r52, %r43;\n"
    "	add.u32 %r54, %r50, %r53;\n"
    "	sub.u32 %r55, 1, %r52;\n"
    "	add.u32 %r56, %r49, %r55;\n"
    "	sub.u32 %r57, %r10, 1;\n"
    "	shl.b32 %r58, 1, %r57;\n"
    "	sub.u32 %r59, %r58, 1;\n"
    "	shr.u32 %r60, %r36, 15;\n"
    "	and.b32 %r61, %r60, 1;\n"
    "	cvt.rn.f32.s32 %f5, %r61;\n"
    "	mul.rn.f32 %f6, %f5, 0f40000000;\n"
    "	sub.rn.f32 %f7, 0f3F800000, %f6;\n"
    "	add.u32 %r62, %r49, 1;\n"
    "	shr.u32 %r63, %r62, %r10;\n"
    "	add.u32 %r64, %r50, %r47;\n"
    "	shr.u32 %r65, %r64, %r43;\n"
    "	mul.lo.u32 %r66, %r63, %r65;\n"
    "	cvt.rn.f32.s32 %f8, %r66;\n"
    "	mul.rn.f32 %f9, %f8, 0f7F7FFFFF;\n"
    "	cvt.rn.f32.s32 %f10, %r54;\n"
    "	shl.b32 %r67, 1, %r43;\n"
    "	cvt.rn.f32.s32 %f11, %r67;\n"
    "	div.rn.f32 %f12, %f10, %f11;\n"
    "	sub.u32 %r68, %r56, %r59;\n"
    "	add.u32 %r69, %r68, 126;\n"
    "	shr.u32 %r70, %r69, 6;\n";

static const char *const P_HG1 =
    "	shr.u32 %r71, %r69, 4;\n"
    "	and.b32 %r72, %r71, 3;\n"
    "	shr.u32 %r73, %r69, 2;\n"
    "	and.b32 %r74, %r73, 3;\n"
    "	and.b32 %r75, %r69, 3;\n"
    "	shl.b32 %r76, 1, %r70;\n"
    "	cvt.rn.f32.s32 %f13, %r76;\n"
    "	mul.rn.f32 %f14, %f13, 0f3E800000;\n"
    "	mul.rn.f32 %f15, %f14, %f14;\n"
    "	mul.rn.f32 %f16, %f14, %f14;\n"
    "	mul.rn.f32 %f17, %f15, %f16;\n"
    "	shl.b32 %r77, 1, %r72;\n"
    "	cvt.rn.f32.s32 %f18, %r77;\n"
    "	mul.rn.f32 %f19, %f17, %f18;\n"
    "	mul.rn.f32 %f20, %f19, %f19;\n"
    "	mul.rn.f32 %f21, %f19, %f19;\n"
    "	mul.rn.f32 %f22, %f20, %f21;\n"
    "	shl.b32 %r78, 1, %r74;\n"
    "	cvt.rn.f32.s32 %f23, %r78;\n"
    "	mul.rn.f32 %f24, %f22, %f23;\n"
    "	mul.rn.f32 %f25, %f24, %f24;\n"
    "	mul.rn.f32 %f26, %f25, 0f40000000;\n"
    "	mul.rn.f32 %f27, %f26, %f26;\n"
    "	shl.b32 %r79, 1, %r75;\n"
    "	cvt.rn.f32.s32 %f28, %r79;\n"
    "	mul.rn.f32 %f29, %f27, %f28;\n"
    "	mul.rn.f32 %f30, %f12, %f29;\n"
    "	cvt.rn.f32.s32 %f31, %r63;\n"
    "	mul.rn.f32 %f32, %f31, 0f7F7FFFFF;\n"
    "	add.rn.f32 %f33, 0f3F800000, %f32;\n"
    "	mul.rn.f32 %f34, %f30, %f33;\n"
    "	mul.rn.f32 %f35, %f9, %f9;\n"
    "	sub.rn.f32 %f36, %f34, %f35;\n"
    "	mul.rn.f32 %f37, %f36, %f7;\n"
    "	sub.u32 %r80, 15, %r10;\n"
    "	shl.b32 %r81, 1, %r10;\n"
    "	sub.u32 %r82, %r81, 1;\n"
    "	shl.b32 %r83, 1, %r80;\n"
    "	sub.u32 %r84, %r83, 1;\n"
    "	shr.u32 %r85, %r42, %r80;\n"
    "	and.b32 %r86, %r85, %r82;\n"
    "	and.b32 %r87, %r42, %r84;\n"
    "	add.u32 %r88, %r86, %r82;\n"
    "	shr.u32 %r89, %r88, %r10;\n"
    "	shl.b32 %r90, %r89, %r80;\n"
    "	add.u32 %r91, %r87, %r90;\n"
    "	sub.u32 %r92, 1, %r89;\n"
    "	add.u32 %r93, %r86, %r92;\n"
    "	sub.u32 %r94, %r10, 1;\n"
    "	shl.b32 %r95, 1, %r94;\n"
    "	sub.u32 %r96, %r95, 1;\n"
    "	shr.u32 %r97, %r42, 15;\n"
    "	and.b32 %r98, %r97, 1;\n"
    "	cvt.rn.f32.s32 %f38, %r98;\n"
    "	mul.rn.f32 %f39, %f38, 0f40000000;\n"
    "	sub.rn.f32 %f40, 0f3F800000, %f39;\n"
    "	add.u32 %r99, %r86, 1;\n"
    "	shr.u32 %r100, %r99, %r10;\n"
    "	add.u32 %r101, %r87, %r84;\n"
    "	shr.u32 %r102, %r101, %r80;\n"
    "	mul.lo.u32 %r103, %r100, %r102;\n"
    "	cvt.rn.f32.s32 %f41, %r103;\n"
    "	mul.rn.f32 %f42, %f41, 0f7F7FFFFF;\n"
    "	cvt.rn.f32.s32 %f43, %r91;\n"
    "	shl.b32 %r104, 1, %r80;\n"
    "	cvt.rn.f32.s32 %f44, %r104;\n"
    "	div.rn.f32 %f45, %f43, %f44;\n"
    "	sub.u32 %r105, %r93, %r96;\n"
    "	add.u32 %r106, %r105, 126;\n"
    "	shr.u32 %r107, %r106, 6;\n"
    "	shr.u32 %r108, %r106, 4;\n"
    "	and.b32 %r109, %r108, 3;\n"
    "	shr.u32 %r110, %r106, 2;\n"
    "	and.b32 %r111, %r110, 3;\n"
    "	and.b32 %r112, %r106, 3;\n"
    "	shl.b32 %r113, 1, %r107;\n"
    "	cvt.rn.f32.s32 %f46, %r113;\n"
    "	mul.rn.f32 %f47, %f46, 0f3E800000;\n"
    "	mul.rn.f32 %f48, %f47, %f47;\n"
    "	mul.rn.f32 %f49, %f47, %f47;\n"
    "	mul.rn.f32 %f50, %f48, %f49;\n"
    "	shl.b32 %r114, 1, %r109;\n"
    "	cvt.rn.f32.s32 %f51, %r114;\n"
    "	mul.rn.f32 %f52, %f50, %f51;\n"
    "	mul.rn.f32 %f53, %f52, %f52;\n"
    "	mul.rn.f32 %f54, %f52, %f52;\n"
    "	mul.rn.f32 %f55, %f53, %f54;\n"
    "	shl.b32 %r115, 1, %r111;\n"
    "	cvt.rn.f32.s32 %f56, %r115;\n"
    "	mul.rn.f32 %f57, %f55, %f56;\n"
    "	mul.rn.f32 %f58, %f57, %f57;\n"
    "	mul.rn.f32 %f59, %f58, 0f40000000;\n"
    "	mul.rn.f32 %f60, %f59, %f59;\n"
    "	shl.b32 %r116, 1, %r112;\n"
    "	cvt.rn.f32.s32 %f61, %r116;\n"
    "	mul.rn.f32 %f62, %f60, %f61;\n"
    "	mul.rn.f32 %f63, %f45, %f62;\n"
    "	cvt.rn.f32.s32 %f64, %r100;\n"
    "	mul.rn.f32 %f65, %f64, 0f7F7FFFFF;\n"
    "	add.rn.f32 %f66, 0f3F800000, %f65;\n"
    "	mul.rn.f32 %f67, %f63, %f66;\n"
    "	mul.rn.f32 %f68, %f42, %f42;\n"
    "	sub.rn.f32 %f69, %f67, %f68;\n"
    "	mul.rn.f32 %f70, %f69, %f40;\n"
    "	mul.rn.f32 %f71, %f37, %f70;\n"
    "	add.rn.f32 %f4, %f3, %f71;\n"
    "	add.u32 %r22, %r21, 1;\n"
    "	mov.u32 %r21, %r22;\n"
    "	mov.f32 %f3, %f4;\n"
    "	bra $L0_3;\n"
    "$L0_5:\n"
    "	add.u32 %r117, %r14, %r19;\n"
    "	mul.lo.u32 %r118, %r20, %r8;\n"
    "	add.u32 %r119, %r117, %r118;\n"
    "	mul.rn.f32 %f72, %f1, %f3;\n"
    "	setp.eq.u32 %p4, %r9, 0;\n"
    "	@%p4 bra $L0_6;\n";

static const char *const P_HG2 =
    "	mov.f32 %f112, %f72;\n"
    "	bra $L0_10;\n"
    "$L0_6:\n"
    "	setp.eq.u32 %p5, %r11, 1;\n"
    "	@%p5 bra $L0_7;\n"
    "	bra $L0_8;\n"
    "$L0_7:\n"
    "	shr.s32 %r120, %r119, 1;\n"
    "	cvt.s64.s32 %rd10, %r120;\n"
    "	mad.lo.u64 %rd9, %rd10, 4, %rd3;\n"
    "	ld.global.u32 %r121, [%rd9];\n"
    "	and.b32 %r122, %r119, 1;\n"
    "	mul.lo.u32 %r123, %r122, 16;\n"
    "	shr.u32 %r124, %r121, %r123;\n"
    "	and.b32 %r125, %r124, 65535;\n"
    "	sub.u32 %r126, 15, %r10;\n"
    "	shl.b32 %r127, 1, %r10;\n"
    "	sub.u32 %r128, %r127, 1;\n"
    "	shl.b32 %r129, 1, %r126;\n"
    "	sub.u32 %r130, %r129, 1;\n"
    "	shr.u32 %r131, %r125, %r126;\n"
    "	and.b32 %r132, %r131, %r128;\n"
    "	and.b32 %r133, %r125, %r130;\n"
    "	add.u32 %r134, %r132, %r128;\n"
    "	shr.u32 %r135, %r134, %r10;\n"
    "	shl.b32 %r136, %r135, %r126;\n"
    "	add.u32 %r137, %r133, %r136;\n"
    "	sub.u32 %r138, 1, %r135;\n"
    "	add.u32 %r139, %r132, %r138;\n"
    "	sub.u32 %r140, %r10, 1;\n"
    "	shl.b32 %r141, 1, %r140;\n"
    "	sub.u32 %r142, %r141, 1;\n"
    "	shr.u32 %r143, %r125, 15;\n"
    "	and.b32 %r144, %r143, 1;\n"
    "	cvt.rn.f32.s32 %f73, %r144;\n"
    "	mul.rn.f32 %f74, %f73, 0f40000000;\n"
    "	sub.rn.f32 %f75, 0f3F800000, %f74;\n"
    "	add.u32 %r145, %r132, 1;\n"
    "	shr.u32 %r146, %r145, %r10;\n"
    "	add.u32 %r147, %r133, %r130;\n"
    "	shr.u32 %r148, %r147, %r126;\n"
    "	mul.lo.u32 %r149, %r146, %r148;\n"
    "	cvt.rn.f32.s32 %f76, %r149;\n"
    "	mul.rn.f32 %f77, %f76, 0f7F7FFFFF;\n"
    "	cvt.rn.f32.s32 %f78, %r137;\n"
    "	shl.b32 %r150, 1, %r126;\n"
    "	cvt.rn.f32.s32 %f79, %r150;\n"
    "	div.rn.f32 %f80, %f78, %f79;\n"
    "	sub.u32 %r151, %r139, %r142;\n"
    "	add.u32 %r152, %r151, 126;\n"
    "	shr.u32 %r153, %r152, 6;\n"
    "	shr.u32 %r154, %r152, 4;\n"
    "	and.b32 %r155, %r154, 3;\n"
    "	shr.u32 %r156, %r152, 2;\n"
    "	and.b32 %r157, %r156, 3;\n"
    "	and.b32 %r158, %r152, 3;\n"
    "	shl.b32 %r159, 1, %r153;\n"
    "	cvt.rn.f32.s32 %f81, %r159;\n"
    "	mul.rn.f32 %f82, %f81, 0f3E800000;\n"
    "	mul.rn.f32 %f83, %f82, %f82;\n"
    "	mul.rn.f32 %f84, %f82, %f82;\n"
    "	mul.rn.f32 %f85, %f83, %f84;\n"
    "	shl.b32 %r160, 1, %r155;\n"
    "	cvt.rn.f32.s32 %f86, %r160;\n"
    "	mul.rn.f32 %f87, %f85, %f86;\n"
    "	mul.rn.f32 %f88, %f87, %f87;\n"
    "	mul.rn.f32 %f89, %f87, %f87;\n"
    "	mul.rn.f32 %f90, %f88, %f89;\n"
    "	shl.b32 %r161, 1, %r157;\n"
    "	cvt.rn.f32.s32 %f91, %r161;\n"
    "	mul.rn.f32 %f92, %f90, %f91;\n"
    "	mul.rn.f32 %f93, %f92, %f92;\n"
    "	mul.rn.f32 %f94, %f93, 0f40000000;\n"
    "	mul.rn.f32 %f95, %f94, %f94;\n"
    "	shl.b32 %r162, 1, %r158;\n"
    "	cvt.rn.f32.s32 %f96, %r162;\n"
    "	mul.rn.f32 %f97, %f95, %f96;\n"
    "	mul.rn.f32 %f98, %f80, %f97;\n"
    "	cvt.rn.f32.s32 %f99, %r146;\n"
    "	mul.rn.f32 %f100, %f99, 0f7F7FFFFF;\n"
    "	add.rn.f32 %f101, 0f3F800000, %f100;\n"
    "	mul.rn.f32 %f102, %f98, %f101;\n"
    "	mul.rn.f32 %f103, %f77, %f77;\n"
    "	sub.rn.f32 %f104, %f102, %f103;\n"
    "	mul.rn.f32 %f105, %f104, %f75;\n"
    "	mul.rn.f32 %f106, %f2, %f105;\n"
    "	add.rn.f32 %f107, %f72, %f106;\n"
    "	mov.f32 %f111, %f107;\n"
    "	bra $L0_9;\n"
    "$L0_8:\n"
    "	cvt.s64.s32 %rd12, %r119;\n"
    "	mad.lo.u64 %rd11, %rd12, 4, %rd4;\n"
    "	ld.global.f32 %f108, [%rd11];\n"
    "	mul.rn.f32 %f109, %f2, %f108;\n"
    "	add.rn.f32 %f110, %f72, %f109;\n"
    "	mov.f32 %f111, %f110;\n"
    "	bra $L0_9;\n"
    "$L0_9:\n"
    "	mov.f32 %f112, %f111;\n"
    "	bra $L0_10;\n"
    "$L0_10:\n"
    "	setp.eq.u32 %p6, %r11, 1;\n"
    "	@%p6 bra $L0_11;\n"
    "	bra $L0_51;\n"
    "$L0_11:\n"
    "	sub.u32 %r163, %r10, 1;\n"
    "	shl.b32 %r164, 1, %r163;\n"
    "	sub.u32 %r165, %r164, 1;\n"
    "	sub.u32 %r166, 15, %r10;\n"
    "	shl.b32 %r167, 1, %r10;\n"
    "	sub.u32 %r168, %r167, 1;\n"
    "	sub.u32 %r169, 1, %r165;\n"
    "	abs.f32 %f113, %f112;\n"
    "	setp.lt.f32 %p7, %f112, 0f00000000;\n"
    "	@%p7 bra $L0_12;\n"
    "	mov.u32 %r170, 0;\n"
    "	bra $L0_13;\n"
    "$L0_12:\n"
    "	mov.u32 %r170, 32768;\n"
    "	bra $L0_13;\n"
    "$L0_13:\n"
    "	div.rn.f32 %f114, 0f3F800000, %f112;\n"
    "	setp.lt.f32 %p8, %f114, 0f00000000;\n"
    "	@%p8 bra $L0_14;\n";

static const char *const P_HG3 =
    "	mov.u32 %r171, %r170;\n"
    "	bra $L0_15;\n"
    "$L0_14:\n"
    "	mov.u32 %r171, 32768;\n"
    "	bra $L0_15;\n"
    "$L0_15:\n"
    "	setp.le.f32 %p9, %f112, %f112;\n"
    "	@%p9 bra $L0_16;\n"
    "	bra $L0_49;\n"
    "$L0_16:\n"
    "	add.u32 %r172, %r169, 126;\n"
    "	shr.u32 %r173, %r172, 6;\n"
    "	shr.u32 %r174, %r172, 4;\n"
    "	and.b32 %r175, %r174, 3;\n"
    "	shr.u32 %r176, %r172, 2;\n"
    "	and.b32 %r177, %r176, 3;\n"
    "	and.b32 %r178, %r172, 3;\n"
    "	shl.b32 %r179, 1, %r173;\n"
    "	cvt.rn.f32.s32 %f115, %r179;\n"
    "	mul.rn.f32 %f116, %f115, 0f3E800000;\n"
    "	mul.rn.f32 %f117, %f116, %f116;\n"
    "	mul.rn.f32 %f118, %f116, %f116;\n"
    "	mul.rn.f32 %f119, %f117, %f118;\n"
    "	shl.b32 %r180, 1, %r175;\n"
    "	cvt.rn.f32.s32 %f120, %r180;\n"
    "	mul.rn.f32 %f121, %f119, %f120;\n"
    "	mul.rn.f32 %f122, %f121, %f121;\n"
    "	mul.rn.f32 %f123, %f121, %f121;\n"
    "	mul.rn.f32 %f124, %f122, %f123;\n"
    "	shl.b32 %r181, 1, %r177;\n"
    "	cvt.rn.f32.s32 %f125, %r181;\n"
    "	mul.rn.f32 %f126, %f124, %f125;\n"
    "	mul.rn.f32 %f127, %f126, %f126;\n"
    "	mul.rn.f32 %f128, %f127, 0f40000000;\n"
    "	mul.rn.f32 %f129, %f128, %f128;\n"
    "	shl.b32 %r182, 1, %r178;\n"
    "	cvt.rn.f32.s32 %f130, %r182;\n"
    "	mul.rn.f32 %f131, %f129, %f130;\n"
    "	setp.lt.f32 %p10, %f113, %f131;\n"
    "	@%p10 bra $L0_17;\n"
    "	bra $L0_18;\n"
    "$L0_17:\n"
    "	sub.u32 %r183, %r169, %r166;\n"
    "	add.u32 %r184, %r183, 23;\n"
    "	add.u32 %r185, %r184, 126;\n"
    "	shr.u32 %r186, %r185, 6;\n"
    "	shr.u32 %r187, %r185, 4;\n"
    "	and.b32 %r188, %r187, 3;\n"
    "	shr.u32 %r189, %r185, 2;\n"
    "	and.b32 %r190, %r189, 3;\n"
    "	and.b32 %r191, %r185, 3;\n"
    "	shl.b32 %r192, 1, %r186;\n"
    "	cvt.rn.f32.s32 %f132, %r192;\n"
    "	mul.rn.f32 %f133, %f132, 0f3E800000;\n"
    "	mul.rn.f32 %f134, %f133, %f133;\n"
    "	mul.rn.f32 %f135, %f133, %f133;\n"
    "	mul.rn.f32 %f136, %f134, %f135;\n"
    "	shl.b32 %r193, 1, %r188;\n"
    "	cvt.rn.f32.s32 %f137, %r193;\n"
    "	mul.rn.f32 %f138, %f136, %f137;\n"
    "	mul.rn.f32 %f139, %f138, %f138;\n"
    "	mul.rn.f32 %f140, %f138, %f138;\n"
    "	mul.rn.f32 %f141, %f139, %f140;\n"
    "	shl.b32 %r194, 1, %r190;\n"
    "	cvt.rn.f32.s32 %f142, %r194;\n"
    "	mul.rn.f32 %f143, %f141, %f142;\n"
    "	mul.rn.f32 %f144, %f143, %f143;\n"
    "	mul.rn.f32 %f145, %f144, 0f40000000;\n"
    "	mul.rn.f32 %f146, %f145, %f145;\n"
    "	shl.b32 %r195, 1, %r191;\n"
    "	cvt.rn.f32.s32 %f147, %r195;\n"
    "	mul.rn.f32 %f148, %f146, %f147;\n"
    "	add.rn.f32 %f149, %f113, %f148;\n"
    "	sub.rn.f32 %f150, %f149, %f148;\n"
    "	sub.u32 %r196, %r166, %r169;\n"
    "	shr.s32 %r197, %r196, 1;\n"
    "	sub.u32 %r198, %r166, %r169;\n"
    "	sub.u32 %r199, %r198, %r197;\n"
    "	add.u32 %r200, %r197, 126;\n"
    "	shr.u32 %r201, %r200, 6;\n"
    "	shr.u32 %r202, %r200, 4;\n"
    "	and.b32 %r203, %r202, 3;\n"
    "	shr.u32 %r204, %r200, 2;\n"
    "	and.b32 %r205, %r204, 3;\n"
    "	and.b32 %r206, %r200, 3;\n"
    "	shl.b32 %r207, 1, %r201;\n"
    "	cvt.rn.f32.s32 %f151, %r207;\n"
    "	mul.rn.f32 %f152, %f151, 0f3E800000;\n"
    "	mul.rn.f32 %f153, %f152, %f152;\n"
    "	mul.rn.f32 %f154, %f152, %f152;\n"
    "	mul.rn.f32 %f155, %f153, %f154;\n"
    "	shl.b32 %r208, 1, %r203;\n"
    "	cvt.rn.f32.s32 %f156, %r208;\n"
    "	mul.rn.f32 %f157, %f155, %f156;\n"
    "	mul.rn.f32 %f158, %f157, %f157;\n"
    "	mul.rn.f32 %f159, %f157, %f157;\n"
    "	mul.rn.f32 %f160, %f158, %f159;\n"
    "	shl.b32 %r209, 1, %r205;\n"
    "	cvt.rn.f32.s32 %f161, %r209;\n"
    "	mul.rn.f32 %f162, %f160, %f161;\n"
    "	mul.rn.f32 %f163, %f162, %f162;\n"
    "	mul.rn.f32 %f164, %f163, 0f40000000;\n"
    "	mul.rn.f32 %f165, %f164, %f164;\n"
    "	shl.b32 %r210, 1, %r206;\n"
    "	cvt.rn.f32.s32 %f166, %r210;\n"
    "	mul.rn.f32 %f167, %f165, %f166;\n"
    "	mul.rn.f32 %f168, %f150, %f167;\n"
    "	add.u32 %r211, %r199, 126;\n"
    "	shr.u32 %r212, %r211, 6;\n"
    "	shr.u32 %r213, %r211, 4;\n"
    "	and.b32 %r214, %r213, 3;\n"
    "	shr.u32 %r215, %r211, 2;\n"
    "	and.b32 %r216, %r215, 3;\n"
    "	and.b32 %r217, %r211, 3;\n"
    "	shl.b32 %r218, 1, %r212;\n";

static const char *const P_HG4 =
    "	cvt.rn.f32.s32 %f169, %r218;\n"
    "	mul.rn.f32 %f170, %f169, 0f3E800000;\n"
    "	mul.rn.f32 %f171, %f170, %f170;\n"
    "	mul.rn.f32 %f172, %f170, %f170;\n"
    "	mul.rn.f32 %f173, %f171, %f172;\n"
    "	shl.b32 %r219, 1, %r214;\n"
    "	cvt.rn.f32.s32 %f174, %r219;\n"
    "	mul.rn.f32 %f175, %f173, %f174;\n"
    "	mul.rn.f32 %f176, %f175, %f175;\n"
    "	mul.rn.f32 %f177, %f175, %f175;\n"
    "	mul.rn.f32 %f178, %f176, %f177;\n"
    "	shl.b32 %r220, 1, %r216;\n"
    "	cvt.rn.f32.s32 %f179, %r220;\n"
    "	mul.rn.f32 %f180, %f178, %f179;\n"
    "	mul.rn.f32 %f181, %f180, %f180;\n"
    "	mul.rn.f32 %f182, %f181, 0f40000000;\n"
    "	mul.rn.f32 %f183, %f182, %f182;\n"
    "	shl.b32 %r221, 1, %r217;\n"
    "	cvt.rn.f32.s32 %f184, %r221;\n"
    "	mul.rn.f32 %f185, %f183, %f184;\n"
    "	mul.rn.f32 %f186, %f168, %f185;\n"
    "	cvt.rzi.s32.f32 %r222, %f186;\n"
    "	mov.u32 %r265, %r222;\n"
    "	bra $L0_48;\n"
    "$L0_18:\n"
    "	mov.u32 %r225, 0;\n"
    "	mov.f32 %f187, 0f3F800000;\n"
    "	mov.u32 %r223, 0;\n"
    "	bra $L0_19;\n"
    "$L0_19:\n"
    "	setp.lt.s32 %p11, %r225, 16;\n"
    "	@%p11 bra $L0_20;\n"
    "	bra $L0_23;\n"
    "$L0_20:\n"
    "	mul.rn.f32 %f189, %f187, 0f47800000;\n"
    "	setp.ge.f32 %p12, %f113, %f189;\n"
    "	@%p12 bra $L0_21;\n"
    "	mov.f32 %f188, %f187;\n"
    "	mov.u32 %r224, %r223;\n"
    "	bra $L0_22;\n"
    "$L0_21:\n"
    "	mul.rn.f32 %f190, %f187, 0f47800000;\n"
    "	add.u32 %r227, %r223, 16;\n"
    "	mov.f32 %f188, %f190;\n"
    "	mov.u32 %r224, %r227;\n"
    "	bra $L0_22;\n"
    "$L0_22:\n"
    "	add.u32 %r226, %r225, 1;\n"
    "	mov.u32 %r225, %r226;\n"
    "	mov.f32 %f187, %f188;\n"
    "	mov.u32 %r223, %r224;\n"
    "	bra $L0_19;\n"
    "$L0_23:\n"
    "	mov.u32 %r230, 0;\n"
    "	mov.f32 %f191, %f187;\n"
    "	mov.u32 %r228, %r223;\n"
    "	bra $L0_24;\n"
    "$L0_24:\n"
    "	setp.lt.s32 %p13, %r230, 16;\n"
    "	@%p13 bra $L0_25;\n"
    "	bra $L0_30;\n"
    "$L0_25:\n"
    "	setp.lt.f32 %p14, %f113, %f191;\n"
    "	@%p14 bra $L0_26;\n"
    "	mov.f32 %f192, %f191;\n"
    "	mov.u32 %r229, %r228;\n"
    "	bra $L0_29;\n"
    "$L0_26:\n"
    "	sub.u32 %r232, %r228, 16;\n"
    "	setp.ge.s32 %p15, %r232, %r169;\n"
    "	@%p15 bra $L0_27;\n"
    "	mov.f32 %f194, %f191;\n"
    "	mov.u32 %r234, %r228;\n"
    "	bra $L0_28;\n"
    "$L0_27:\n"
    "	div.rn.f32 %f193, %f191, 0f47800000;\n"
    "	sub.u32 %r233, %r228, 16;\n"
    "	mov.f32 %f194, %f193;\n"
    "	mov.u32 %r234, %r233;\n"
    "	bra $L0_28;\n"
    "$L0_28:\n"
    "	mov.f32 %f192, %f194;\n"
    "	mov.u32 %r229, %r234;\n"
    "	bra $L0_29;\n"
    "$L0_29:\n"
    "	add.u32 %r231, %r230, 1;\n"
    "	mov.u32 %r230, %r231;\n"
    "	mov.f32 %f191, %f192;\n"
    "	mov.u32 %r228, %r229;\n"
    "	bra $L0_24;\n"
    "$L0_30:\n"
    "	mov.u32 %r237, 0;\n"
    "	mov.f32 %f195, %f191;\n"
    "	mov.u32 %r235, %r228;\n"
    "	bra $L0_31;\n"
    "$L0_31:\n"
    "	setp.lt.s32 %p16, %r237, 17;\n"
    "	@%p16 bra $L0_32;\n"
    "	bra $L0_37;\n"
    "$L0_32:\n"
    "	setp.lt.f32 %p17, %f113, %f195;\n"
    "	@%p17 bra $L0_33;\n"
    "	mov.f32 %f196, %f195;\n"
    "	mov.u32 %r236, %r235;\n"
    "	bra $L0_36;\n"
    "$L0_33:\n"
    "	sub.u32 %r239, %r235, 1;\n"
    "	setp.ge.s32 %p18, %r239, %r169;\n"
    "	@%p18 bra $L0_34;\n"
    "	mov.f32 %f198, %f195;\n"
    "	mov.u32 %r241, %r235;\n"
    "	bra $L0_35;\n"
    "$L0_34:\n"
    "	div.rn.f32 %f197, %f195, 0f40000000;\n"
    "	sub.u32 %r240, %r235, 1;\n"
    "	mov.f32 %f198, %f197;\n"
    "	mov.u32 %r241, %r240;\n"
    "	bra $L0_35;\n"
    "$L0_35:\n"
    "	mov.f32 %f196, %f198;\n"
    "	mov.u32 %r236, %r241;\n"
    "	bra $L0_36;\n"
    "$L0_36:\n"
    "	add.u32 %r238, %r237, 1;\n"
    "	mov.u32 %r237, %r238;\n"
    "	mov.f32 %f195, %f196;\n"
    "	mov.u32 %r235, %r236;\n"
    "	bra $L0_31;\n"
    "$L0_37:\n"
    "	mov.u32 %r244, 0;\n"
    "	mov.f32 %f199, %f195;\n"
    "	mov.u32 %r242, %r235;\n"
    "	bra $L0_38;\n"
    "$L0_38:\n"
    "	setp.lt.s32 %p19, %r244, 17;\n"
    "	@%p19 bra $L0_39;\n"
    "	bra $L0_42;\n"
    "$L0_39:\n"
    "	mul.rn.f32 %f201, %f199, 0f40000000;\n"
    "	setp.ge.f32 %p20, %f113, %f201;\n"
    "	@%p20 bra $L0_40;\n"
    "	mov.f32 %f200, %f199;\n"
    "	mov.u32 %r243, %r242;\n"
    "	bra $L0_41;\n"
    "$L0_40:\n"
    "	mul.rn.f32 %f202, %f199, 0f40000000;\n"
    "	add.u32 %r246, %r242, 1;\n"
    "	mov.f32 %f200, %f202;\n"
    "	mov.u32 %r243, %r246;\n";

static const char *const P_HG5 =
    "	bra $L0_41;\n"
    "$L0_41:\n"
    "	add.u32 %r245, %r244, 1;\n"
    "	mov.u32 %r244, %r245;\n"
    "	mov.f32 %f199, %f200;\n"
    "	mov.u32 %r242, %r243;\n"
    "	bra $L0_38;\n"
    "$L0_42:\n"
    "	sub.u32 %r247, 23, %r166;\n"
    "	shl.b32 %r248, 1, %r247;\n"
    "	cvt.rn.f32.s32 %f203, %r248;\n"
    "	div.rn.f32 %f204, %f113, %f199;\n"
    "	add.rn.f32 %f205, %f204, %f203;\n"
    "	sub.rn.f32 %f206, %f205, %f203;\n"
    "	shl.b32 %r249, 1, %r166;\n"
    "	cvt.rn.f32.s32 %f207, %r249;\n"
    "	mul.rn.f32 %f208, %f206, %f207;\n"
    "	cvt.rzi.s32.f32 %r250, %f208;\n"
    "	add.u32 %r251, %r166, 1;\n"
    "	shl.b32 %r252, 1, %r251;\n"
    "	setp.eq.u32 %p21, %r250, %r252;\n"
    "	@%p21 bra $L0_43;\n"
    "	mov.u32 %r256, %r250;\n"
    "	mov.u32 %r255, %r242;\n"
    "	bra $L0_44;\n"
    "$L0_43:\n"
    "	shl.b32 %r253, 1, %r166;\n"
    "	add.u32 %r254, %r242, 1;\n"
    "	mov.u32 %r256, %r253;\n"
    "	mov.u32 %r255, %r254;\n"
    "	bra $L0_44;\n"
    "$L0_44:\n"
    "	add.u32 %r257, %r255, %r165;\n"
    "	setp.ge.s32 %p22, %r257, %r168;\n"
    "	@%p22 bra $L0_45;\n"
    "	bra $L0_46;\n"
    "$L0_45:\n"
    "	shl.b32 %r258, %r168, %r166;\n"
    "	mov.u32 %r264, %r258;\n"
    "	bra $L0_47;\n"
    "$L0_46:\n"
    "	add.u32 %r259, %r255, %r165;\n"
    "	shl.b32 %r260, %r259, %r166;\n"
    "	shl.b32 %r261, 1, %r166;\n"
    "	sub.u32 %r262, %r256, %r261;\n"
    "	or.b32 %r263, %r260, %r262;\n"
    "	mov.u32 %r264, %r263;\n"
    "	bra $L0_47;\n"
    "$L0_47:\n"
    "	mov.u32 %r265, %r264;\n"
    "	bra $L0_48;\n"
    "$L0_48:\n"
    "	mov.u32 %r270, %r265;\n"
    "	bra $L0_50;\n"
    "$L0_49:\n"
    "	shl.b32 %r266, %r168, %r166;\n"
    "	sub.u32 %r267, %r166, 1;\n"
    "	shl.b32 %r268, 1, %r267;\n"
    "	or.b32 %r269, %r266, %r268;\n"
    "	mov.u32 %r270, %r269;\n"
    "	bra $L0_50;\n"
    "$L0_50:\n"
    "	and.b32 %r271, %r119, 1;\n"
    "	mul.lo.u32 %r272, %r271, 16;\n"
    "	shr.s32 %r273, %r119, 1;\n"
    "	cvt.s64.s32 %rd14, %r273;\n"
    "	mad.lo.u64 %rd13, %rd14, 4, %rd3;\n"
    "	shl.b32 %r274, 65535, %r272;\n"
    "	xor.b32 %r275, -1, %r274;\n"
    "	atom.global.and.b32 %r276, [%rd13], %r275;\n"
    "	shr.s32 %r277, %r119, 1;\n"
    "	cvt.s64.s32 %rd16, %r277;\n"
    "	mad.lo.u64 %rd15, %rd16, 4, %rd3;\n"
    "	or.b32 %r278, %r270, %r171;\n"
    "	shl.b32 %r279, %r278, %r272;\n"
    "	atom.global.or.b32 %r280, [%rd15], %r279;\n"
    "	bra $L0_52;\n"
    "$L0_51:\n"
    "	cvt.s64.s32 %rd18, %r119;\n"
    "	mad.lo.u64 %rd17, %rd18, 4, %rd4;\n"
    "	st.global.f32 [%rd17], %f112;\n"
    "	bra $L0_52;\n"
    "$L0_52:\n"
    "	bra $L0_53;\n"
    "$L0_53:\n"
    "	bra $L0_54;\n"
    "$L0_54:\n"
    "	exit;\n"
    "}\n";

static const char *const HCHK[] = {
    P_HG0, P_HG1, P_HG2, P_HG3, P_HG4, P_HG5, NULL
};

static const char *const P_STRSM =
    "\n"
    ".version 8.0\n"
    ".target sm_89\n"
    ".address_size 64\n"
    ".entry strsm (\n"
    "	.param .u64 param0,\n"
    "	.param .u64 param1,\n"
    "	.param .f32 param2,\n"
    "	.param .u32 param3,\n"
    "	.param .u32 param4,\n"
    "	.param .u32 param5,\n"
    "	.param .u32 param6,\n"
    "	.param .u32 param7,\n"
    "	.param .u32 param8,\n"
    "	.param .u32 param9,\n"
    "	.param .u32 param10,\n"
    "	.param .u32 param11,\n"
    "	.param .u32 param12,\n"
    "	.param .u32 param13\n"
    ")\n"
    "{\n"
    "	.reg .b32  %r<41>;\n"
    "	.reg .u64  %rd<13>;\n"
    "	.reg .f32  %f<12>;\n"
    "	.reg .pred %p<5>;\n"
    "$L0_0:\n"
    "	ld.param.u64 %rd1, [param0];\n"
    "	ld.param.u64 %rd2, [param1];\n"
    "	ld.param.f32 %f1, [param2];\n"
    "	ld.param.u32 %r1, [param3];\n"
    "	ld.param.u32 %r2, [param4];\n"
    "	ld.param.u32 %r3, [param5];\n"
    "	ld.param.u32 %r4, [param6];\n"
    "	ld.param.u32 %r5, [param7];\n"
    "	ld.param.u32 %r6, [param8];\n"
    "	ld.param.u32 %r7, [param9];\n"
    "	ld.param.u32 %r8, [param10];\n"
    "	ld.param.u32 %r9, [param11];\n"
    "	ld.param.u32 %r10, [param12];\n"
    "	ld.param.u32 %r11, [param13];\n"
    "	mov.u32 %r12, %ctaid.x;\n"
    "	mov.u32 %r13, %ntid.x;\n"
    "	mul.lo.u32 %r14, %r12, %r13;\n"
    "	mov.u32 %r15, %tid.x;\n"
    "	add.u32 %r16, %r14, %r15;\n"
    "	setp.lt.s32 %p1, %r16, %r1;\n"
    "	@%p1 bra $L0_1;\n"
    "	bra $L0_10;\n"
    "$L0_1:\n"
    "	mov.u32 %r17, 0;\n"
    "	bra $L0_2;\n"
    "$L0_2:\n"
    "	setp.lt.s32 %p2, %r17, %r2;\n"
    "	@%p2 bra $L0_3;\n"
    "	bra $L0_9;\n"
    "$L0_3:\n"
    "	mul.lo.u32 %r19, %r8, %r17;\n"
    "	add.u32 %r20, %r7, %r19;\n"
    "	mul.lo.u32 %r21, %r16, %r3;\n"
    "	add.u32 %r22, %r11, %r21;\n"
    "	mul.lo.u32 %r23, %r20, %r4;\n"
    "	add.u32 %r24, %r22, %r23;\n"
    "	cvt.s64.s32 %rd4, %r24;\n"
    "	mad.lo.u64 %rd3, %rd4, 4, %rd2;\n"
    "	ld.global.f32 %f2, [%rd3];\n"
    "	mul.rn.f32 %f3, %f1, %f2;\n"
    "	mov.u32 %r25, 0;\n"
    "	mov.f32 %f4, %f3;\n"
    "	bra $L0_4;\n"
    "$L0_4:\n"
    "	setp.lt.s32 %p3, %r25, %r17;\n"
    "	@%p3 bra $L0_5;\n"
    "	bra $L0_6;\n"
    "$L0_5:\n"
    "	mul.lo.u32 %r27, %r8, %r25;\n"
    "	add.u32 %r28, %r7, %r27;\n"
    "	mul.lo.u32 %r29, %r16, %r3;\n"
    "	add.u32 %r30, %r11, %r29;\n"
    "	mul.lo.u32 %r31, %r28, %r4;\n"
    "	add.u32 %r32, %r30, %r31;\n"
    "	cvt.s64.s32 %rd6, %r32;\n"
    "	mad.lo.u64 %rd5, %rd6, 4, %rd2;\n"
    "	ld.global.f32 %f6, [%rd5];\n"
    "	mul.lo.u32 %r33, %r28, %r5;\n"
    "	add.u32 %r34, %r10, %r33;\n"
    "	mul.lo.u32 %r35, %r20, %r6;\n"
    "	add.u32 %r36, %r34, %r35;\n"
    "	cvt.s64.s32 %rd8, %r36;\n"
    "	mad.lo.u64 %rd7, %rd8, 4, %rd1;\n"
    "	ld.global.f32 %f7, [%rd7];\n"
    "	mul.rn.f32 %f8, %f6, %f7;\n"
    "	sub.rn.f32 %f5, %f4, %f8;\n"
    "	add.u32 %r26, %r25, 1;\n"
    "	mov.u32 %r25, %r26;\n"
    "	mov.f32 %f4, %f5;\n"
    "	bra $L0_4;\n"
    "$L0_6:\n"
    "	setp.eq.u32 %p4, %r9, 0;\n"
    "	@%p4 bra $L0_7;\n"
    "	mov.f32 %f10, 0f3F800000;\n"
    "	bra $L0_8;\n"
    "$L0_7:\n"
    "	mul.lo.u32 %r37, %r20, %r5;\n"
    "	add.u32 %r38, %r10, %r37;\n"
    "	mul.lo.u32 %r39, %r20, %r6;\n"
    "	add.u32 %r40, %r38, %r39;\n"
    "	cvt.s64.s32 %rd10, %r40;\n"
    "	mad.lo.u64 %rd9, %rd10, 4, %rd1;\n"
    "	ld.global.f32 %f9, [%rd9];\n"
    "	mov.f32 %f10, %f9;\n"
    "	bra $L0_8;\n"
    "$L0_8:\n"
    "	cvt.s64.s32 %rd12, %r24;\n"
    "	mad.lo.u64 %rd11, %rd12, 4, %rd2;\n"
    "	div.rn.f32 %f11, %f4, %f10;\n"
    "	st.global.f32 [%rd11], %f11;\n"
    "	add.u32 %r18, %r17, 1;\n"
    "	mov.u32 %r17, %r18;\n"
    "	bra $L0_2;\n"
    "$L0_9:\n"
    "	bra $L0_10;\n"
    "$L0_10:\n"
    "	exit;\n"
    "}\n";

static const char *const PTX[CB_NRT] = {
    P_SAXPY, P_SSCAL, P_SCOPY, P_SSWAP, P_SROT,
    P_SDOT, P_SASUM, P_SNRM2, P_ISAMAX, P_SGEMM, NULL, P_STRSM
};

static const char *const KNM[CB_NRT] = {
    "saxpy", "sscal", "scopy", "sswap", "srot",
    "sdot", "sasum", "snrm2", "isamax", "sgemm", "hgemm", "strsm"
};

/* ---- State ---- */

typedef struct {
    void               *strm;
    void               *wksp;
    size_t              wsz;
    cublasMath_t        math;
    cublasPointerMode_t pm;
    uint8_t             used;
} lt_cbh_t;

static char     HBUF[32768];
static lt_cbh_t HND[LT_MAX_CBH];
static uint32_t NSUB[CB_NRT];
static uint32_t NTOT;
static uint32_t NREJ;

static union { float f; int32_t i; uint64_t a[2]; } SCR;

/* ---- Refusing ---- */

void
lt_cbrj(uint32_t id)
{
    assert(id < lt_en());
    assert(lt_enm(id) != NULL);

    if (NREJ != UINT32_MAX) NREJ++;
    lt_erj0(id);
    (void)LT_W1(LT_W_NOSUBST, LT_EHOLE, lt_enm(id));
    LT_OBS(LT_O_BLREJ, id, 0u, 0u);
}

static cublasStatus_t rej(uint32_t id, uint16_t why)
{
    assert(id < lt_en());
    assert(why != 0u);

    if (NREJ != UINT32_MAX) NREJ++;
    (void)LT_W1(why, LT_EHOLE, lt_enm(id));
    LT_OBS(LT_O_BLREJ, id, 0u, 0u);
    return CUBLAS_STATUS_NOT_SUPPORTED;
}

/* ---- Handles ---- */

static lt_cbh_t *hof(cublasHandle_t h)
{
    assert(LT_MAX_CBH > 0u);
    assert(sizeof HND == LT_MAX_CBH * sizeof HND[0]);

    if (h == NULL) return NULL;
    for (uint32_t i = 0; i < LT_MAX_CBH; i++)
        if ((void *)&HND[i] == h && HND[i].used != 0u) return &HND[i];
    return NULL;
}

cublasStatus_t
cublasCreate_v2(cublasHandle_t *handle)
{
    void *ctx = NULL;

    lt_erec(LT_I_cublasCreate_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (handle == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (cuCtxGetCurrent(&ctx) == CUDA_ERROR_NOT_INITIALIZED &&
        cuInit(0u) != CUDA_SUCCESS)
        return CUBLAS_STATUS_NOT_INITIALIZED;

    for (uint32_t i = 0; i < LT_MAX_CBH; i++) {
        if (HND[i].used != 0u) continue;
        memset(&HND[i], 0, sizeof HND[i]);
        HND[i].math = CUBLAS_DEFAULT_MATH;
        HND[i].pm   = CUBLAS_POINTER_MODE_HOST;
        HND[i].used = 1u;
        *handle = &HND[i];
        return CUBLAS_STATUS_SUCCESS;
    }
    return CUBLAS_STATUS_ALLOC_FAILED;
}

cublasStatus_t
cublasDestroy_v2(cublasHandle_t handle)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasDestroy_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    p->used = 0u;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasSetStream_v2(cublasHandle_t handle, cudaStream_t sid)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasSetStream_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    p->strm = sid;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasGetStream_v2(cublasHandle_t handle, cudaStream_t *sid)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasGetStream_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL)   return CUBLAS_STATUS_NOT_INITIALIZED;
    if (sid == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    *sid = p->strm;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasSetWorkspace_v2(cublasHandle_t handle, void *wksp, size_t wsz)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasSetWorkspace_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    p->wksp = wksp;
    p->wsz  = wsz;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasSetMathMode(cublasHandle_t handle, cublasMath_t mode)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasSetMathMode);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    p->math = mode;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasGetMathMode(cublasHandle_t handle, cublasMath_t *mode)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasGetMathMode);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL)    return CUBLAS_STATUS_NOT_INITIALIZED;
    if (mode == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    *mode = p->math;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasGetVersion_v2(cublasHandle_t handle, int *version)
{
    lt_erec(LT_I_cublasGetVersion_v2);

    assert(LT_MAX_CBH > 0u);
    assert(LT_CU_VER > 0);

    (void)handle;
    if (version == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    *version = LT_CU_VER;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasGetProperty(libraryPropertyType type, int *value)
{
    lt_erec(LT_I_cublasGetProperty);

    assert(LT_CU_VER > 0);
    assert(CB_NRT == 12u);

    if (value == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (type == MAJOR_VERSION) { *value = LT_CU_VER / 1000; return CUBLAS_STATUS_SUCCESS; }
    if (type == MINOR_VERSION) { *value = (LT_CU_VER / 10) % 100; return CUBLAS_STATUS_SUCCESS; }
    if (type == PATCH_LEVEL)   { *value = LT_CU_VER % 10; return CUBLAS_STATUS_SUCCESS; }
    return CUBLAS_STATUS_INVALID_VALUE;
}

cublasStatus_t
cublasSetPointerMode_v2(cublasHandle_t handle, cublasPointerMode_t mode)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasSetPointerMode_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    p->pm = mode;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasGetPointerMode_v2(cublasHandle_t handle, cublasPointerMode_t *mode)
{
    lt_cbh_t *p = hof(handle);

    lt_erec(LT_I_cublasGetPointerMode_v2);

    assert(LT_MAX_CBH > 0u);
    assert(CB_NRT == 12u);

    if (p == NULL)    return CUBLAS_STATUS_NOT_INITIALIZED;
    if (mode == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    *mode = p->pm;
    return CUBLAS_STATUS_SUCCESS;
}

/* ---- Driving one kernel ---- */

static void gcnt(uint32_t rt, uint64_t sz)
{
    assert(rt < CB_NRT);
    assert(KNM[rt] != NULL);

    if (NSUB[rt] != UINT32_MAX) NSUB[rt]++;
    if (NTOT != UINT32_MAX) NTOT++;
    LT_OBS(LT_O_BLSUB, rt, sz, 0u);
}

static cublasStatus_t fire(uint32_t rt, int n, void **arg, uint32_t red)
{
    void    *mod = NULL, *fn = NULL;
    unsigned nb, nl;
    CUresult c;

    assert(rt < CB_NRT);
    assert(arg != NULL && n > 0);

    if (cuModuleLoadData(&mod, PTX[rt]) != CUDA_SUCCESS)
        return CUBLAS_STATUS_INTERNAL_ERROR;
    if (cuModuleGetFunction(&fn, mod, KNM[rt]) != CUDA_SUCCESS) {
        (void)cuModuleUnload(mod);
        return CUBLAS_STATUS_INTERNAL_ERROR;
    }
    nb = (red != 0u) ? 1u : ((unsigned)n + CB_LANE - 1u) / CB_LANE;
    nl = (red != 0u) ? 1u : CB_LANE;
    c  = cuLaunchKernel(fn, nb, 1u, 1u, nl, 1u, 1u, 0u, NULL, arg, NULL);
    if (c == CUDA_SUCCESS) c = cuCtxSynchronize();
    (void)cuModuleUnload(mod);
    if (c != CUDA_SUCCESS) return CUBLAS_STATUS_EXECUTION_FAILED;

    gcnt(rt, (uint64_t)(uint32_t)n);
    return CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t pre(cublasHandle_t h, uint32_t id, int ix, int iy,
                          lt_cbh_t **out)
{
    assert(out != NULL);
    assert(id < lt_en());

    *out = hof(h);
    if (*out == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    if (ix != 1 || iy != 1) return rej(id, LT_W_BADINCX);
    return CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t sclok(const lt_cbh_t *p, uint32_t id)
{
    assert(p != NULL);
    assert(id < lt_en());

    if (p->pm != CUBLAS_POINTER_MODE_HOST) return rej(id, LT_W_NOSUBST);
    return CUBLAS_STATUS_SUCCESS;
}

/* ---- Level 1, elementwise ---- */

cublasStatus_t
cublasSaxpy_v2(cublasHandle_t handle, int n, const float *alpha,
               const float *x, int incx, float *y, int incy)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, dy;
    void          *arg[4];
    float          a;
    int32_t        nn;

    lt_erec(LT_I_cublasSaxpy_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasSaxpy_v2, incx, incy, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = sclok(p, LT_I_cublasSaxpy_v2);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (alpha == NULL || x == NULL || y == NULL)
        return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) return CUBLAS_STATUS_SUCCESS;

    dx = (CUdeviceptr)(uintptr_t)x;
    dy = (CUdeviceptr)(uintptr_t)y;
    a  = *alpha;
    nn = n;
    arg[0] = &dx; arg[1] = &dy; arg[2] = &a; arg[3] = &nn;
    return fire(K_AXPY, n, arg, 0u);
}

cublasStatus_t
cublasSscal_v2(cublasHandle_t handle, int n, const float *alpha,
               float *x, int incx)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx;
    void          *arg[3];
    float          a;
    int32_t        nn;

    lt_erec(LT_I_cublasSscal_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasSscal_v2, incx, 1, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = sclok(p, LT_I_cublasSscal_v2);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (alpha == NULL || x == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) return CUBLAS_STATUS_SUCCESS;

    dx = (CUdeviceptr)(uintptr_t)x;
    a  = *alpha;
    nn = n;
    arg[0] = &dx; arg[1] = &a; arg[2] = &nn;
    return fire(K_SCAL, n, arg, 0u);
}

cublasStatus_t
cublasScopy_v2(cublasHandle_t handle, int n, const float *x, int incx,
               float *y, int incy)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, dy;
    void          *arg[3];
    int32_t        nn;

    lt_erec(LT_I_cublasScopy_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasScopy_v2, incx, incy, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (x == NULL || y == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) return CUBLAS_STATUS_SUCCESS;

    dx = (CUdeviceptr)(uintptr_t)x;
    dy = (CUdeviceptr)(uintptr_t)y;
    nn = n;
    arg[0] = &dx; arg[1] = &dy; arg[2] = &nn;
    return fire(K_COPY, n, arg, 0u);
}

cublasStatus_t
cublasSswap_v2(cublasHandle_t handle, int n, float *x, int incx,
               float *y, int incy)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, dy;
    void          *arg[3];
    int32_t        nn;

    lt_erec(LT_I_cublasSswap_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasSswap_v2, incx, incy, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (x == NULL || y == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) return CUBLAS_STATUS_SUCCESS;

    dx = (CUdeviceptr)(uintptr_t)x;
    dy = (CUdeviceptr)(uintptr_t)y;
    nn = n;
    arg[0] = &dx; arg[1] = &dy; arg[2] = &nn;
    return fire(K_SWAP, n, arg, 0u);
}

cublasStatus_t
cublasSrot_v2(cublasHandle_t handle, int n, float *x, int incx,
              float *y, int incy, const float *c, const float *s)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, dy;
    void          *arg[5];
    float          cc, ss;
    int32_t        nn;

    lt_erec(LT_I_cublasSrot_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasSrot_v2, incx, incy, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = sclok(p, LT_I_cublasSrot_v2);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (x == NULL || y == NULL || c == NULL || s == NULL)
        return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) return CUBLAS_STATUS_SUCCESS;

    dx = (CUdeviceptr)(uintptr_t)x;
    dy = (CUdeviceptr)(uintptr_t)y;
    cc = *c; ss = *s; nn = n;
    arg[0] = &dx; arg[1] = &dy; arg[2] = &cc; arg[3] = &ss; arg[4] = &nn;
    return fire(K_ROT, n, arg, 0u);
}

/* ---- Level 1, reductions ---- */

static cublasStatus_t back(float *out)
{
    CUdeviceptr ds = (CUdeviceptr)(uintptr_t)&SCR;

    assert(out != NULL);
    assert(sizeof SCR >= sizeof *out);

    if (cuMemcpyDtoH_v2(out, ds, sizeof *out) != CUDA_SUCCESS)
        return CUBLAS_STATUS_MAPPING_ERROR;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasSdot_v2(cublasHandle_t handle, int n, const float *x, int incx,
              const float *y, int incy, float *result)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, dy, ds;
    void          *arg[4];
    int32_t        nn;

    lt_erec(LT_I_cublasSdot_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasSdot_v2, incx, incy, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = sclok(p, LT_I_cublasSdot_v2);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (x == NULL || y == NULL || result == NULL)
        return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) { *result = 0.0f; return CUBLAS_STATUS_SUCCESS; }

    dx = (CUdeviceptr)(uintptr_t)x;
    dy = (CUdeviceptr)(uintptr_t)y;
    ds = (CUdeviceptr)(uintptr_t)&SCR;
    nn = n;
    arg[0] = &dx; arg[1] = &dy; arg[2] = &ds; arg[3] = &nn;
    r = fire(K_DOT, n, arg, 1u);
    return (r == CUBLAS_STATUS_SUCCESS) ? back(result) : r;
}

static cublasStatus_t red1(cublasHandle_t h, uint32_t id, uint32_t rt, int n,
                           const float *x, int incx, float *result)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, ds;
    void          *arg[3];
    int32_t        nn;

    assert(rt < CB_NRT);
    assert(id < lt_en());

    r = pre(h, id, incx, 1, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = sclok(p, id);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (x == NULL || result == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (n <= 0) { *result = 0.0f; return CUBLAS_STATUS_SUCCESS; }

    dx = (CUdeviceptr)(uintptr_t)x;
    ds = (CUdeviceptr)(uintptr_t)&SCR;
    nn = n;
    arg[0] = &dx; arg[1] = &ds; arg[2] = &nn;
    r = fire(rt, n, arg, 1u);
    return (r == CUBLAS_STATUS_SUCCESS) ? back(result) : r;
}

cublasStatus_t
cublasSasum_v2(cublasHandle_t handle, int n, const float *x, int incx,
               float *result)
{
    lt_erec(LT_I_cublasSasum_v2);

    assert(CB_NRT == 12u);
    assert(K_ASUM < CB_NRT);

    return red1(handle, LT_I_cublasSasum_v2, K_ASUM, n, x, incx, result);
}

cublasStatus_t
cublasSnrm2_v2(cublasHandle_t handle, int n, const float *x, int incx,
               float *result)
{
    lt_erec(LT_I_cublasSnrm2_v2);

    assert(CB_NRT == 12u);
    assert(K_NRM2 < CB_NRT);

    return red1(handle, LT_I_cublasSnrm2_v2, K_NRM2, n, x, incx, result);
}

cublasStatus_t
cublasIsamax_v2(cublasHandle_t handle, int n, const float *x, int incx,
                int *result)
{
    lt_cbh_t      *p;
    cublasStatus_t r;
    CUdeviceptr    dx, ds;
    void          *arg[3];
    int32_t        nn, k;

    lt_erec(LT_I_cublasIsamax_v2);

    assert(sizeof dx == sizeof(uint64_t));
    assert(CB_NRT == 12u);

    r = pre(handle, LT_I_cublasIsamax_v2, incx, 1, &p);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = sclok(p, LT_I_cublasIsamax_v2);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (x == NULL || result == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (n < 1) { *result = 0; return CUBLAS_STATUS_SUCCESS; }

    dx = (CUdeviceptr)(uintptr_t)x;
    ds = (CUdeviceptr)(uintptr_t)&SCR;
    nn = n;
    arg[0] = &dx; arg[1] = &ds; arg[2] = &nn;
    r = fire(K_IMAX, n, arg, 1u);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (cuMemcpyDtoH_v2(&k, ds, sizeof k) != CUDA_SUCCESS)
        return CUBLAS_STATUS_MAPPING_ERROR;
    *result = (int)k + 1;
    return CUBLAS_STATUS_SUCCESS;
}

/* ---- Level 3 ---- */

typedef struct {
    int32_t m;
    int32_t n;
    int32_t k;
    int32_t ars;
    int32_t acs;
    int32_t brs;
    int32_t bcs;
    int32_t ldc;
    int32_t bz;
    int32_t eb;
    int32_t cw;
    float   al;
    float   be;
} lt_gmm_t;

typedef struct {
    int32_t mt;
    int32_t nn;
    int32_t xrs;
    int32_t xcs;
    int32_t ars;
    int32_t acs;
    int32_t bse;
    int32_t stp;
    int32_t un;
    float   al;
} lt_trs_t;

static void *KMOD[CB_NRT], *KFN[CB_NRT];

static int mx1(int v)
{
    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    return (v > 1) ? v : 1;
}

static int ovfl(int32_t a, int32_t sa, int32_t b, int32_t sb)
{
    int64_t hi;

    assert(a >= 0 && b >= 0);
    assert(sa >= 0 && sb >= 0);

    if (a == 0 || b == 0) return 0;
    hi = (int64_t)(a - 1) * (int64_t)sa + (int64_t)(b - 1) * (int64_t)sb;
    return (hi > 2147483647) ? 1 : 0;
}

static cublasStatus_t gprep(uint32_t id, cublasOperation_t ta,
                            cublasOperation_t tb, int m, int n, int k,
                            int lda, int ldb, int ldc, lt_gmm_t *g)
{
    assert(g != NULL);
    assert(id < lt_en());

    if (ta != CUBLAS_OP_N && ta != CUBLAS_OP_T && ta != CUBLAS_OP_C)
        return rej(id, LT_W_BADTRAN);
    if (tb != CUBLAS_OP_N && tb != CUBLAS_OP_T && tb != CUBLAS_OP_C)
        return rej(id, LT_W_BADTRAN);
    if (m < 0 || n < 0 || k < 0) return CUBLAS_STATUS_INVALID_VALUE;
    if (lda < ((ta == CUBLAS_OP_N) ? mx1(m) : mx1(k)))
        return CUBLAS_STATUS_INVALID_VALUE;
    if (ldb < ((tb == CUBLAS_OP_N) ? mx1(k) : mx1(n)))
        return CUBLAS_STATUS_INVALID_VALUE;
    if (ldc < mx1(m)) return CUBLAS_STATUS_INVALID_VALUE;

    g->m = m;
    g->n = n;
    g->k = k;
    g->ldc = ldc;
    g->ars = (ta == CUBLAS_OP_N) ? 1 : lda;
    g->acs = (ta == CUBLAS_OP_N) ? lda : 1;
    g->brs = (tb == CUBLAS_OP_N) ? 1 : ldb;
    g->bcs = (tb == CUBLAS_OP_N) ? ldb : 1;
    if (ovfl(g->m, g->ars, g->k, g->acs) != 0) return rej(id, LT_W_BADGEMM);
    if (ovfl(g->k, g->brs, g->n, g->bcs) != 0) return rej(id, LT_W_BADGEMM);
    if (ovfl(g->m, 1, g->n, g->ldc) != 0) return rej(id, LT_W_BADGEMM);
    return CUBLAS_STATUS_SUCCESS;
}

static const char *ksrc(uint32_t rt)
{
    size_t o = 0;

    assert(rt < CB_NRT);
    assert(HCHK[0] != NULL);

    if (rt != K_HGEMM) return PTX[rt];
    if (HBUF[0] != 0) return HBUF;
    for (uint32_t i = 0; i < CB_NCHK && HCHK[i] != NULL; i++) {
        size_t n = strlen(HCHK[i]);

        if (o + n + 1u > sizeof HBUF) return NULL;
        memcpy(&HBUF[o], HCHK[i], n);
        o += n;
    }
    HBUF[o] = 0;
    return HBUF;
}

static cublasStatus_t kload(uint32_t rt)
{
    const char *src = ksrc(rt);

    assert(rt < CB_NRT);
    assert(src != NULL);

    if (KFN[rt] != NULL) return CUBLAS_STATUS_SUCCESS;
    if (cuModuleLoadData(&KMOD[rt], src) != CUDA_SUCCESS)
        return CUBLAS_STATUS_INTERNAL_ERROR;
    if (cuModuleGetFunction(&KFN[rt], KMOD[rt], KNM[rt]) != CUDA_SUCCESS) {
        (void)cuModuleUnload(KMOD[rt]);
        KMOD[rt] = NULL;
        return CUBLAS_STATUS_INTERNAL_ERROR;
    }
    return CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t gload(void)
{
    assert(K_GEMM < CB_NRT);
    assert(CB_NRT == 12u);

    return kload(K_GEMM);
}

static cublasStatus_t glnch(const lt_gmm_t *g, const float *a, const float *b,
                            float *c)
{
    CUdeviceptr da, db = 0u, dc = 0u;
    void       *arg[14];
    int32_t     m, nn = 0, k, ars, acs, brs, bcs, ldc, bz;
    float       al, be;
    uint32_t    j0 = 0u, gd = 0u;

    assert(g != NULL && KFN[K_GEMM] != NULL);
    assert(a != NULL && b != NULL && c != NULL);

    m = g->m;   k = g->k;   ars = g->ars; acs = g->acs;
    brs = g->brs; bcs = g->bcs; ldc = g->ldc; bz = g->bz;
    al = g->al; be = g->be;
    da = (CUdeviceptr)(uintptr_t)a;

    arg[0] = &da;   arg[1] = &db;   arg[2] = &dc;
    arg[3] = &al;   arg[4] = &be;
    arg[5] = &m;    arg[6] = &nn;   arg[7] = &k;
    arg[8] = &ars;  arg[9] = &acs;  arg[10] = &brs; arg[11] = &bcs;
    arg[12] = &ldc; arg[13] = &bz;

    while (j0 < (uint32_t)g->n) {
        uint32_t left = (uint32_t)g->n - j0;

        if (gd++ > CB_MAXCH) return CUBLAS_STATUS_INTERNAL_ERROR;
        nn = (int32_t)((left > CB_NCHK) ? CB_NCHK : left);
        db = (CUdeviceptr)(uintptr_t)(b + (ptrdiff_t)j0 * (ptrdiff_t)bcs);
        dc = (CUdeviceptr)(uintptr_t)(c + (ptrdiff_t)j0 * (ptrdiff_t)ldc);
        if (cuLaunchKernel(KFN[K_GEMM], ((uint32_t)m + CB_LANE - 1u) / CB_LANE,
                           (uint32_t)nn, 1u, CB_LANE, 1u, 1u, 0u, NULL, arg,
                           NULL) != CUDA_SUCCESS)
            return CUBLAS_STATUS_EXECUTION_FAILED;
        j0 += (uint32_t)nn;
    }
    if (cuCtxSynchronize() != CUDA_SUCCESS)
        return CUBLAS_STATUS_EXECUTION_FAILED;
    return CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t hlnch(const lt_gmm_t *g, const void *a, const void *b,
                            void *c)
{
    CUdeviceptr da, db, dc;
    void       *arg[20];
    int32_t     v[14];
    float       al, be;
    uint32_t    j0 = 0u, gd = 0u;

    assert(g != NULL && KFN[K_HGEMM] != NULL);
    assert(a != NULL && b != NULL && c != NULL);

    if ((((uintptr_t)a | (uintptr_t)b | (uintptr_t)c) & 1u) != 0u)
        return CUBLAS_STATUS_INVALID_VALUE;
    if (g->cw == 0 && ((uintptr_t)c & 3u) != 0u)
        return CUBLAS_STATUS_INVALID_VALUE;
    da = (CUdeviceptr)((uintptr_t)a & ~(uintptr_t)3);
    db = (CUdeviceptr)((uintptr_t)b & ~(uintptr_t)3);
    dc = (CUdeviceptr)((uintptr_t)c & ~(uintptr_t)3);
    al = g->al;
    be = g->be;
    v[0] = g->m;   v[1] = 0;      v[2] = g->k;   v[3] = g->ars;
    v[4] = g->acs; v[5] = g->brs; v[6] = g->bcs; v[7] = g->ldc;
    v[8] = g->bz;  v[9] = g->eb;  v[10] = g->cw;
    v[11] = (int32_t)(((uintptr_t)a & 3u) >> 1);
    arg[0] = &da;  arg[1] = &db;  arg[2] = &dc;  arg[3] = &dc;
    arg[4] = &al;  arg[5] = &be;
    for (uint32_t i = 0; i < 14u; i++) arg[6u + i] = &v[i];

    while (j0 < (uint32_t)g->n) {
        uint32_t left = (uint32_t)g->n - j0;

        if (gd++ > CB_MAXCH) return CUBLAS_STATUS_INTERNAL_ERROR;
        v[1] = (int32_t)((left > CB_NCHK) ? CB_NCHK : left);
        v[12] = (int32_t)(((uintptr_t)b & 3u) >> 1) + (int32_t)j0 * g->bcs;
        v[13] = (int32_t)(((uintptr_t)c & 3u) >> 1) + (int32_t)j0 * g->ldc;
        if (cuLaunchKernel(KFN[K_HGEMM],
                           ((uint32_t)g->m + CB_LANE - 1u) / CB_LANE,
                           (uint32_t)v[1], 1u, CB_LANE, 1u, 1u, 0u, NULL, arg,
                           NULL) != CUDA_SUCCESS)
            return CUBLAS_STATUS_EXECUTION_FAILED;
        j0 += (uint32_t)v[1];
    }
    if (cuCtxSynchronize() != CUDA_SUCCESS)
        return CUBLAS_STATUS_EXECUTION_FAILED;
    return CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t gpre(cublasHandle_t h, uint32_t id, const float *al,
                           const float *be, int bc, lt_gmm_t *g)
{
    lt_cbh_t *p;

    assert(g != NULL);
    assert(id < lt_en());

    p = hof(h);
    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    if (p->pm != CUBLAS_POINTER_MODE_HOST) return rej(id, LT_W_NOSUBST);
    if (al == NULL || be == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    if (bc < 0) return CUBLAS_STATUS_INVALID_VALUE;
    if ((uint32_t)bc > CB_MAXBT) return rej(id, LT_W_BADGEMM);
    g->al = *al;
    g->be = *be;
    g->bz = (*be == 0.0f) ? 1 : 0;
    g->eb = 0;
    g->cw = 0;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasSgemm_v2(cublasHandle_t handle, cublasOperation_t transa,
               cublasOperation_t transb, int m, int n, int k,
               const float *alpha, const float *A, int lda,
               const float *B, int ldb, const float *beta,
               float *C, int ldc)
{
    cublasStatus_t r;
    lt_gmm_t       g;

    lt_erec(LT_I_cublasSgemm_v2);

    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    r = gpre(handle, LT_I_cublasSgemm_v2, alpha, beta, 1, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = gprep(LT_I_cublasSgemm_v2, transa, transb, m, n, k, lda, ldb, ldc, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (m == 0 || n == 0) return CUBLAS_STATUS_SUCCESS;
    if (A == NULL || B == NULL || C == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    r = gload();
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = glnch(&g, A, B, C);
    if (r == CUBLAS_STATUS_SUCCESS) gcnt(K_GEMM, (uint64_t)(uint32_t)n);
    return r;
}

cublasStatus_t
cublasSgemmStridedBatched(cublasHandle_t handle, cublasOperation_t transa,
                          cublasOperation_t transb, int m, int n, int k,
                          const float *alpha, const float *A, int lda,
                          long long strideA, const float *B, int ldb,
                          long long strideB, const float *beta, float *C,
                          int ldc, long long strideC, int batchCount)
{
    cublasStatus_t r;
    lt_gmm_t       g;

    lt_erec(LT_I_cublasSgemmStridedBatched);

    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    r = gpre(handle, LT_I_cublasSgemmStridedBatched, alpha, beta, batchCount,
             &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = gprep(LT_I_cublasSgemmStridedBatched, transa, transb, m, n, k, lda,
              ldb, ldc, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (m == 0 || n == 0 || batchCount == 0) return CUBLAS_STATUS_SUCCESS;
    if (A == NULL || B == NULL || C == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    r = gload();
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    for (int i = 0; i < batchCount; i++) {
        r = glnch(&g, A + (ptrdiff_t)i * (ptrdiff_t)strideA,
                  B + (ptrdiff_t)i * (ptrdiff_t)strideB,
                  C + (ptrdiff_t)i * (ptrdiff_t)strideC);
        if (r != CUBLAS_STATUS_SUCCESS) return r;
    }
    gcnt(K_GEMM, (uint64_t)(uint32_t)batchCount);
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasSgemmBatched(cublasHandle_t handle, cublasOperation_t transa,
                   cublasOperation_t transb, int m, int n, int k,
                   const float *alpha, const float *const Aarray[], int lda,
                   const float *const Barray[], int ldb, const float *beta,
                   float *const Carray[], int ldc, int batchCount)
{
    cublasStatus_t r;
    lt_gmm_t       g;

    lt_erec(LT_I_cublasSgemmBatched);

    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    r = gpre(handle, LT_I_cublasSgemmBatched, alpha, beta, batchCount, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = gprep(LT_I_cublasSgemmBatched, transa, transb, m, n, k, lda, ldb, ldc,
              &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    if (m == 0 || n == 0 || batchCount == 0) return CUBLAS_STATUS_SUCCESS;
    if (Aarray == NULL || Barray == NULL || Carray == NULL)
        return CUBLAS_STATUS_INVALID_VALUE;
    r = gload();
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    for (int i = 0; i < batchCount; i++) {
        if (Aarray[i] == NULL || Barray[i] == NULL || Carray[i] == NULL)
            return CUBLAS_STATUS_INVALID_VALUE;
        r = glnch(&g, Aarray[i], Barray[i], Carray[i]);
        if (r != CUBLAS_STATUS_SUCCESS) return r;
    }
    gcnt(K_GEMM, (uint64_t)(uint32_t)batchCount);
    return CUBLAS_STATUS_SUCCESS;
}

/* ---- Level 3, the Ex forms ---- */

static int xelt(cudaDataType_t t)
{
    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    if (t == CUDA_R_32F) return 0;
    if (t == CUDA_R_16F) return 1;
    if (t == CUDA_R_16BF) return 2;
    return -1;
}

static int32_t xeb(int e)
{
    assert(e >= -1 && e <= 2);
    assert(CB_NRT == 12u);

    if (e <= 0) return 0;
    return (e == 1) ? 5 : 8; /* per cdna3-isa 7.3 */
}

static ptrdiff_t xbof(int32_t eb, long long st, int i)
{
    assert(eb == 0 || eb == 5 || eb == 8);
    assert(i >= 0);

    return (ptrdiff_t)i * (ptrdiff_t)st
           * (ptrdiff_t)((eb == 0) ? 4 : 2); /* per cdna3-isa 7.3 */
}

static float hwid(uint16_t h, int32_t eb)
{
    int32_t  mb = 15 - eb; /* per cdna3-isa 7.3 */
    uint32_t em = (1u << (unsigned)eb) - 1u;
    uint32_t e  = ((uint32_t)h >> (unsigned)mb) & em;
    uint32_t m  = (uint32_t)h & ((1u << (unsigned)mb) - 1u);
    int      bi = (int)((1u << (unsigned)(eb - 1)) - 1u);
    float    v;

    assert(eb == 5 || eb == 8);
    assert(mb > 0 && mb < 16);

    if (e == em) v = (m != 0u) ? NAN : INFINITY;
    else if (e == 0u) v = ldexpf((float)m, 1 - bi - mb);
    else v = ldexpf((float)(m + (1u << (unsigned)mb)), (int)e - bi - mb);
    return (((uint32_t)h & 0x8000u) != 0u) ? -v : v;
}

static float xscal(const void *p, cublasComputeType_t cp)
{
    uint16_t h;
    float    f;

    assert(p != NULL);
    assert(CB_NRT == 12u);

    if (cp != CUBLAS_COMPUTE_16F && cp != CUBLAS_COMPUTE_16F_PEDANTIC) {
        memcpy(&f, p, sizeof f);
        return f;
    }
    memcpy(&h, p, sizeof h);
    return hwid(h, 5);
}

static void xset(lt_gmm_t *g, cudaDataType_t at, cudaDataType_t ct)
{
    assert(g != NULL);
    assert(K_HGEMM < CB_NRT);

    g->eb = xeb(xelt(at));
    g->cw = (xelt(ct) == 0) ? 0 : 1;
}

static uint32_t xkid(const lt_gmm_t *g)
{
    assert(g != NULL);
    assert(K_HGEMM < CB_NRT);

    return (g->eb == 0) ? K_GEMM : K_HGEMM;
}

static cublasStatus_t xpre(cublasHandle_t h, uint32_t id, const void *al,
                           const void *be, cublasComputeType_t cp, int bc,
                           lt_gmm_t *g)
{
    float a, b;

    assert(g != NULL);
    assert(id < lt_en());

    if (al == NULL || be == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    a = xscal(al, cp);
    b = xscal(be, cp);
    return gpre(h, id, &a, &b, bc, g);
}

static cublasStatus_t xrun(const lt_gmm_t *g, const void *a, const void *b,
                           void *c)
{
    assert(g != NULL);
    assert(a != NULL && b != NULL && c != NULL);

    if (g->eb != 0) return hlnch(g, a, b, c);
    return glnch(g, (const float *)a, (const float *)b, (float *)c);
}

static cublasStatus_t xtyok(uint32_t id, cudaDataType_t at, cudaDataType_t bt,
                            cudaDataType_t ct, cublasComputeType_t cp)
{
    assert(id < lt_en());
    assert(K_GEMM < CB_NRT);

    if (xelt(at) < 0 || xelt(bt) != xelt(at)) return rej(id, LT_W_BADXTYP);
    if (xelt(ct) != xelt(at) && xelt(ct) != 0) return rej(id, LT_W_BADXTYP);
    switch (cp) {
    case CUBLAS_COMPUTE_16F:
    case CUBLAS_COMPUTE_16F_PEDANTIC:
    case CUBLAS_COMPUTE_32F:
    case CUBLAS_COMPUTE_32F_PEDANTIC:
    case CUBLAS_COMPUTE_32F_FAST_16F:
    case CUBLAS_COMPUTE_32F_FAST_16BF:
    case CUBLAS_COMPUTE_32F_FAST_TF32:
        return CUBLAS_STATUS_SUCCESS;
    case CUBLAS_COMPUTE_64F:
    case CUBLAS_COMPUTE_64F_PEDANTIC:
    case CUBLAS_COMPUTE_32I:
    case CUBLAS_COMPUTE_32I_PEDANTIC:
        return rej(id, LT_W_BADXTYP);
    default:
        return rej(id, LT_W_BADXTYP);
    }
}

cublasStatus_t
cublasGemmEx(cublasHandle_t handle, cublasOperation_t transa,
             cublasOperation_t transb, int m, int n, int k,
             const void *alpha, const void *A, cudaDataType_t Atype, int lda,
             const void *B, cudaDataType_t Btype, int ldb, const void *beta,
             void *C, cudaDataType_t Ctype, int ldc,
             cublasComputeType_t computeType, cublasGemmAlgo_t algo)
{
    cublasStatus_t r;
    lt_gmm_t       g;

    lt_erec(LT_I_cublasGemmEx);

    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    (void)algo;
    r = xtyok(LT_I_cublasGemmEx, Atype, Btype, Ctype, computeType);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = xpre(handle, LT_I_cublasGemmEx, alpha, beta, computeType, 1, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = gprep(LT_I_cublasGemmEx, transa, transb, m, n, k, lda, ldb, ldc, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    xset(&g, Atype, Ctype);
    if (m == 0 || n == 0) return CUBLAS_STATUS_SUCCESS;
    if (A == NULL || B == NULL || C == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    r = kload(xkid(&g));
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = xrun(&g, A, B, C);
    if (r == CUBLAS_STATUS_SUCCESS) gcnt(xkid(&g), (uint64_t)(uint32_t)n);
    return r;
}

cublasStatus_t
cublasGemmStridedBatchedEx(cublasHandle_t handle, cublasOperation_t transa,
                           cublasOperation_t transb, int m, int n, int k,
                           const void *alpha, const void *A,
                           cudaDataType_t Atype, int lda, long long strideA,
                           const void *B, cudaDataType_t Btype, int ldb,
                           long long strideB, const void *beta, void *C,
                           cudaDataType_t Ctype, int ldc, long long strideC,
                           int batchCount, cublasComputeType_t computeType,
                           cublasGemmAlgo_t algo)
{
    cublasStatus_t r;
    lt_gmm_t       g;

    lt_erec(LT_I_cublasGemmStridedBatchedEx);

    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    (void)algo;
    r = xtyok(LT_I_cublasGemmStridedBatchedEx, Atype, Btype, Ctype,
              computeType);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = xpre(handle, LT_I_cublasGemmStridedBatchedEx, alpha, beta,
             computeType, batchCount, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = gprep(LT_I_cublasGemmStridedBatchedEx, transa, transb, m, n, k, lda,
              ldb, ldc, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    xset(&g, Atype, Ctype);
    if (m == 0 || n == 0 || batchCount == 0) return CUBLAS_STATUS_SUCCESS;
    if (A == NULL || B == NULL || C == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    r = kload(xkid(&g));
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    for (int i = 0; i < batchCount; i++) {
        r = xrun(&g, (const char *)A + xbof(g.eb, strideA, i),
                 (const char *)B + xbof(g.eb, strideB, i),
                 (char *)C + xbof(g.eb, strideC, i));
        if (r != CUBLAS_STATUS_SUCCESS) return r;
    }
    gcnt(xkid(&g), (uint64_t)(uint32_t)batchCount);
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasGemmBatchedEx(cublasHandle_t handle, cublasOperation_t transa,
                    cublasOperation_t transb, int m, int n, int k,
                    const void *alpha, const void *const Aarray[],
                    cudaDataType_t Atype, int lda, const void *const Barray[],
                    cudaDataType_t Btype, int ldb, const void *beta,
                    void *const Carray[], cudaDataType_t Ctype, int ldc,
                    int batchCount, cublasComputeType_t computeType,
                    cublasGemmAlgo_t algo)
{
    cublasStatus_t r;
    lt_gmm_t       g;

    lt_erec(LT_I_cublasGemmBatchedEx);

    assert(CB_NRT == 12u);
    assert(K_GEMM < CB_NRT);

    (void)algo;
    r = xtyok(LT_I_cublasGemmBatchedEx, Atype, Btype, Ctype, computeType);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = xpre(handle, LT_I_cublasGemmBatchedEx, alpha, beta, computeType,
             batchCount, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    r = gprep(LT_I_cublasGemmBatchedEx, transa, transb, m, n, k, lda, ldb,
              ldc, &g);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    xset(&g, Atype, Ctype);
    if (m == 0 || n == 0 || batchCount == 0) return CUBLAS_STATUS_SUCCESS;
    if (Aarray == NULL || Barray == NULL || Carray == NULL)
        return CUBLAS_STATUS_INVALID_VALUE;
    r = kload(xkid(&g));
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    for (int i = 0; i < batchCount; i++) {
        if (Aarray[i] == NULL || Barray[i] == NULL || Carray[i] == NULL)
            return CUBLAS_STATUS_INVALID_VALUE;
        r = xrun(&g, Aarray[i], Barray[i], Carray[i]);
        if (r != CUBLAS_STATUS_SUCCESS) return r;
    }
    gcnt(xkid(&g), (uint64_t)(uint32_t)batchCount);
    return CUBLAS_STATUS_SUCCESS;
}

/* ---- Level 3, the triangular solve ---- */

static cublasStatus_t tprep(uint32_t id, cublasSideMode_t sd,
                            cublasFillMode_t up, cublasOperation_t tr,
                            cublasDiagType_t dg, int m, int n, int lda,
                            int ldb, lt_trs_t *t)
{
    int lf = (sd == CUBLAS_SIDE_LEFT) ? 1 : 0;
    int nt = (tr == CUBLAS_OP_N) ? 1 : 0;
    int fw;

    assert(t != NULL);
    assert(id < lt_en());

    if (sd != CUBLAS_SIDE_LEFT && sd != CUBLAS_SIDE_RIGHT)
        return rej(id, LT_W_BADSIDE);
    if (up != CUBLAS_FILL_MODE_LOWER && up != CUBLAS_FILL_MODE_UPPER)
        return rej(id, LT_W_BADSIDE);
    if (dg != CUBLAS_DIAG_NON_UNIT && dg != CUBLAS_DIAG_UNIT)
        return rej(id, LT_W_BADSIDE);
    if (tr != CUBLAS_OP_N && tr != CUBLAS_OP_T && tr != CUBLAS_OP_C)
        return rej(id, LT_W_BADTRAN);
    if (m < 0 || n < 0) return CUBLAS_STATUS_INVALID_VALUE;
    if (lda < mx1((lf != 0) ? m : n)) return CUBLAS_STATUS_INVALID_VALUE;
    if (ldb < mx1(m)) return CUBLAS_STATUS_INVALID_VALUE;

    t->mt = (lf != 0) ? n : m;
    t->nn = (lf != 0) ? m : n;
    t->xrs = (lf != 0) ? ldb : 1;
    t->xcs = (lf != 0) ? 1 : ldb;
    t->ars = (lf == nt) ? lda : 1;
    t->acs = (lf == nt) ? 1 : lda;
    fw = ((up == CUBLAS_FILL_MODE_UPPER) ? 1 : 0) == nt;
    if (lf != 0) fw = (fw == 0) ? 1 : 0;
    t->bse = (fw != 0) ? 0 : (t->nn - 1);
    t->stp = (fw != 0) ? 1 : -1;
    t->un = (dg == CUBLAS_DIAG_UNIT) ? 1 : 0;
    if (ovfl(t->mt, t->xrs, t->nn, t->xcs) != 0) return rej(id, LT_W_BADTRSM);
    if (ovfl(t->nn, t->ars, t->nn, t->acs) != 0) return rej(id, LT_W_BADTRSM);
    return CUBLAS_STATUS_SUCCESS;
}

static cublasStatus_t tlnch(const lt_trs_t *t, const float *a, float *x)
{
    CUdeviceptr da, dx;
    void       *arg[14];
    int32_t     v[11];
    float       al;

    assert(t != NULL && KFN[K_STRSM] != NULL);
    assert(a != NULL && x != NULL);

    da = (CUdeviceptr)(uintptr_t)a;
    dx = (CUdeviceptr)(uintptr_t)x;
    al = t->al;
    v[0] = t->mt;  v[1] = t->nn;  v[2] = t->xrs; v[3] = t->xcs;
    v[4] = t->ars; v[5] = t->acs; v[6] = t->bse; v[7] = t->stp;
    v[8] = t->un;  v[9] = 0;      v[10] = 0;
    arg[0] = &da;  arg[1] = &dx;  arg[2] = &al;
    for (uint32_t i = 0; i < 11u; i++) arg[3u + i] = &v[i];
    if (cuLaunchKernel(KFN[K_STRSM],
                       ((uint32_t)t->mt + CB_LANE - 1u) / CB_LANE, 1u, 1u,
                       CB_LANE, 1u, 1u, 0u, NULL, arg, NULL) != CUDA_SUCCESS)
        return CUBLAS_STATUS_EXECUTION_FAILED;
    if (cuCtxSynchronize() != CUDA_SUCCESS)
        return CUBLAS_STATUS_EXECUTION_FAILED;
    return CUBLAS_STATUS_SUCCESS;
}

cublasStatus_t
cublasStrsmBatched(cublasHandle_t handle, cublasSideMode_t side,
                   cublasFillMode_t uplo, cublasOperation_t trans,
                   cublasDiagType_t diag, int m, int n, const float *alpha,
                   const float *const A[], int lda, float *const B[],
                   int ldb, int batchCount)
{
    cublasStatus_t r;
    lt_trs_t       t = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f };
    lt_cbh_t      *p;

    lt_erec(LT_I_cublasStrsmBatched);

    assert(CB_NRT == 12u);
    assert(K_STRSM < CB_NRT);

    p = hof(handle);
    if (p == NULL) return CUBLAS_STATUS_NOT_INITIALIZED;
    if (p->pm != CUBLAS_POINTER_MODE_HOST)
        return rej(LT_I_cublasStrsmBatched, LT_W_NOSUBST);
    if (alpha == NULL || batchCount < 0) return CUBLAS_STATUS_INVALID_VALUE;
    if ((uint32_t)batchCount > CB_MAXBT)
        return rej(LT_I_cublasStrsmBatched, LT_W_BADTRSM);
    r = tprep(LT_I_cublasStrsmBatched, side, uplo, trans, diag, m, n, lda,
              ldb, &t);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    t.al = *alpha;
    if (m == 0 || n == 0 || batchCount == 0) return CUBLAS_STATUS_SUCCESS;
    if (A == NULL || B == NULL) return CUBLAS_STATUS_INVALID_VALUE;
    r = kload(K_STRSM);
    if (r != CUBLAS_STATUS_SUCCESS) return r;
    for (int i = 0; i < batchCount; i++) {
        if (A[i] == NULL || B[i] == NULL) return CUBLAS_STATUS_INVALID_VALUE;
        r = tlnch(&t, A[i], B[i]);
        if (r != CUBLAS_STATUS_SUCCESS) return r;
    }
    gcnt(K_STRSM, (uint64_t)(uint32_t)batchCount);
    return CUBLAS_STATUS_SUCCESS;
}

const char *
cublasGetStatusString(cublasStatus_t status)
{
    lt_erec(LT_I_cublasGetStatusString);

    assert(CB_NRT == 12u);
    assert(lt_blas_subn > 0u);

    switch (status) {
    case CUBLAS_STATUS_SUCCESS:          return "CUBLAS_STATUS_SUCCESS";
    case CUBLAS_STATUS_NOT_INITIALIZED:  return "CUBLAS_STATUS_NOT_INITIALIZED";
    case CUBLAS_STATUS_ALLOC_FAILED:     return "CUBLAS_STATUS_ALLOC_FAILED";
    case CUBLAS_STATUS_INVALID_VALUE:    return "CUBLAS_STATUS_INVALID_VALUE";
    case CUBLAS_STATUS_ARCH_MISMATCH:    return "CUBLAS_STATUS_ARCH_MISMATCH";
    case CUBLAS_STATUS_MAPPING_ERROR:    return "CUBLAS_STATUS_MAPPING_ERROR";
    case CUBLAS_STATUS_EXECUTION_FAILED: return "CUBLAS_STATUS_EXECUTION_FAILED";
    case CUBLAS_STATUS_INTERNAL_ERROR:   return "CUBLAS_STATUS_INTERNAL_ERROR";
    case CUBLAS_STATUS_NOT_SUPPORTED:    return "CUBLAS_STATUS_NOT_SUPPORTED";
    default:                             break;
    }
    return "CUBLAS_STATUS_UNKNOWN";
}

/* ---- Provenance ---- */

static uint32_t ran(const char *k)
{
    assert(k != NULL);
    assert(CB_NRT == 12u);

    for (uint32_t i = 0; i < CB_NRT; i++)
        if (strcmp(KNM[i], k) == 0) return NSUB[i];
    return 0u;
}

uint32_t
lt_cbn(void)
{
    assert(CB_NRT == 12u);
    assert(lt_blas_subn > 0u);

    return NTOT;
}

uint32_t
lt_cbrn(void)
{
    assert(CB_NRT == 12u);
    assert(lt_blas_subn > 0u);

    return NREJ;
}

void
lt_cbdmp(FILE *f)
{
    uint32_t live = 0u;

    assert(f != NULL);
    assert(lt_blas_subn > 0u);

    if (f == NULL) return;
    for (uint32_t i = 0; i < lt_blas_subn; i++)
        if (lt_blas_sub[i].live != 0u) live++;
    fprintf(f, "\ncbl: %u BLAS calls, %u with a kernel behind them, from %s\n",
            lt_blas_subn, live, lt_blas_src);
    fprintf(f, "cbl: %u answered by substitution, %u refused\n", NTOT, NREJ);
    fprintf(f, "\n%-30s %-8s %-5s %s\n", "call", "kernel", "have", "ran");
    for (uint32_t i = 0; i < lt_blas_subn; i++) {
        const lt_bsub_t *b = &lt_blas_sub[i];

        fprintf(f, "%-30s %-8s %-5s %u\n", b->call, b->kern,
                (b->live != 0u) ? "real" : "hole", ran(b->kern));
    }
}

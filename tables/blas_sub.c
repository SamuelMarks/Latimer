/* Generated from spec/blas/subst.spec by gen/ltgen.ml. Do not edit. */
/* Regenerated wholesale, so nothing you add here lasts. */

#include "blas_sub.h"

const lt_bsub_t lt_blas_sub[] = {
    { "cublasSaxpy",                 "saxpy",   1u },
    { "cublasSscal",                 "sscal",   1u },
    { "cublasScopy",                 "scopy",   1u },
    { "cublasSswap",                 "sswap",   1u },
    { "cublasSrot",                  "srot",    1u },
    { "cublasSdot",                  "sdot",    1u },
    { "cublasSasum",                 "sasum",   1u },
    { "cublasSnrm2",                 "snrm2",   1u },
    { "cublasIsamax",                "isamax",  1u },
    { "cublasSgemm",                 "sgemm",   1u },
    { "cublasSgemmBatched",          "sgemm",   1u },
    { "cublasSgemmStridedBatched",   "sgemm",   1u },
    { "cublasGemmEx",                "sgemm",   1u },
    { "cublasGemmBatchedEx",         "sgemm",   1u },
    { "cublasGemmStridedBatchedEx",  "sgemm",   1u },
    { "cublasStrsmBatched",          "strsm",   1u },
};

const uint32_t lt_blas_subn =
    (uint32_t)(sizeof lt_blas_sub / sizeof lt_blas_sub[0]);

const char *const lt_blas_src = "booth-ocaml-kernel";

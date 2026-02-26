# The cuBLAS calls Latimer answers with a kernel of its own, and which one.
# A substitution is not a translation and this table is how a run says so.

isa     blas
format  subst
source  booth-ocaml-kernel

subst cublasSaxpy               saxpy   live
subst cublasSscal               sscal   live
subst cublasScopy               scopy   live
subst cublasSswap               sswap   live
subst cublasSrot                srot    live
subst cublasSdot                sdot    live
subst cublasSasum               sasum   live
subst cublasSnrm2               snrm2   live
subst cublasIsamax              isamax  live
subst cublasSgemm               sgemm   live
subst cublasSgemmBatched        sgemm   live
subst cublasSgemmStridedBatched sgemm   live
subst cublasGemmEx              sgemm   live
subst cublasGemmBatchedEx       sgemm   live
subst cublasGemmStridedBatchedEx sgemm  live
subst cublasStrsmBatched        strsm   live

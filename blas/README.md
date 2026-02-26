# The BLAS

G'day, Kia ora and Hello!

Anything that uses CUDA ends up calling cuBLAS, which is closed. So Latimer
answers the level-1 calls itself, and the level-3 ones in single and half
precision, with its own kernels instead of translating NVIDIA's.

That's fine here because the contract is maths, not machinery. `cublasSaxpy`
means `y := a*x + y`. Nobody calling it is owed a particular instruction
schedule, only the right numbers. Translating cuBLAS's SASS would be faithful
and pointless, since every tuning decision in it is wrong for anything that
isn't an NVIDIA card.

A substitution isn't a translation, so it says so. `spec/blas/subst.spec`
names every substituted call and the kernel behind it, the generator refuses
the file without a `source` line, and `lt_blas_src` carries that word into the
binary.

## What's here

    ocaml/     the kernels, in Booth's OCaml kernel subset
    obj/       what they build to, not tracked
    needle/    Needle, the SLATEC quad-precision reference
    base.txt   the mean each routine last produced on this host

The kernels are written so Booth could take them as they are. The modules
carry the `_k` suffix Booth's own kernels use, and nothing in them cares that
they live in this tree.

## Building and running

Booth is used as a compiler and never changed.

    make blas BOOTH=<booth>      all twelve kernels to PTX, needs OCaml
    make ltblas                  the harness
    ./ltblas                     every routine against the reference
    ./ltblas blas/obj --needle   also write what needle/gemmo checks
    sh blas/needle/build.sh      Needle itself, needs gfortran

## What the kernels do

`saxpy sscal scopy sswap srot` run one lane per element.

`sdot sasum snrm2 isamax` fold in index order on a single lane. Yes that's
slow, and it's on purpose. With a tree reduction two hosts could sum in
different orders and both be right, which defeats the point of running one
binary on lots of hosts. With a fixed order, any disagreement is a bug.

## Where snrm2 gives up

`snrm2` sums squares without scaling, so it only holds where the sum of
squares neither overflows nor flushes to zero. In float32 that's roughly
`1e-19 < |x| < 1e19` per element, and narrower as `n` grows.

Reference BLAS uses Lawson and Hanson's four-phase scaled algorithm to cover
the whole range. This doesn't yet, so the harness stays inside the range
instead of pretending the gap isn't there. The subset can express the scaled
form, it just hasn't been written.

## Needle

The known-good values come from Needle, which is SLATEC's `DQDOTI`. It
accumulates in Brent's multiple-precision arithmetic, which on this machine is
base 2^13 with nine digits, so 117 bits, a bit over twice double.

That makes it a real reference and not just another implementation. A float32
dot product can be measured against it, whereas a second float32 dot product
only tells you the two agree.

`needle/verify.exe` reproduces all 32 golden `DQDOTI` and `DQDOTA` values from
SLATEC's own quick check before Needle is trusted with anything.

Watch out, this SLATEC tree ships `i1mach.f` with every machine constant
commented out, which leaves the MP package reading uninitialised memory. The
Needle build uncomments the IBM PC block exactly as written. Without that the
reference is quietly wrong, which is worth knowing before you use this tree for
anything numerical.

## What the cuBLAS side answers

    cublasSgemm                 live
    cublasSgemmBatched          live
    cublasSgemmStridedBatched   live
    cublasGemmEx                live, float32, f16 and bf16
    cublasGemmBatchedEx         live, float32, f16 and bf16
    cublasGemmStridedBatchedEx  live, float32, f16 and bf16
    cublasStrsmBatched          live

The refusals this layer adds are these:

- `badtran`, a transpose mode that isn't `CUBLAS_OP_N`, `_T` or `_C`
- `badgemm`, a shape whose largest index or batch count is wider than the
  kernel's 32 bits
- `badside`, a side, fill mode or diagonal outside the values above
- `badtrsm`, a solve whose largest index or batch count is wider than 32 bits

#!/bin/sh
set -e
cd "$(dirname "$0")"
FC=${FC:-gfortran}
SUP="dqdoti.o dqdota.o mpadd.o mpadd2.o mpadd3.o mpblas.o mpcdm.o mpchk.o"
SUP="$SUP mpcmd.o mpdivi.o mperr.o mpmaxr.o mpmlp.o mpmul.o mpmul2.o mpmuli.o"
SUP="$SUP mpnzr.o mpovfl.o mpstr.o mpunfl.o i1mach.o xermsg.o fdump.o j4save.o"
SUP="$SUP xercnt.o xerhlt.o xerprn.o xersve.o xgetua.o"
$FC -std=legacy -O2 -c *.f
$FC -std=legacy -O2 needle.f90 *.o -o needle.exe
$FC -std=legacy -O2 gemmo.f90 $SUP -o gemmo.exe
$FC -std=legacy -O2 verify.f90 $SUP -o verify.exe

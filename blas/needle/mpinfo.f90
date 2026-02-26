program mpinfo
  integer :: qc(30)
  double precision, external :: dqdoti
  double precision :: d(1)
  common /mpcom/ mpb, mpt, mpm, mplun, mpmxr, mpr(30)
  d(1) = 1d0
  d(1) = dqdoti(1, 0d0, qc, d, 1, d, 1)
  print '(a,i0,a,i0,a,i0)', 'MPB=', mpb, '  MPT=', mpt, '  bits=', mpt*13
  print '(a,i0,a,i0)', 'MPM=', mpm, '  MPMXR=', mpmxr
end program

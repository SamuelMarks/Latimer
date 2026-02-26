program verify
  implicit none
  integer, parameter :: dp = kind(1d0)
  double precision, external :: dqdoti, dqdota
  integer :: qc(30)
  double precision, parameter :: dx2(7) = [1d0, .01d0, .02d0, 1d0, .06d0, 2d0, 1d0]
  double precision, parameter :: dy2(7) = [1d0, .04d0, -.03d0, -1d0, .05d0, 3d0, -1d0]
  integer, parameter :: incxs(4) = [1, 2, -2, -1]
  integer, parameter :: incys(4) = [1, -2, 1, -2]
  integer, parameter :: ns(4) = [0, 1, 2, 4]
  double precision, parameter :: dt2(4,4,2) = reshape( [ &
      0.25d0, 1.25d0, 1.2504d0, 0.2498d0, &
      0.25d0, 1.25d0, 0.24d0,   0.2492d0, &
      0.25d0, 1.25d0, 0.31d0,   0.2518d0, &
      0.25d0, 1.25d0, 1.2497d0, 0.2507d0, &
      0d0, 2d0, 2.0008d0, -.0004d0, &
      0d0, 2d0, -.02d0,   -.0016d0, &
      0d0, 2d0, .12d0,     .0036d0, &
      0d0, 2d0, 1.9994d0,  .0014d0 ], [4,4,2] )
  double precision, parameter :: db = 0.25d0
  double precision :: got, want, sanity
  double precision :: ones(64)
  integer :: ki, kn, nfail, i

  nfail = 0
  write(*,'(a)') '=== DQDOTI / DQDOTA golden-value check (db = 0.25) ==='
  write(*,'(a)') ' rout   ki  incx incy   n            got                        want                 absdiff'
  do ki = 1, 4
    do kn = 1, 4
      got  = dqdoti(ns(kn), db, qc, dx2, incxs(ki), dy2, incys(ki))
      want = dt2(kn,ki,1)
      write(*,'(a,i4,i5,i5,i4,2es28.17,es12.3)') 'DQDOTI', ki, incxs(ki), incys(ki), ns(kn), got, want, abs(got-want)
      if (abs(got-want) > 1d-14*max(1d0,abs(want))) nfail = nfail + 1
      ! DQDOTA continues from the QC left by a fresh DQDOTI, adding -db
      got  = dqdoti(ns(kn), db, qc, dx2, incxs(ki), dy2, incys(ki))
      got  = dqdota(ns(kn), -db, qc, dx2, incxs(ki), dy2, incys(ki))
      want = dt2(kn,ki,2)
      write(*,'(a,i4,i5,i5,i4,2es28.17,es12.3)') 'DQDOTA', ki, incxs(ki), incys(ki), ns(kn), got, want, abs(got-want)
      if (abs(got-want) > 1d-14*max(1d0,abs(want))) nfail = nfail + 1
    end do
  end do

  write(*,'(a)') ''
  write(*,'(a)') '=== analytic sanity: x=y=1, sdot must be exactly n ==='
  ones = 1d0
  do i = 1, 4
    associate (n => (/1, 7, 33, 64/))
      sanity = dqdoti(n(i), 0d0, qc, ones, 1, ones, 1)
      write(*,'(a,i4,a,es28.17,a,l2)') ' n=', n(i), '  sdot=', sanity, '  exact=', (sanity == dble(n(i)))
      if (sanity /= dble(n(i))) nfail = nfail + 1
    end associate
  end do

  ! 0.1 + 0.2 style: sum of 10 copies of 0.1d0 -- MP sums the doubles exactly,
  ! so the answer is the exact decimal-free sum of ten 0.1d0's, not 1.0
  write(*,'(a)') ''
  write(*,'(a,i0)') 'FAILURES: ', nfail
  if (nfail /= 0) stop 1
end program verify

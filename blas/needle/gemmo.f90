! gemmo — checks a stream of double dot products against DQDOTI.
!
! Each record is k, the value being checked, then k pairs. The harness
! writes one per GEMM output element. The optional argument is how far apart
! the two may be before the run fails, and it defaults to nothing at all.
!
! (c) 2026 Zane Hambly.

program gemmo
  implicit none
  integer, parameter :: maxk = 4096
  double precision, external :: dqdoti
  integer :: qc(30)
  double precision :: dx(maxk), dy(maxk), want, got, d, worst
  integer :: k, i, nrec, nbad, ios
  double precision :: tol
  character(len=64) :: arg

  tol = 0d0
  if (command_argument_count() > 0) then
    call get_command_argument(1, arg)
    read(arg,*,iostat=ios) tol
    if (ios /= 0) call die('cannot read the tolerance')
  end if
  nrec = 0
  nbad = 0
  worst = 0d0
  do
    read(*,*,iostat=ios) k
    if (ios /= 0) exit
    if (k < 1 .or. k > maxk) call die('k out of range')
    read(*,*,iostat=ios) want
    if (ios /= 0) call die('cannot read the value under test')
    do i = 1, k
      read(*,*,iostat=ios) dx(i), dy(i)
      if (ios /= 0) call die('cannot read an x y pair')
    end do
    got = dqdoti(k, 0d0, qc, dx, 1, dy, 1)
    nrec = nrec + 1
    d = abs(got - want)
    if (d > worst) worst = d
    if (d > tol) nbad = nbad + 1
  end do

  write(*,'(a,i0,a,i0,a,es12.5)') 'gemmo: ', nrec, ' dots, ', nbad, &
       ' outside the tolerance, worst ', worst
  if (nbad /= 0) stop 1

contains

  subroutine die(msg)
    character(len=*), intent(in) :: msg
    write(0,'(a,a)') 'gemmo: ', msg
    stop 1
  end subroutine die

end program gemmo

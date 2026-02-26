program needle
  implicit none
  integer, parameter :: maxn = 1048576
  double precision, external :: dqdoti
  integer :: qc(30)
  double precision :: dx(maxn), dy(maxn), dsg(maxn)
  double precision :: alpha, beta, dot, nr2, asum, ax, amx
  integer :: n, i, imx, ios

  read(*,*,iostat=ios) n
  if (ios /= 0) call die('cannot read n')
  if (n < 0 .or. n > maxn) call die('n out of range')

  do i = 1, n
    read(*,*,iostat=ios) dx(i), dy(i)
    if (ios /= 0) call die('cannot read an x y pair')
  end do
  read(*,*,iostat=ios) alpha, beta
  if (ios /= 0) call die('cannot read alpha beta')

  dot = dqdoti(n, 0d0, qc, dx, 1, dy, 1)
  nr2 = sqrt(dqdoti(n, 0d0, qc, dx, 1, dx, 1))

  ! sign vector, so the absolute values accumulate inside MP rather than in double
  do i = 1, n
    if (dx(i) < 0d0) then
      dsg(i) = -1d0
    else
      dsg(i) = 1d0
    end if
  end do
  asum = dqdoti(n, 0d0, qc, dx, 1, dsg, 1)

  imx = 0
  amx = -1d0
  do i = 1, n
    ax = abs(dx(i))
    if (ax > amx) then
      amx = ax
      imx = i
    end if
  end do

  write(*,'(a,es24.17)') 'SDOT   ', dot
  write(*,'(a,es24.17)') 'SNRM2  ', nr2
  write(*,'(a,es24.17)') 'SASUM  ', asum
  write(*,'(a,i0)')      'ISAMAX ', imx

contains

  subroutine die(msg)
    character(len=*), intent(in) :: msg
    write(0,'(a,a)') 'needle: ', msg
    stop 1
  end subroutine die

end program needle

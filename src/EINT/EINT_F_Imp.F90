#include "src/EINT/ExtrapolationIntegration.M90"

submodule (ExtrapolationIntegration) EINT_F_Implementation

  use, intrinsic :: IEEE_ARITHMETIC, only: IEEE_IS_FINITE, &
                                           IEEE_VALUE, &
                                           IEEE_QUIET_NAN

  implicit none

  !Kind aliases.
  integer, parameter :: rk = C_DOUBLE
  integer, parameter :: sk = C_SIZE_T

  !Largest power of 2 of the largest number of the model of the type sk.
  integer(sk), parameter :: MaxPowerOfTwo = &
    int(ceiling(log(real(huge(1_sk), rk)) / log(2.0_rk)), sk)

  real(rk), parameter :: EpsRk = epsilon(1.0_rk)

  contains

  pure logical function IsPrime(Number)
    integer(sk), intent(in) :: Number

    integer(sk) :: i

    IsPrime = .false.
    if (Number <= 1_sk) return

    do i = 2_sk, floor(sqrt(real(Number, rk)), sk)
      if (modulo(Number, i) == 0_sk) return
    enddo

    IsPrime = .true.
  end function IsPrime

  pure integer(sk) function PowerFactor(Number, PrimeFactor)
    integer(sk), intent(in) :: Number
    integer(sk), intent(in) :: PrimeFactor

    integer(sk) :: Aux

    PowerFactor = 0_sk
    if (PrimeFactor < 2_sk) return

    Aux = Number
    do while (modulo(Aux, PrimeFactor) == 0_sk)
      Aux         = Aux / PrimeFactor
      PowerFactor = PowerFactor + 1_sk
    enddo
  end function PowerFactor

  module procedure EINT
#ifdef _OPENMP
    use, intrinsic :: OMP_LIB
#endif

    integer(sk) :: ArraySize
    integer(sk) :: LocalBase
    integer(sk) :: Power

    real(rk)    :: Work(MaxPowerOfTwo + 1_sk)
    integer(sk) :: SummandCount
    integer(sk) :: i, j, Index
    real(rk)    :: TrapezoidalSum

    ArraySize = size(Array, kind = sk)

    !Fast return.
    if (ArraySize <= 1_sk) then
      if (ArraySize == 1_sk) EINT = Array(1_sk)
      if (ArraySize == 0_sk) EINT = 0.0_rk
      return
    endif

    if (present(Base)) then
      if ((Base >= 2_sk) .and. (Base <= ArraySize - 1_sk)) then
        if (IsPrime(Base)) then
          LocalBase = Base
        else
          LocalBase = 2_sk
        endif
      else
        LocalBase = 2_sk
      endif
    else
      LocalBase = 2_sk
    endif

    Power = PowerFactor(ArraySize - 1_sk, LocalBase)

    !Compute the trapezoidal sums.
    do i = 1_sk, Power + 1_sk
      SummandCount   = &
        ((ArraySize - 1_sk) / LocalBase**(i - 1_sk)) + 1_sk
      TrapezoidalSum = Array(1) / 2.0_rk + Array(ArraySize) / 2.0_rk
      do j = 2_sk, SummandCount - 1_sk
        Index          = (LocalBase**(i - 1_sk)) * (j - 1_sk) + 1_sk
        TrapezoidalSum = TrapezoidalSum + Array(Index)
      enddo
      if (.not.IEEE_IS_FINITE(TrapezoidalSum)) then
        EINT = TrapezoidalSum
        return
      endif
      Work(Power + 2_sk - i) = TrapezoidalSum / real(SummandCount - 1_sk, rk)
    enddo

    !The extrapolation is the general driver at its quadrature specialization.
    EINT = ExtrapolationDriver(Work(1_sk : Power + 1_sk), &
                               real(LocalBase, rk), &
                               2.0_rk)
  end procedure EINT

  module procedure EINT_P
#ifdef _OPENMP
    use, intrinsic :: OMP_LIB
#endif

    integer(sk) :: ArraySize
    integer(sk) :: LocalBase
    integer(sk) :: Power

    real(rk)    :: Work(MaxPowerOfTwo + 1_sk)
    integer(sk) :: SummandCount
    integer(sk) :: i, j, Index
    real(rk)    :: TrapezoidalSum

    ArraySize = size(Array, kind = sk)

    !Fast return.
    if (ArraySize <= 1_sk) then
      if (ArraySize == 1_sk) EINT_P = Array(1_sk)
      if (ArraySize == 0_sk) EINT_P = 0.0_rk
      return
    endif

    if (present(Base)) then
      if ((Base >= 2_sk) .and. (Base <= ArraySize - 1_sk)) then
        if (IsPrime(Base)) then
          LocalBase = Base
        else
          LocalBase = 2_sk
        endif
      else
        LocalBase = 2_sk
      endif
    else
      LocalBase = 2_sk
    endif

    Power = PowerFactor(ArraySize - 1_sk, LocalBase)

    !Compute the trapezoidal sums.
    do i = 1_sk, Power + 1_sk
      SummandCount   = &
        ((ArraySize - 1_sk) / LocalBase**(i - 1_sk)) + 1_sk
      TrapezoidalSum = Array(1) / 2.0_rk + Array(ArraySize) / 2.0_rk
      !$OMP PARALLEL DO SIMD PRIVATE(j, Index) &
      !$OMP SHARED(SummandCount, LocalBase, i, Array) &
      !$OMP REDUCTION(+: TrapezoidalSum) if (.not.omp_in_parallel())
      do j = 2_sk, SummandCount - 1_sk
        Index          = (LocalBase**(i - 1_sk)) * (j - 1_sk) + 1_sk
        TrapezoidalSum = TrapezoidalSum + Array(Index)
      enddo
      !$OMP END PARALLEL DO SIMD
      if (.not.IEEE_IS_FINITE(TrapezoidalSum)) then
        EINT_P = TrapezoidalSum
        return
      endif
      Work(Power + 2_sk - i) = TrapezoidalSum / real(SummandCount - 1_sk, rk)
    enddo

    !The extrapolation is the general driver at its quadrature specialization.
    EINT_P = ExtrapolationDriver(Work(1_sk : Power + 1_sk), &
                                 real(LocalBase, rk), &
                                 2.0_rk)
  end procedure EINT_P

  module procedure ExtrapolationDriver
    integer(sk) :: ApproximationCount
    real(rk)    :: Beta
    real(rk)    :: BetaPower
    real(rk)    :: Entry
    integer(sk) :: i, j

    ExtrapolationDriver = 0.0_rk
    ApproximationCount  = size(Approximations, kind = sk)

    !Nothing to extrapolate.
    if (ApproximationCount == 0_sk) return

    ExtrapolationDriver = IEEE_VALUE(0.0_rk, IEEE_QUIET_NAN)

    !The ratio and the order of the model must describe a refinement.
    if (.not.IEEE_IS_FINITE(StepDivisor)) return
    if (StepDivisor <= EpsRk) return
    if (.not.IEEE_IS_FINITE(ExponentFactor)) return
    !Note: negative ExponentFactor allowed.
    if (abs(ExponentFactor) <= EpsRk) return

    Beta = StepDivisor**ExponentFactor
    if (.not.IEEE_IS_FINITE(Beta)) return
    if (Beta <= 0.0_rk) return
    if (abs(Beta - 1.0_rk) <= EpsRk) return

    if (any(.not.IEEE_IS_FINITE(Approximations))) return

    block
      real(rk) :: Work(ApproximationCount)

      Work = Approximations
      do i = 2_sk, ApproximationCount
        BetaPower = Beta**(i - 1_sk)
        !A power out of range leaves the answer NaN, like a rejection.
        if (.not.IEEE_IS_FINITE(BetaPower)) return
        if (BetaPower <= 0.0_rk) return

        do j = 1_sk, ApproximationCount - i + 1_sk
          Entry = Work(j)
          !Equal neighbours extrapolate to themselves: the formula would
          !round a constant sequence, and near HUGE it saturates.
          if ((Entry <= Work(j + 1_sk)) .and. &
              (Entry >= Work(j + 1_sk))) then
            Work(j) = Entry
            cycle
          endif
          !The middle form is stable near BetaPower = 1; if it overflows, the
          !direct or scaled form recovers a finite exact entry.
          if (BetaPower < 0.5_rk) then
            Work(j) = (Entry - BetaPower * Work(j + 1_sk)) / &
              (1.0_rk - BetaPower)
          elseif (BetaPower <= 2.0_rk) then
            Work(j) = Work(j + 1_sk) + &
              (Entry - Work(j + 1_sk)) / (1.0_rk - BetaPower)
            if (.not.IEEE_IS_FINITE(Work(j))) then
              if (BetaPower < 1.0_rk) then
                Work(j) = (Entry - BetaPower * Work(j + 1_sk)) / &
                  (1.0_rk - BetaPower)
              else
                Work(j) = (Entry / BetaPower - Work(j + 1_sk)) / &
                  (1.0_rk / BetaPower - 1.0_rk)
              endif
            endif
          else
            Work(j) = (Entry / BetaPower - Work(j + 1_sk)) / &
              (1.0_rk / BetaPower - 1.0_rk)
          endif
          !A non-finite table entry is returned as it is.
          if (.not.IEEE_IS_FINITE(Work(j))) then
            ExtrapolationDriver = Work(j)
            return
          endif
        enddo
      enddo

      ExtrapolationDriver = Work(1_sk)
    end block
  end procedure ExtrapolationDriver

end submodule EINT_F_Implementation

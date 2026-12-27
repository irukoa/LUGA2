#include "src/FOA/FunctionalOptimizationAlgorithms.M90"

submodule (FunctionalOptimizationAlgorithms) FOA_F_Implementation

  use, intrinsic :: IEEE_ARITHMETIC, only: IEEE_IS_FINITE, &
                                           IEEE_IS_NAN, &
                                           IEEE_QUIET_NAN, &
                                           IEEE_VALUE, &
                                           IEEE_POSITIVE_INF, &
                                           IEEE_NEGATIVE_INF

  implicit none

  real(C_DOUBLE), parameter :: InvGoldenRatio = (sqrt(5.0_C_DOUBLE) - 1.0_C_DOUBLE) / 2.0_C_DOUBLE
  real(C_DOUBLE), parameter :: CGolden        = (3.0_C_DOUBLE - sqrt(5.0_C_DOUBLE)) / 2.0_C_DOUBLE
  real(C_DOUBLE), parameter :: EpsDouble      = epsilon(0.0_C_DOUBLE)
  real(C_DOUBLE), parameter :: StepSigns(2)   = [1.0_C_DOUBLE, -1.0_C_DOUBLE]

  contains

  module procedure BisectionRootFinding
    procedure(ObjectiveFunctionInterface), pointer :: LocalObjective

    real(C_DOUBLE)    :: a(size(LeftPivot, KIND = C_SIZE_T)), &
                         b(size(LeftPivot, KIND = C_SIZE_T))
    real(C_DOUBLE)    :: fa, fb, fRoot
    integer(C_SIZE_T) :: i

    Result    = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    Converged = .false.

    if (size(LeftPivot,  KIND = C_SIZE_T) /= &
        size(RightPivot, KIND = C_SIZE_T)) return

    !Nothing was asked of the search, so there is nothing it could fail.
    if (size(LeftPivot,  KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (.not.associated(ObjectiveFunction)) return
    LocalObjective => ObjectiveFunction

    if (Tolerance < 0.0_C_DOUBLE) return
    if (IEEE_IS_NAN(Tolerance)) return
    if (MaxIterations <= 0_C_SIZE_T) return

    if (any(.not.IEEE_IS_FINITE(LeftPivot))) return
    if (any(.not.IEEE_IS_FINITE(RightPivot))) return

    a = LeftPivot
    b = RightPivot

    if (present(UserContext)) then
      fa = LocalObjective(EvaluationPoint = a, &
                          UserContext = UserContext)
      fb = LocalObjective(EvaluationPoint = b, &
                          UserContext = UserContext)
    else
      fa = LocalObjective(EvaluationPoint = a)
      fb = LocalObjective(EvaluationPoint = b)
    endif

    if (abs(fa) <= 0.0_C_DOUBLE) then
      Result    = a
      Converged = .true.
      return
    endif

    if (abs(fb) <= 0.0_C_DOUBLE) then
      Result    = b
      Converged = .true.
      return
    endif

    if (IEEE_IS_NAN(fa) .or. IEEE_IS_NAN(fb)) return
    if ((fa < 0.0_C_DOUBLE) .eqv. (fb < 0.0_C_DOUBLE)) return

    do i = 1_C_SIZE_T, MaxIterations
      !Half of each end is summed separately, so the midpoint cannot overflow
      !even when the bracket nearly fills the range of the type.
      Result = a / 2.0_C_DOUBLE + b / 2.0_C_DOUBLE

      !The two ends are adjacent representable values,
      !no point lies strictly between them, and
      !the last estimate is the answer.
      if (all(Result <= min(a, b) .or. Result >= max(a, b))) then
        Converged = .true.
        return
      endif

      if (present(UserContext)) then
        fRoot = LocalObjective(EvaluationPoint = Result, &
                               UserContext = UserContext)
      else
        fRoot = LocalObjective(EvaluationPoint = Result)
      endif

      if (IEEE_IS_NAN(fRoot)) then
        Result = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
        return
      endif

      if (abs(fRoot) <= Tolerance) then
        Converged = .true.
        return
      endif

      if ((fRoot < 0.0_C_DOUBLE) .eqv. (fa < 0.0_C_DOUBLE)) then
        a  = Result
        fa = fRoot
      else
        b = Result
      endif
    enddo

  end procedure BisectionRootFinding

  module procedure GoldenSectionMinimization
    procedure(ObjectiveFunctionInterface), pointer :: LocalObjective

    real(C_DOUBLE)    :: a(size(LeftPivot, KIND = C_SIZE_T)), &
                         b(size(LeftPivot, KIND = C_SIZE_T))
    real(C_DOUBLE)    :: fa, fb, aT, bT, t
    real(C_DOUBLE)    :: Width, HalfScale, lo, hi
    logical           :: Exhausted
    integer(C_SIZE_T) :: i

    Result    = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    Converged = .false.

    if (size(LeftPivot,  KIND = C_SIZE_T) /= &
        size(RightPivot, KIND = C_SIZE_T)) return

    !Nothing was asked of the search, so there is nothing it could fail.
    if (size(LeftPivot, KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (.not.associated(ObjectiveFunction)) return
    LocalObjective => ObjectiveFunction

    if (Tolerance < 0.0_C_DOUBLE) return
    if (IEEE_IS_NAN(Tolerance)) return
    if (MaxIterations <= 0_C_SIZE_T) return

    if (any(.not.IEEE_IS_FINITE(LeftPivot))) return
    if (any(.not.IEEE_IS_FINITE(RightPivot))) return

    !Half of the length: halving the ends keeps a segment wider than the range
    !of the type measurable, and the stopping tests compare the width with
    !Tolerance through this half instead of doubling it back.
    HalfScale = maxval(abs(LeftPivot / 2.0_C_DOUBLE - &
                           RightPivot / 2.0_C_DOUBLE))

    lo    = 0.0_C_DOUBLE
    hi    = 1.0_C_DOUBLE
    Width = 1.0_C_DOUBLE

    Exhausted = (Width * HalfScale <= Tolerance / 2.0_C_DOUBLE)

    if (.not.Exhausted) then
      aT = hi - InvGoldenRatio * Width
      bT = lo + InvGoldenRatio * Width

      a  = (1.0_C_DOUBLE - aT) * LeftPivot + aT * RightPivot
      b  = (1.0_C_DOUBLE - bT) * LeftPivot + bT * RightPivot

      Exhausted = all(abs(a - b) <= 0.0_C_DOUBLE)

      if (.not.Exhausted) then
        if (present(UserContext)) then
          fa = LocalObjective(EvaluationPoint = a, &
                              UserContext = UserContext)
          fb = LocalObjective(EvaluationPoint = b, &
                              UserContext = UserContext)
        else
          fa = LocalObjective(EvaluationPoint = a)
          fb = LocalObjective(EvaluationPoint = b)
        endif

        if (IEEE_IS_NAN(fa) .or. IEEE_IS_NAN(fb)) return
      endif
    endif

    do i = 1_C_SIZE_T, MaxIterations
      if (Exhausted) then
        Converged = .true.
        exit
      endif

      Width = hi - lo
      if (Width * HalfScale <= Tolerance / 2.0_C_DOUBLE) then
        Converged = .true.
        exit
      endif

      if (fa < fb) then
        hi = bT
        bT = aT
        b  = a
        fb = fa

        Width = hi - lo
        aT    = hi - InvGoldenRatio * Width
        a     = (1.0_C_DOUBLE - aT) * LeftPivot + aT * RightPivot

        Exhausted = all(abs(a - b) <= 0.0_C_DOUBLE)
        if (Exhausted) then
          Converged = .true.
          exit
        endif

        if (present(UserContext)) then
          fa = LocalObjective(EvaluationPoint = a, &
                              UserContext = UserContext)
        else
          fa = LocalObjective(EvaluationPoint = a)
        endif

        if (IEEE_IS_NAN(fa)) return
      else
        lo = aT
        aT = bT
        a  = b
        fa = fb

        Width = hi - lo
        bT    = lo + InvGoldenRatio * Width
        b     = (1.0_C_DOUBLE - bT) * LeftPivot + bT * RightPivot

        Exhausted = all(abs(b - a) <= 0.0_C_DOUBLE)
        if (Exhausted) then
          Converged = .true.
          exit
        endif

        if (present(UserContext)) then
          fb = LocalObjective(EvaluationPoint = b, &
                              UserContext = UserContext)
        else
          fb = LocalObjective(EvaluationPoint = b)
        endif

        if (IEEE_IS_NAN(fb)) return
      endif
    enddo

    t       = (lo + hi) / 2.0_C_DOUBLE
    Result  = (1.0_C_DOUBLE - t) * LeftPivot + t * RightPivot

  end procedure GoldenSectionMinimization

  module procedure BrentRootFinding
    procedure(ObjectiveFunctionInterface), pointer :: LocalObjective

    real(C_DOUBLE)    :: a(size(LeftPivot, KIND = C_SIZE_T)), &
                         b(size(LeftPivot, KIND = C_SIZE_T)), &
                         c(size(LeftPivot, KIND = C_SIZE_T))
    real(C_DOUBLE)    :: fa, fb, fc
    real(C_DOUBLE)    :: d, e, min1, min2, p, q, r, s
    real(C_DOUBLE)    :: ta, tb, tc, Tol1, xm
    integer(C_SIZE_T) :: i

    Result    = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    Converged = .false.

    if (size(LeftPivot,  KIND = C_SIZE_T) /= &
        size(RightPivot, KIND = C_SIZE_T)) return

    !Nothing was asked of the search, so there is nothing it could fail.
    if (size(LeftPivot, KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (.not.associated(ObjectiveFunction)) return
    LocalObjective => ObjectiveFunction

    if (Tolerance < 0.0_C_DOUBLE) return
    if (IEEE_IS_NAN(Tolerance)) return
    if (MaxIterations <= 0_C_SIZE_T) return

    if (any(.not.IEEE_IS_FINITE(LeftPivot))) return
    if (any(.not.IEEE_IS_FINITE(RightPivot))) return

    a = LeftPivot
    b = RightPivot

    if (present(UserContext)) then
      fa = LocalObjective(EvaluationPoint = a, &
                          UserContext = UserContext)
      fb = LocalObjective(EvaluationPoint = b, &
                          UserContext = UserContext)
    else
      fa = LocalObjective(EvaluationPoint = a)
      fb = LocalObjective(EvaluationPoint = b)
    endif

    if (abs(fa) <= 0.0_C_DOUBLE) then
      Result    = a
      Converged = .true.
      return
    endif

    if (abs(fb) <= 0.0_C_DOUBLE) then
      Result    = b
      Converged = .true.
      return
    endif

    if (IEEE_IS_NAN(fa) .or. IEEE_IS_NAN(fb)) return
    if ((fa < 0.0_C_DOUBLE) .eqv. (fb < 0.0_C_DOUBLE)) return

    !The bracket is kept in the parameter of the segment, between ta and tc,
    !with b the estimate at tb. The first estimate is the right pivot, and the
    !loop opens with the change of sign which places c at the other one.
    ta = 0.0_C_DOUBLE
    tb = 1.0_C_DOUBLE
    tc = tb
    c  = b
    fc = fb

    d = tb - ta
    e = d

    do i = 1_C_SIZE_T, MaxIterations
      !The bracket is the pair of the two most recent estimates: when they lie
      !on the same side of zero, the older end is dropped in favour of a.
      if ((fb < 0.0_C_DOUBLE) .eqv. (fc < 0.0_C_DOUBLE)) then
        tc = ta
        c  = a
        fc = fa
        d  = tb - ta
        e  = d
      endif

      !The estimate with the smaller value moves to b, so that the
      !interpolation runs from it towards the other end of the bracket.
      if (abs(fc) < abs(fb)) then
        ta = tb
        tb = tc
        tc = ta

        a  = b
        b  = c
        c  = a

        fa = fb
        fb = fc
        fc = fa
      endif

      !Tol1 is the spacing of the type around the estimate: half a bracket
      !below it cannot be split any further.
      Tol1 = 2.0_C_DOUBLE * EpsDouble * abs(tb)
      xm   = 0.5_C_DOUBLE * (tc - tb)

      if (abs(xm) <= Tol1) then
        Converged = .true.
        exit
      endif

      !The step is the inverse quadratic interpolation through the three most
      !recent estimates, or the secant through the two most recent ones when
      !the first and the third coincide. It is replaced by bisection whenever
      !it falls outside the bracket or is not shorter than the step which
      !produced a, so a bracket which shrinks too slowly is halved.
      if (abs(e) >= Tol1 .and. abs(fa) > abs(fb)) then
        s = fb / fa

        if (abs(ta - tc) <= 0.0_C_DOUBLE) then
          p = 2.0_C_DOUBLE * xm * s
          q = 1.0_C_DOUBLE - s
        else
          q = fa / fc
          r = fb / fc

          p = s * (2.0_C_DOUBLE * xm * q * (q - r) - &
                   (tb - ta) * (r - 1.0_C_DOUBLE))
          q = (q - 1.0_C_DOUBLE) * (r - 1.0_C_DOUBLE) * &
            (s - 1.0_C_DOUBLE)
        endif

        if (p > 0.0_C_DOUBLE) q = -q
        p    = abs(p)
        min1 = 3.0_C_DOUBLE * xm * q - abs(Tol1 * q)
        min2 = abs(e * q)

        if (2.0_C_DOUBLE * p < min(min1, min2)) then
          e = d
          d = p / q
        else
          d = xm
          e = d
        endif
      else
        d = xm
        e = d
      endif

      ta = tb
      a  = b
      fa = fb

      !A step which does not clear Tol1 is replaced by Tol1 itself: at the
      !resolution of the parameter a shorter step is lost in the rounding.
      if (abs(d) > Tol1) then
        tb = tb + d
      else
        tb = tb + sign(Tol1, xm)
      endif

      b = (1.0_C_DOUBLE - tb) * LeftPivot + tb * RightPivot

      if (present(UserContext)) then
        fb = LocalObjective(EvaluationPoint = b, &
                            UserContext = UserContext)
      else
        fb = LocalObjective(EvaluationPoint = b)
      endif

      if (IEEE_IS_NAN(fb)) then
        Result = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
        return
      endif

      if (abs(fb) <= Tolerance) then
        Result    = b
        Converged = .true.
        return
      endif
    enddo

    Result = b

  end procedure BrentRootFinding

  module procedure BrentMinimization
    procedure(ObjectiveFunctionInterface), pointer :: LocalObjective

    real(C_DOUBLE)    :: a(size(LeftPivot, KIND = C_SIZE_T)), &
                         Trial(size(LeftPivot, KIND = C_SIZE_T))
    real(C_DOUBLE)    :: fu, fv, fw, fx
    real(C_DOUBLE)    :: Center, d, e, etemp, lo, hi, p, q, r
    real(C_DOUBLE)    :: HalfScale, ToleranceT, u, v, w, Width, x
    integer(C_SIZE_T) :: i
    logical           :: Exhausted, Parabolic

    Result    = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    Converged = .false.

    if (size(LeftPivot,  KIND = C_SIZE_T) /= &
        size(RightPivot, KIND = C_SIZE_T)) return

    !Nothing was asked of the search, so there is nothing it could fail.
    if (size(LeftPivot, KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (.not.associated(ObjectiveFunction)) return
    LocalObjective => ObjectiveFunction

    if (Tolerance < 0.0_C_DOUBLE) return
    if (IEEE_IS_NAN(Tolerance)) return
    if (MaxIterations <= 0_C_SIZE_T) return

    if (any(.not.IEEE_IS_FINITE(LeftPivot))) return
    if (any(.not.IEEE_IS_FINITE(RightPivot))) return

    !Half of the length: halving the ends keeps a segment wider than the range
    !of the type measurable, and the stopping tests compare the width with
    !Tolerance through this half instead of doubling it back.
    HalfScale = maxval(abs(LeftPivot / 2.0_C_DOUBLE - &
                           RightPivot / 2.0_C_DOUBLE))

    lo    = 0.0_C_DOUBLE
    hi    = 1.0_C_DOUBLE
    Width = 1.0_C_DOUBLE

    !The best estimate and the two points which precede it, all three at the
    !midpoint of the segment: the vertex of their parabola is the midpoint
    !again, so the first step is a golden-section one.
    x = (lo + hi) / 2.0_C_DOUBLE
    w = x
    v = x

    Exhausted = (Width * HalfScale <= Tolerance)

    if (.not.Exhausted) then
      a = (1.0_C_DOUBLE - x) * LeftPivot + x * RightPivot

      if (present(UserContext)) then
        fx = LocalObjective(EvaluationPoint = a, &
                            UserContext = UserContext)
      else
        fx = LocalObjective(EvaluationPoint = a)
      endif

      if (IEEE_IS_NAN(fx)) return
      fw = fx
      fv = fx
    endif

    !The tolerance in the parameter of the segment. A call which reaches this
    !point has a half-length above the tolerance, so half the tolerance over
    !it is a number of [0, 0.5) and cannot overflow.
    ToleranceT = 0.0_C_DOUBLE
    if (.not.Exhausted) ToleranceT = Tolerance / 2.0_C_DOUBLE / HalfScale

    d = 0.0_C_DOUBLE
    e = 0.0_C_DOUBLE

    do i = 1_C_SIZE_T, MaxIterations
      if (Exhausted) then
        Converged = .true.
        exit
      endif

      Center = (lo + hi) / 2.0_C_DOUBLE
      Width  = hi - lo

      if (Width * HalfScale <= Tolerance) then
        Converged = .true.
        exit
      endif

      !The step is the vertex of the parabola through (x, fx), (w, fw) and
      !(v, fv) when that vertex lies inside the bracket and is closer to x
      !than the step which produced w; a vertex on an end of the bracket or on
      !x itself is rejected like one outside it. Otherwise it is the
      !golden-section step towards the larger part of the bracket.
      Parabolic = .false.

      if (abs(e) > ToleranceT) then
        r     = (x - w) * (fx - fv)
        q     = (x - v) * (fx - fw)
        p     = (x - v) * q - (x - w) * r
        q     = 2.0_C_DOUBLE * (q - r)
        if (q > 0.0_C_DOUBLE) p = -p
        q     = abs(q)
        etemp = e
        e     = d

        if (.not.(IEEE_IS_NAN(p) .or. IEEE_IS_NAN(q) .or. &
                  abs(p) >= abs(0.5_C_DOUBLE * q * etemp) .or. &
                  p <= q * (lo - x) .or. &
                  p >= q * (hi - x))) then
          Parabolic = .true.
          d         = p / q
          u         = x + d

          !A parabolic step which lands next to an end of the bracket is
          !replaced by the smallest step worth taking, away from that end.
          if (u - lo < 2.0_C_DOUBLE * ToleranceT .or. &
              hi - u < 2.0_C_DOUBLE * ToleranceT) then
            d = sign(ToleranceT, Center - x)
          endif
        endif
      endif

      if (.not.Parabolic) then
        if (x >= Center) then
          e = lo - x
        else
          e = hi - x
        endif
        d = CGolden * e
      endif

      if (abs(d) >= ToleranceT) then
        u = x + d
      else
        u = x + sign(ToleranceT, d)
      endif

      !A parabolic step which still lands on an end of the bracket, or does
      !not move the estimate, is rejected like one outside it: a golden-section
      !step can move while the bracket is wider than the resolution of x.
      if (Parabolic .and. (u - lo <= 0.0_C_DOUBLE .or. &
                           hi - u <= 0.0_C_DOUBLE .or. &
                           abs(u - x) <= 0.0_C_DOUBLE)) then
        if (x >= Center) then
          e = lo - x
        else
          e = hi - x
        endif
        d = CGolden * e

        if (abs(d) >= ToleranceT) then
          u = x + d
        else
          u = x + sign(ToleranceT, d)
        endif
      endif

      !A golden-section step can land on an end of the bracket or on the
      !estimate while the bracket still holds an interior representable point.
      !Clamp it to the nearest interior point; only a bracket whose only
      !interior point is x is at the resolution of the type, and then the
      !search has converged. The estimate is strictly inside the bracket, so
      !when it is left of the midpoint its successor is still inside it.
      if (u - lo <= 0.0_C_DOUBLE .or. hi - u <= 0.0_C_DOUBLE .or. &
          abs(u - x) <= 0.0_C_DOUBLE) then
        if (x >= Center) then
          u = nearest(x, -1.0_C_DOUBLE)
          if (u - lo <= 0.0_C_DOUBLE) u = nearest(x, 1.0_C_DOUBLE)
        else
          u = nearest(x, 1.0_C_DOUBLE)
        endif

        if (u - lo <= 0.0_C_DOUBLE .or. hi - u <= 0.0_C_DOUBLE) then
          Converged = .true.
          exit
        endif
      endif

      Trial = (1.0_C_DOUBLE - u) * LeftPivot + u * RightPivot

      if (present(UserContext)) then
        fu = LocalObjective(EvaluationPoint = Trial, &
                            UserContext = UserContext)
      else
        fu = LocalObjective(EvaluationPoint = Trial)
      endif

      if (IEEE_IS_NAN(fu)) return

      if (fu <= fx) then
        if (u >= x) then
          lo = x
        else
          hi = x
        endif

        v  = w
        w  = x
        x  = u
        fv = fw
        fw = fx
        fx = fu
      else
        if (u < x) then
          lo = u
        else
          hi = u
        endif

        if (fu <= fw .or. abs(w - x) <= 0.0_C_DOUBLE) then
          v  = w
          w  = u
          fv = fw
          fw = fu
        elseif (fu <= fv .or. &
                abs(v - x) <= 0.0_C_DOUBLE .or. &
                abs(v - w) <= 0.0_C_DOUBLE) then
          v  = u
          fv = fu
        endif
      endif
    enddo

    Result = (1.0_C_DOUBLE - x) * LeftPivot + x * RightPivot

  end procedure BrentMinimization

  !Implements the R^n-generalized Liang-Barsky algorithm.
  !Internal use only.
  pure subroutine RnLineIntersectionWithRnHyperrectangle(Dimension, &
                                                         LowerBounds, &
                                                         UpperBounds, &
                                                         Point, &
                                                         Slope, &
                                                         MinParam, &
                                                         MaxParam)
    integer(C_SIZE_T), intent(in)  :: Dimension
    real(C_DOUBLE),    intent(in)  :: LowerBounds(Dimension), &
                                      UpperBounds(Dimension), &
                                      Point(Dimension), &
                                      Slope(Dimension)
    real(C_DOUBLE),    intent(out) :: MinParam, &
                                      MaxParam

    real(C_DOUBLE)    :: vL, vU
    integer(C_SIZE_T) :: i

    MinParam = IEEE_VALUE(MinParam, IEEE_NEGATIVE_INF)
    MaxParam = IEEE_VALUE(MaxParam, IEEE_POSITIVE_INF)

    do i = 1_C_SIZE_T, Dimension
      if (abs(Slope(i)) > EpsDouble) then
        vL       = (LowerBounds(i) - Point(i)) / Slope(i)
        vU       = (UpperBounds(i) - Point(i)) / Slope(i)
        MinParam = max(MinParam, min(vL, vU))
        MaxParam = min(MaxParam, max(vL, vU))
      endif
    enddo

  end subroutine RnLineIntersectionWithRnHyperrectangle

  !The point at parameter Param along the line through Point with direction
  !Slope, clipped to the box. A coordinate the line does not move along has no
  !parameter along it, and an infinite one times its zero slope would be a NaN
  !there, so it keeps Point, which is a point of the box.
  pure function ClippedPoint(Point, Slope, Param, LowerBounds, UpperBounds) &
    result(Pivot)
    real(C_DOUBLE), intent(in) :: Point(:), &
                                  Slope(:), &
                                  Param, &
                                  LowerBounds(:), &
                                  UpperBounds(:)

    real(C_DOUBLE) :: Pivot(size(Point, KIND = C_SIZE_T))

    integer(C_SIZE_T) :: i

    do i = 1_C_SIZE_T, size(Point, KIND = C_SIZE_T)
      if (abs(Slope(i)) > 0.0_C_DOUBLE) then
        Pivot(i) = min(max(Point(i) + Param * Slope(i), LowerBounds(i)), &
                       UpperBounds(i))
      else
        Pivot(i) = Point(i)
      endif
    enddo

  end function ClippedPoint

  module procedure PowellMinimization
    integer(C_SIZE_T) :: Dimension, i, j, MaxDecreaseIndex

    procedure(ObjectiveFunctionInterface), pointer :: LocalObjective
    procedure(MinimizationProcedureInterface),      pointer :: LocalMinimizer

    real(C_DOUBLE) :: MinimizerTolerance

    real(C_DOUBLE) :: Directions(size(LowerBounds, KIND = C_SIZE_T), &
                                 size(LowerBounds, KIND = C_SIZE_T)), &
                      Estimate(size(LowerBounds, KIND = C_SIZE_T)), &
                      SweepStart(size(LowerBounds, KIND = C_SIZE_T)), &
                      LeftPivot(size(LowerBounds, KIND = C_SIZE_T)), &
                      RightPivot(size(LowerBounds, KIND = C_SIZE_T)), &
                      SegmentMinimum(size(LowerBounds, KIND = C_SIZE_T)), &
                      Displacement(size(LowerBounds, KIND = C_SIZE_T)), &
                      ConjugateDirection(size(LowerBounds, KIND = C_SIZE_T)), &
                      ExtrapolatedPoint(size(LowerBounds, KIND = C_SIZE_T))

    real(C_DOUBLE) :: fStart, MaxDecrease, fEstimate, &
                      MinParam, MaxParam, fCandidate, &
                      Decrease, DisplacementNorm, &
                      fExtrapolated, ExtrapolationTest

    logical :: MinimizerConverged

    Result    = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    Converged = .false.

    Dimension = size(LowerBounds, KIND = C_SIZE_T)

    if (size(LowerBounds, KIND = C_SIZE_T) /= &
        size(UpperBounds, KIND = C_SIZE_T)) return

    !Nothing was asked of the search, so there is nothing it could fail.
    if (size(LowerBounds, KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (.not.associated(ObjectiveFunction)) return
    LocalObjective => ObjectiveFunction

    if (.not.associated(MinimizationProcedure)) return
    LocalMinimizer => MinimizationProcedure

    if (Tolerance < 0.0_C_DOUBLE) return
    if (IEEE_IS_NAN(Tolerance)) return
    if (MaxIterations <= 0_C_SIZE_T) return
    if (MinimizerMaxIterations <= 0_C_SIZE_T) return

    if (any(.not.IEEE_IS_FINITE(LowerBounds))) return
    if (any(.not.IEEE_IS_FINITE(UpperBounds))) return

    if (any(LowerBounds > UpperBounds)) return

    MinimizerTolerance = 0.1_C_DOUBLE * Tolerance

    !The direction set starts as the axes of R^n.
    Directions = 0.0_C_DOUBLE
    do i = 1_C_SIZE_T, Dimension
      Directions(i, i) = 1.0_C_DOUBLE
    enddo

    Estimate = (0.5_C_DOUBLE * LowerBounds) + (0.5_C_DOUBLE * UpperBounds)

    if (present(UserContext)) then
      fEstimate = LocalObjective(EvaluationPoint = Estimate, &
                                 UserContext = UserContext)
    else
      fEstimate = LocalObjective(EvaluationPoint = Estimate)
    endif

    if (IEEE_IS_NAN(fEstimate)) return

    do i = 1_C_SIZE_T, MaxIterations

      fStart = fEstimate

      MaxDecrease      = 0.0_C_DOUBLE
      MaxDecreaseIndex = 0_C_SIZE_T

      SweepStart = Estimate

      do j = 1_C_SIZE_T, Dimension

        call RnLineIntersectionWithRnHyperrectangle(Dimension, &
                                                    LowerBounds, &
                                                    UpperBounds, &
                                                    Estimate, &
                                                    Directions(:, j), &
                                                    MinParam, &
                                                    MaxParam)

        LeftPivot  = ClippedPoint(Estimate, Directions(:, j), MinParam, LowerBounds, UpperBounds)
        RightPivot = ClippedPoint(Estimate, Directions(:, j), MaxParam, LowerBounds, UpperBounds)

        if (present(UserContext)) then
          SegmentMinimum = LocalMinimizer(LeftPivot = LeftPivot, &
                                          RightPivot = RightPivot, &
                                          ObjectiveFunction = LocalObjective, &
                                          MaxIterations = MinimizerMaxIterations, &
                                          Tolerance = MinimizerTolerance, &
                                          UserContext = UserContext, &
                                          Converged = MinimizerConverged)
        else
          SegmentMinimum = LocalMinimizer(LeftPivot = LeftPivot, &
                                          RightPivot = RightPivot, &
                                          ObjectiveFunction = LocalObjective, &
                                          MaxIterations = MinimizerMaxIterations, &
                                          Tolerance = MinimizerTolerance, &
                                          Converged = MinimizerConverged)
        endif

        if (any(IEEE_IS_NAN(SegmentMinimum))) return

        if (present(UserContext)) then
          fCandidate = LocalObjective(EvaluationPoint = SegmentMinimum, UserContext = UserContext)
        else
          fCandidate = LocalObjective(EvaluationPoint = SegmentMinimum)
        endif

        if (IEEE_IS_NAN(fCandidate)) return

        !The direction which decreased the objective the most is the one
        !the extrapolation test may replace.
        Decrease = fEstimate - fCandidate
        if (Decrease > MaxDecrease) then
          MaxDecrease      = Decrease
          MaxDecreaseIndex = j
        endif

        Estimate  = SegmentMinimum
        fEstimate = fCandidate

      enddo

      !The displacement of a sweep, normalized, is the candidate conjugate
      !direction. It is formed from halved coordinates, so that a sweep across a
      !box wider than the range of the type still leaves one, and the norm of
      !what is stored here is doubled for that reason.
      Displacement     = 0.5_C_DOUBLE * Estimate - 0.5_C_DOUBLE * SweepStart
      DisplacementNorm = 2.0_C_DOUBLE * norm2(Displacement)

      !A zero norm divides nothing: it is the exact answer when the sweep did
      !not move at all.
      if (DisplacementNorm <= Tolerance) then
        Result    = Estimate
        Converged = .true.
        return
      endif

      !The largest component divides, not the norm: a displacement whose norm is
      !beyond the range of the type is still a direction, where the displacement
      !divided by its own norm would be a vector of zeros. Components of
      !magnitude at most one keep the clipping and the slope test conditioned.
      ConjugateDirection = Displacement / maxval(abs(Displacement))

      !The extrapolation test of Powell: the candidate direction is accepted
      !only when the extrapolated point improves on the start of the sweep and
      !the decrease it promises is worth replacing the best direction. The
      !point is the estimate stepped by twice the displacement and clamped, so
      !the objective is never evaluated outside the box and the estimate itself
      !is never doubled.
      ExtrapolatedPoint = min(max(Estimate + 2.0_C_DOUBLE * Displacement, &
                                  LowerBounds), &
                              UpperBounds)

      if (present(UserContext)) then
        fExtrapolated = LocalObjective(EvaluationPoint = ExtrapolatedPoint, UserContext = UserContext)
      else
        fExtrapolated = LocalObjective(EvaluationPoint = ExtrapolatedPoint)
      endif

      if (IEEE_IS_NAN(fExtrapolated)) return

      if (MaxDecreaseIndex >= 1_C_SIZE_T .and. MaxDecrease > 0.0_C_DOUBLE) then

        ExtrapolationTest = 2.0_C_DOUBLE * (fStart - 2.0_C_DOUBLE * fEstimate + fExtrapolated) * &
          (fStart - fEstimate - MaxDecrease)**2 - &
          MaxDecrease * (fStart - fExtrapolated)**2

        if (fExtrapolated < fStart .and. ExtrapolationTest < 0.0_C_DOUBLE) then

          !The accepted direction is minimized along before it joins the set.
          call RnLineIntersectionWithRnHyperrectangle(Dimension, &
                                                      LowerBounds, &
                                                      UpperBounds, &
                                                      Estimate, &
                                                      ConjugateDirection, &
                                                      MinParam, &
                                                      MaxParam)

          LeftPivot  = ClippedPoint(Estimate, ConjugateDirection, MinParam, LowerBounds, UpperBounds)
          RightPivot = ClippedPoint(Estimate, ConjugateDirection, MaxParam, LowerBounds, UpperBounds)

          if (present(UserContext)) then
            SegmentMinimum = LocalMinimizer(LeftPivot = LeftPivot, &
                                            RightPivot = RightPivot, &
                                            ObjectiveFunction = LocalObjective, &
                                            MaxIterations = MinimizerMaxIterations, &
                                            Tolerance = MinimizerTolerance, &
                                            UserContext = UserContext, &
                                            Converged = MinimizerConverged)
          else
            SegmentMinimum = LocalMinimizer(LeftPivot = LeftPivot, &
                                            RightPivot = RightPivot, &
                                            ObjectiveFunction = LocalObjective, &
                                            MaxIterations = MinimizerMaxIterations, &
                                            Tolerance = MinimizerTolerance, &
                                            Converged = MinimizerConverged)
          endif

          if (any(IEEE_IS_NAN(SegmentMinimum))) return

          if (present(UserContext)) then
            fCandidate = LocalObjective(EvaluationPoint = SegmentMinimum, UserContext = UserContext)
          else
            fCandidate = LocalObjective(EvaluationPoint = SegmentMinimum)
          endif

          if (IEEE_IS_NAN(fCandidate)) return

          Estimate  = SegmentMinimum
          fEstimate = fCandidate

          Directions(:, MaxDecreaseIndex) = ConjugateDirection

        endif

      endif

    enddo

    Result = Estimate

  end procedure PowellMinimization

  module procedure MadsMinimization
    integer(C_SIZE_T) :: Dimension, Iteration, j, i
    integer(C_SIZE_T) :: Bases(size(LowerBounds, KIND = C_SIZE_T))

    procedure(ObjectiveFunctionInterface), pointer :: LocalObjective

    real(C_DOUBLE) :: Estimate(size(LowerBounds, KIND = C_SIZE_T)), &
                      Candidate(size(LowerBounds, KIND = C_SIZE_T)), &
                      Direction(size(LowerBounds, KIND = C_SIZE_T)), &
                      Vector(size(LowerBounds, KIND = C_SIZE_T)), &
                      Frame(size(LowerBounds, KIND = C_SIZE_T), &
                            size(LowerBounds, KIND = C_SIZE_T))

    real(C_DOUBLE) :: fEstimate, StepSize, MeshSize, Scale, fCandidate, Norm

    logical :: Improved, Moved, Undefined

    Result    = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    Converged = .false.

    Dimension = size(LowerBounds, KIND = C_SIZE_T)

    if (size(LowerBounds, KIND = C_SIZE_T) /= &
        size(UpperBounds, KIND = C_SIZE_T)) return

    !Nothing was asked of the search, so there is nothing it could fail.
    if (size(LowerBounds, KIND = C_SIZE_T) == 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (.not.associated(ObjectiveFunction)) return
    LocalObjective => ObjectiveFunction

    if (Tolerance < 0.0_C_DOUBLE) return
    if (IEEE_IS_NAN(Tolerance)) return
    if (MaxIterations <= 0_C_SIZE_T) return

    if (any(.not.IEEE_IS_FINITE(LowerBounds))) return
    if (any(.not.IEEE_IS_FINITE(UpperBounds))) return

    if (any(LowerBounds > UpperBounds)) return

    !The estimate starts at the midpoint of the box, and the poll size, the
    !length of the moves the poll tries, at half of its widest component.
    Estimate = (0.5_C_DOUBLE * LowerBounds) + (0.5_C_DOUBLE * UpperBounds)
    StepSize = maxval((0.5_C_DOUBLE * UpperBounds) - &
                      (0.5_C_DOUBLE * LowerBounds))

    if (present(UserContext)) then
      fEstimate = LocalObjective(EvaluationPoint = Estimate, &
                                 UserContext = UserContext)
    else
      fEstimate = LocalObjective(EvaluationPoint = Estimate)
    endif

    if (IEEE_IS_NAN(fEstimate)) return

    !The bases of the Halton sequence which turns the frame: the first primes,
    !so that its points are equidistributed whatever the dimension is.
    do j = 1_C_SIZE_T, Dimension
      Bases(j) = NthPrime(j)
    enddo

    Undefined = .false.

    do Iteration = 1_C_SIZE_T, MaxIterations

      !A poll size no longer than Tolerance is not worth a trial point.
      if (StepSize <= Tolerance) then
        Converged = .true.
        exit
      endif

      Improved = .false.
      Moved    = .false.

      !The lattice the trial points are snapped to: as coarse as the move while
      !the move is longer than one, and its square below that, where it is far
      !finer than the move.
      MeshSize = min(StepSize, StepSize * StepSize)
      if (abs(MeshSize) <= 0.0_C_DOUBLE) MeshSize = StepSize

      if (Dimension > 1_C_SIZE_T) then

        do j = 1_C_SIZE_T, Dimension
          Vector(j) = 2.0_C_DOUBLE * HaltonValue(Iteration, Bases(j))
        enddo

        !The Halton point read on (-1, 1): with
        !v = u + sign(u1) |u| e1, the matrix I - 2 v v^T / (v^T v) is
        !orthogonal, and its columns are the frame.
        Vector = Vector - 1.0_C_DOUBLE

        Norm      = norm2(Vector)
        Vector(1) = Vector(1) + sign(Norm, Vector(1))
        Norm      = dot_product(Vector, Vector)

        do j = 1_C_SIZE_T, Dimension
          Direction    = (-2.0_C_DOUBLE * Vector(j) / Norm) * Vector
          Direction(j) = Direction(j) + 1.0_C_DOUBLE
          Frame(:, j)  = Direction
        enddo

      endif

      !The poll: the axes of R^n, in both senses, one axis at a time.
      do j = 1_C_SIZE_T, Dimension
        do i = 1_C_SIZE_T, 2_C_SIZE_T

          Direction    = 0.0_C_DOUBLE
          Direction(j) = StepSigns(i)

          call Poll(Direction)
          if (Improved .or. Undefined) exit

        enddo
        if (Improved .or. Undefined) exit
      enddo

      !The poll continues with the frame, column by column.
      if ((.not.Improved) .and. (.not.Undefined) .and. &
          (Dimension > 1_C_SIZE_T)) then

        do j = 1_C_SIZE_T, Dimension
          do i = 1_C_SIZE_T, 2_C_SIZE_T

            Direction = StepSigns(i) * Frame(:, j)

            call Poll(Direction)
            if (Improved .or. Undefined) exit

          enddo
          if (Improved .or. Undefined) exit
        enddo

      endif

      if (Undefined) return

      if (.not.Improved) then

        !A poll which failed refines the step, and with it the mesh.
        StepSize = 0.5_C_DOUBLE * StepSize

        !A poll which can move nothing is rounding.
        if (.not.Moved) then
          Converged = .true.
          exit
        endif

      endif

    enddo

    Result = Estimate

  contains

    !One trial point of the poll: the estimate moved by one step along Trial,
    !snapped to the mesh and clipped to the box. A trial point which decreases
    !the objective becomes the estimate and ends the poll of the iteration.
    subroutine Poll(Trial)
      real(C_DOUBLE), intent(in) :: Trial(:)

      Scale     = StepSize / MeshSize
      Candidate = Estimate + (MeshSize * anint(Scale * Trial))
      Candidate = min(max(Candidate, LowerBounds), UpperBounds)

      !A trial point which the box holds at the estimate is not a trial point.
      if (all(abs(Candidate - Estimate) <= 0.0_C_DOUBLE)) return
      Moved = .true.

      if (present(UserContext)) then
        fCandidate = LocalObjective(EvaluationPoint = Candidate, &
                                    UserContext = UserContext)
      else
        fCandidate = LocalObjective(EvaluationPoint = Candidate)
      endif

      if (IEEE_IS_NAN(fCandidate)) then
        Undefined = .true.
        return
      endif

      if (fCandidate < fEstimate) then
        Estimate  = Candidate
        fEstimate = fCandidate
        Improved  = .true.
      endif

    end subroutine Poll

  end procedure MadsMinimization

  !The value the Halton sequence of a base takes at an index: the digits of the
  !index in that base, reflected about the decimal point and read as a
  !fraction. The sequence of a base is dense in the unit interval, and the
  !sequence of a set of bases is dense in the unit hypercube of their number.
  pure function HaltonValue(Index, Base) result(Value)
    integer(C_SIZE_T), intent(in) :: Index, Base
    real(C_DOUBLE)                :: Value
    integer(C_SIZE_T)             :: Rest
    real(C_DOUBLE)                :: Factor

    Value  = 0.0_C_DOUBLE
    Factor = 1.0_C_DOUBLE
    Rest   = Index

    do while (Rest > 0_C_SIZE_T)
      Factor = Factor / real(Base, C_DOUBLE)
      Value  = Value + (Factor * real(mod(Rest, Base), C_DOUBLE))
      Rest   = Rest / Base
    enddo

  end function HaltonValue

  !The Ordinal-th prime, by trial division.
  pure function NthPrime(Ordinal) result(Prime)
    integer(C_SIZE_T), intent(in) :: Ordinal
    integer(C_SIZE_T)             :: Prime
    integer(C_SIZE_T)             :: Candidate, Divisor, Found
    logical                       :: IsPrime

    Prime     = 2_C_SIZE_T
    Candidate = 2_C_SIZE_T
    Found     = 0_C_SIZE_T

    do while (Found < Ordinal)

      IsPrime = .true.
      Divisor = 2_C_SIZE_T

      do while (Divisor <= (Candidate / Divisor))
        if (mod(Candidate, Divisor) == 0_C_SIZE_T) then
          IsPrime = .false.
          exit
        endif
        Divisor = Divisor + 1_C_SIZE_T
      enddo

      if (IsPrime) then
        Prime = Candidate
        Found = Found + 1_C_SIZE_T
      endif

      Candidate = Candidate + 1_C_SIZE_T

    enddo

  end function NthPrime

end submodule FOA_F_Implementation

#include "src/FOA/FunctionalOptimizationAlgorithms.M90"

submodule (FunctionalOptimizationAlgorithms) FOA_C_Interfaces

  use, intrinsic :: ISO_C_BINDING, only: C_NULL_PTR, &
                                         C_NULL_FUNPTR, &
                                         C_LOC, &
                                         C_ASSOCIATED, &
                                         C_F_POINTER, &
                                         C_F_PROCPOINTER
  use, intrinsic :: IEEE_ARITHMETIC, only: IEEE_QUIET_NAN, &
                                           IEEE_VALUE

  implicit none

  type :: FortranContextWrapper
    procedure(ObjectiveFunctionInterface_C), pointer, nopass :: ObjectiveFunction => null()
    type(C_PTR)                                              :: Context = C_NULL_PTR
  end type FortranContextWrapper

  type, extends(FortranContextWrapper) :: FortranContextMinimizerWrapper
    procedure(MinimizationProcedureInterface_C), pointer, nopass :: MinimizationProcedure => null()
    type(C_FUNPTR)                                               :: ObjectiveAddress = C_NULL_FUNPTR
  end type FortranContextMinimizerWrapper

  contains

  !< Evaluates a C objective function on behalf of the Fortran algorithm.
  !<
  !< The context is the wrapper built by the C entry points of this submodule,
  !< so it is always present and associated: a NULL caller context is stored
  !< inside the wrapper and never replaces it.
  recursive function FSideObjectiveFunction(EvaluationPoint, UserContext) &
    result(Value)
    real(C_DOUBLE),  intent(in)                       :: EvaluationPoint(:)
    class(*),        intent(inout), optional, pointer :: UserContext
    real(C_DOUBLE)                                    :: Value

    real(C_DOUBLE), target :: LocalEvaluationPoint(size(EvaluationPoint))

    Value = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)

    LocalEvaluationPoint = EvaluationPoint
    select type (UserContext)
      class is (FortranContextWrapper)
        Value = UserContext%ObjectiveFunction(size(EvaluationPoint, KIND = C_SIZE_T), &
                                              C_LOC(LocalEvaluationPoint), &
                                              UserContext%Context)
    end select
  end function FSideObjectiveFunction

  !< Adapts a C segment minimizer to MinimizationProcedureInterface.
  !<
  !< The minimizer evaluates the objective with the C conventions, so it is
  !< handed the address of the caller's objective and not a shim: a shim
  !< written for the Fortran side takes array descriptors, which a C callee
  !< cannot honour. ObjectiveFunction is therefore only checked for
  !< association, and the address stored by the entry point is forwarded.
  recursive function FSideMinimizationProcedure(LeftPivot, &
                                                RightPivot, &
                                                ObjectiveFunction, &
                                                MaxIterations, &
                                                Tolerance, &
                                                Converged, &
                                                UserContext) &
    result(Result)
    real(C_DOUBLE),    intent(in)                       :: LeftPivot(:)
    real(C_DOUBLE),    intent(in)                       :: RightPivot(:)
    procedure(ObjectiveFunctionInterface),      pointer :: ObjectiveFunction
    integer(C_SIZE_T), intent(in)                       :: MaxIterations
    real(C_DOUBLE),    intent(in)                       :: Tolerance
        logical,           intent(out)                      :: Converged
    class(*),          intent(inout), optional, pointer :: UserContext

    real(C_DOUBLE), target :: LocalLeftPivot(size(LeftPivot))
    real(C_DOUBLE), target :: LocalRightPivot(size(RightPivot))
    real(C_DOUBLE), target :: LocalResult(size(LeftPivot))
    real(C_DOUBLE)         :: Result(size(LeftPivot))

    logical :: Dummy

    !A minimizer which writes nothing leaves the NaN, which ends the search.
    Converged   = .false.
    Result      = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    LocalResult = Result

    LocalLeftPivot  = LeftPivot
    LocalRightPivot = RightPivot

    Dummy = associated(ObjectiveFunction)
    associate(DummyA => Dummy)
    end associate

    select type (UserContext)
      type is (FortranContextMinimizerWrapper)
        Converged = UserContext%MinimizationProcedure(size(LeftPivot, KIND = C_SIZE_T), &
                                                      C_LOC(LocalLeftPivot), &
                                                      C_LOC(LocalRightPivot), &
                                                      UserContext%ObjectiveAddress, &
                                                      MaxIterations, &
                                                      Tolerance, &
                                                      C_LOC(LocalResult), &
                                                      UserContext%Context)
    end select

    Result = LocalResult
  end function FSideMinimizationProcedure

  module procedure BisectionRootFinding_C
    real(C_DOUBLE), pointer :: LeftPivotFPtr(:), &
                               RightPivotFPtr(:), &
                               ResultFPtr(:)

    procedure(ObjectiveFunctionInterface_C), pointer :: CSideObjectiveFunction
    type(FortranContextWrapper),             target  :: LocalWrapper
    class(*),                                pointer :: LocalWrapperPointer
    logical                                          :: FortranConverged

    !The outcome is the value of the call, so it is decided before the routine
    !leaves by any of its doors: a rejection is false, and a no-op is true.
    Converged = .false.

    if (Dimension <= 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (C_ASSOCIATED(Result)) then
      call C_F_POINTER(Result, &
                       ResultFPtr, &
                       [Dimension])
      ResultFPtr = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    else
      return
    endif

    if (C_ASSOCIATED(LeftPivot)) then
      call C_F_POINTER(LeftPivot, &
                       LeftPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(RightPivot)) then
      call C_F_POINTER(RightPivot, &
                       RightPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(ObjectiveFunction)) then
      call C_F_PROCPOINTER(ObjectiveFunction, &
                           CSideObjectiveFunction)
    else
      return
    endif

    LocalWrapper%ObjectiveFunction => CSideObjectiveFunction
    LocalWrapper%Context           =  UserContext
    LocalWrapperPointer            => LocalWrapper

    ResultFPtr = BisectionRootFinding(LeftPivotFPtr, &
                                      RightPivotFPtr, &
                                      FSideObjectiveFunction, &
                                      MaxIterations, &
                                      Tolerance, &
                                      FortranConverged, &
                                      LocalWrapperPointer)

    Converged = logical(FortranConverged, C_BOOL)

  end procedure BisectionRootFinding_C

  module procedure GoldenSectionMinimization_C
    real(C_DOUBLE), pointer :: LeftPivotFPtr(:), &
                               RightPivotFPtr(:), &
                               ResultFPtr(:)

    procedure(ObjectiveFunctionInterface_C), pointer :: CSideObjectiveFunction
    type(FortranContextWrapper),             target  :: LocalWrapper
    class(*),                                pointer :: LocalWrapperPointer
    logical                                          :: FortranConverged

    !The outcome is the value of the call, so it is decided before the routine
    !leaves by any of its doors: a rejection is false, and a no-op is true.
    Converged = .false.

    if (Dimension <= 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (C_ASSOCIATED(Result)) then
      call C_F_POINTER(Result, &
                       ResultFPtr, &
                       [Dimension])
      ResultFPtr = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    else
      return
    endif

    if (C_ASSOCIATED(LeftPivot)) then
      call C_F_POINTER(LeftPivot, &
                       LeftPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(RightPivot)) then
      call C_F_POINTER(RightPivot, &
                       RightPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(ObjectiveFunction)) then
      call C_F_PROCPOINTER(ObjectiveFunction, &
                           CSideObjectiveFunction)
    else
      return
    endif

    LocalWrapper%ObjectiveFunction => CSideObjectiveFunction
    LocalWrapper%Context           =  UserContext
    LocalWrapperPointer            => LocalWrapper

    ResultFPtr = GoldenSectionMinimization(LeftPivotFPtr, &
                                           RightPivotFPtr, &
                                           FSideObjectiveFunction, &
                                           MaxIterations, &
                                           Tolerance, &
                                           FortranConverged, &
                                           LocalWrapperPointer)

    Converged = logical(FortranConverged, C_BOOL)

  end procedure GoldenSectionMinimization_C

  module procedure BrentRootFinding_C
    real(C_DOUBLE), pointer :: LeftPivotFPtr(:), &
                               RightPivotFPtr(:), &
                               ResultFPtr(:)

    procedure(ObjectiveFunctionInterface_C), pointer :: CSideObjectiveFunction
    type(FortranContextWrapper),             target  :: LocalWrapper
    class(*),                                pointer :: LocalWrapperPointer
    logical                                          :: FortranConverged

    !The outcome is the value of the call, so it is decided before the routine
    !leaves by any of its doors: a rejection is false, and a no-op is true.
    Converged = .false.

    if (Dimension <= 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (C_ASSOCIATED(Result)) then
      call C_F_POINTER(Result, &
                       ResultFPtr, &
                       [Dimension])
      ResultFPtr = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    else
      return
    endif

    if (C_ASSOCIATED(LeftPivot)) then
      call C_F_POINTER(LeftPivot, &
                       LeftPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(RightPivot)) then
      call C_F_POINTER(RightPivot, &
                       RightPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(ObjectiveFunction)) then
      call C_F_PROCPOINTER(ObjectiveFunction, &
                           CSideObjectiveFunction)
    else
      return
    endif

    LocalWrapper%ObjectiveFunction => CSideObjectiveFunction
    LocalWrapper%Context           =  UserContext
    LocalWrapperPointer            => LocalWrapper

    ResultFPtr = BrentRootFinding(LeftPivotFPtr, &
                                  RightPivotFPtr, &
                                  FSideObjectiveFunction, &
                                  MaxIterations, &
                                  Tolerance, &
                                  FortranConverged, &
                                  LocalWrapperPointer)

    Converged = logical(FortranConverged, C_BOOL)

  end procedure BrentRootFinding_C

  module procedure BrentMinimization_C
    real(C_DOUBLE), pointer :: LeftPivotFPtr(:), &
                               RightPivotFPtr(:), &
                               ResultFPtr(:)

    procedure(ObjectiveFunctionInterface_C), pointer :: CSideObjectiveFunction
    type(FortranContextWrapper),             target  :: LocalWrapper
    class(*),                                pointer :: LocalWrapperPointer
    logical                                          :: FortranConverged

    !The outcome is the value of the call, so it is decided before the routine
    !leaves by any of its doors: a rejection is false, and a no-op is true.
    Converged = .false.

    if (Dimension <= 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (C_ASSOCIATED(Result)) then
      call C_F_POINTER(Result, &
                       ResultFPtr, &
                       [Dimension])
      ResultFPtr = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    else
      return
    endif

    if (C_ASSOCIATED(LeftPivot)) then
      call C_F_POINTER(LeftPivot, &
                       LeftPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(RightPivot)) then
      call C_F_POINTER(RightPivot, &
                       RightPivotFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(ObjectiveFunction)) then
      call C_F_PROCPOINTER(ObjectiveFunction, &
                           CSideObjectiveFunction)
    else
      return
    endif

    LocalWrapper%ObjectiveFunction => CSideObjectiveFunction
    LocalWrapper%Context           =  UserContext
    LocalWrapperPointer            => LocalWrapper

    ResultFPtr = BrentMinimization(LeftPivotFPtr, &
                                   RightPivotFPtr, &
                                   FSideObjectiveFunction, &
                                   MaxIterations, &
                                   Tolerance, &
                                   FortranConverged, &
                                   LocalWrapperPointer)

    Converged = logical(FortranConverged, C_BOOL)

  end procedure BrentMinimization_C

  module procedure PowellMinimization_C
    real(C_DOUBLE), pointer :: LowerBoundsFPtr(:), &
                               UpperBoundsFPtr(:), &
                               ResultFPtr(:)

    procedure(ObjectiveFunctionInterface_C),     pointer :: CSideObjectiveFunction
    procedure(MinimizationProcedureInterface_C), pointer :: CSideMinimizationProcedure

    type(FortranContextMinimizerWrapper),             target  :: LocalWrapper
    class(*),                                pointer :: LocalWrapperPointer
    logical                                          :: FortranConverged

    !The outcome is the value of the call, so it is decided before the routine
    !leaves by any of its doors: a rejection is false, and a no-op is true.
    Converged = .false.

    if (Dimension <= 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (C_ASSOCIATED(Result)) then
      call C_F_POINTER(Result, &
                       ResultFPtr, &
                       [Dimension])
      ResultFPtr = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    else
      return
    endif

    if (C_ASSOCIATED(LowerBounds)) then
      call C_F_POINTER(LowerBounds, &
                       LowerBoundsFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(UpperBounds)) then
      call C_F_POINTER(UpperBounds, &
                       UpperBoundsFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(ObjectiveFunction)) then
      call C_F_PROCPOINTER(ObjectiveFunction, &
                           CSideObjectiveFunction)
    else
      return
    endif

    if (C_ASSOCIATED(MinimizationProcedure)) then
      call C_F_PROCPOINTER(MinimizationProcedure, &
                           CSideMinimizationProcedure)
    else
      return
    endif

    LocalWrapper%ObjectiveFunction     => CSideObjectiveFunction
    LocalWrapper%ObjectiveAddress      =  ObjectiveFunction
    LocalWrapper%MinimizationProcedure => CSideMinimizationProcedure
    LocalWrapper%Context               =  UserContext
    LocalWrapperPointer                => LocalWrapper

    ResultFPtr = PowellMinimization(LowerBoundsFPtr, &
                                    UpperBoundsFPtr, &
                                    FSideObjectiveFunction, &
                                    MaxIterations, &
                                    Tolerance, &
                                    FSideMinimizationProcedure, &
                                    MinimizerMaxIterations, &
                                    FortranConverged, &
                                    LocalWrapperPointer)

    Converged = logical(FortranConverged, C_BOOL)

  end procedure PowellMinimization_C

  module procedure MadsMinimization_C
    real(C_DOUBLE), pointer :: LowerBoundsFPtr(:), &
                               UpperBoundsFPtr(:), &
                               ResultFPtr(:)

    procedure(ObjectiveFunctionInterface_C), pointer :: CSideObjectiveFunction
    type(FortranContextWrapper),             target  :: LocalWrapper
    class(*),                                pointer :: LocalWrapperPointer
    logical                                          :: FortranConverged

    !The outcome is the value of the call, so it is decided before the routine
    !leaves by any of its doors: a rejection is false, and a no-op is true.
    Converged = .false.

    if (Dimension <= 0_C_SIZE_T) then
      Converged = .true.
      return
    endif

    if (C_ASSOCIATED(Result)) then
      call C_F_POINTER(Result, &
                       ResultFPtr, &
                       [Dimension])
      ResultFPtr = IEEE_VALUE(0.0_C_DOUBLE, IEEE_QUIET_NAN)
    else
      return
    endif

    if (C_ASSOCIATED(LowerBounds)) then
      call C_F_POINTER(LowerBounds, &
                       LowerBoundsFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(UpperBounds)) then
      call C_F_POINTER(UpperBounds, &
                       UpperBoundsFPtr, &
                       [Dimension])
    else
      return
    endif

    if (C_ASSOCIATED(ObjectiveFunction)) then
      call C_F_PROCPOINTER(ObjectiveFunction, &
                           CSideObjectiveFunction)
    else
      return
    endif

    LocalWrapper%ObjectiveFunction => CSideObjectiveFunction
    LocalWrapper%Context           =  UserContext
    LocalWrapperPointer            => LocalWrapper

    ResultFPtr = MadsMinimization(LowerBoundsFPtr, &
                                  UpperBoundsFPtr, &
                                  FSideObjectiveFunction, &
                                  MaxIterations, &
                                  Tolerance, &
                                  FortranConverged, &
                                  LocalWrapperPointer)

    Converged = logical(FortranConverged, C_BOOL)

  end procedure MadsMinimization_C

end submodule FOA_C_Interfaces

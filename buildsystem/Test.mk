# Arguments to the test runner.
TARGS :=

.PHONY: $(TESTGOALS)

# Testing: common infraestructure.
TESTEXE := test/Run_Tests.x
TESTOBJ := test/obj
TESTREP := test/reports

TESTCOMMONSRC  := test/TSD
TESTCOMMONOBJ  := test/commonobj
TESTCOMMONSRCS := $(wildcard $(TESTCOMMONSRC)/*.c)
TESTCOMMONOBJS := $(patsubst $(TESTCOMMONSRC)/%.c,$(TESTCOMMONOBJ)/%.o,$(TESTCOMMONSRCS))
TESTINC        := -I$(TESTCOMMONSRC)

LDTESTFLAGS := -pthread
LDTESTLIBS  := -llapack -lblas

# Common objects.
$(TESTCOMMONOBJ)/%.o: $(TESTCOMMONSRC)/%.c | $(TESTCOMMONOBJ)
		$(info $(call cls,Test common: $<)) $(CC) $(CFLAGS) $(INC) $(TESTINC) $(DEFS) -c $< -o $@
$(TESTCOMMONOBJ)/%.d: $(TESTCOMMONSRC)/%.c | $(TESTCOMMONOBJ)
		$(info $(call cls,Test common: $<)) $(DEPSCRIPT) $< $(TESTCOMMONOBJ) > $@ || $(RM) $@
TESTCOMMONDEPS := $(patsubst $(TESTCOMMONOBJ)/%.o,$(TESTCOMMONOBJ)/%.d,$(TESTCOMMONOBJS))
ifneq ($(filter-out clean, $(MAKECMDGOALS)), )
include $(TESTCOMMONDEPS)
endif

TESTSRCS :=
TESTOBJS :=
include buildsystem/TestRegistry.mk
TESTDEPS := $(patsubst $(TESTOBJ)/%.o,$(TESTOBJ)/%.d,$(TESTOBJS))
ifneq ($(filter-out clean, $(MAKECMDGOALS)), )
include $(TESTDEPS)
endif

test: $(TESTEXE)
$(TESTEXE): $(OBJS) $(TESTCOMMONOBJS) $(TESTOBJS)
		$(info $(call cls,Test binary: $@)) $(FC) $(FFLAGS) $(INC) $(TESTINC) $(DEFS) $^ -o $@ $(LDTESTFLAGS) $(LDTESTLIBS)

runtest: $(TESTEXE)
		./buildsystem/TestRun.sh "$(TESTREP)" "$(OBJ)" "$(TESTEXE)" $(TARGS)

coverage: $(TESTEXE)
		./buildsystem/TestRun.sh "$(TESTREP)" "$(OBJ)" "$(TESTEXE)" $(TARGS)
		firefox "$(TESTREP)/index.html"

$(TESTOBJ) $(TESTCOMMONOBJ):
		$(info Directory: $@) $(MKDIR) $@

clean::
		$(RM) $(TESTOBJ) $(TESTCOMMONOBJ)
		$(RM) $(TESTREP)
		$(RM) $(TESTEXE)

# Header.
MKDIR := mkdir -p
CP    := cp
MV    := mv
RM    := rm -rf

# Recipe shell. pipefail makes a failure anywhere in a pipeline fail the
# recipe, as a failure anywhere in an && chain already does.
SHELL       := /bin/bash
.SHELLFLAGS := -o pipefail -c

# Profile.
PROFILE := debug

# Environment.
OBJ := obj
BIN := bin
DSC := discard

# Colored info.
define cls
$(shell printf '\033[35m')$(1)$(shell printf '\033[0m')
endef

# Rules
.PHONY: main clean
.DEFAULT_GOAL := main
# A failed recipe removes the target it was writing, so a later make cannot
# mistake a truncated file for an up-to-date one.
.DELETE_ON_ERROR:
ifeq ($(MAKECMDGOALS), )
override MAKECMDGOALS := main
endif

# Compiler, flags, definitions and linker options.
CC         := ./gccBin/bin/gcc #gcc
FC         := ./gccBin/bin/gfortran #gfortran
GCCLIBDIR  := $(abspath $(dir $(shell $(FC) -print-file-name=libgcc_s.so.1)))
CPP        := cpp
DEPSCRIPT  := ./buildsystem/GetDeps.sh
ifeq ($(PROFILE), debug)
CFLAGS := -g -Wall -O0 -Wextra -pedantic --coverage -fprofile-update=atomic
FFLAGS := -g -Wall -O0 -Wextra -pedantic -std=gnu   --coverage -Wno-c-binding-type -fprofile-update=atomic
DEFS   := -DTESTABLE
else
CFLAGS := -Werror -O3
FFLAGS := -Werror -O3 -std=gnu
DEFS   := -DNDEBUG
endif

override CFLAGS += -std=gnu23 -fPIC
override FFLAGS += -fPIC -funsigned

LDFLAGS := -Wl,-rpath,$(GCCLIBDIR)
LDLIBS  :=

# Binutils
NM      := nm
AR      := ar
ARFLAGS := rcs
AWK     := awk
NMFLAGS := -g --defined-only
OBJCOPY := objcopy

# Dependency graph.
#	- Source code.
SRCS :=
#	- Include directories.
INC := -I./
# - Objects.
OBJS :=
# - Graph creation is delegated to modules in registry.
include buildsystem/ModuleRegistry.mk
# - Dependency inclusion.
DEPS := $(patsubst $(OBJ)/%.o,$(OBJ)/%.d,$(OBJS))
ifneq ($(filter-out clean, $(MAKECMDGOALS)), )
include $(DEPS)
endif

# Rule for the library.
LIBST := $(BIN)/libLUGA2.a
LIBDY := $(BIN)/libLUGA2.so

main: $(LIBST) $(LIBDY)
$(LIBST): $(OBJS) | $(BIN)
		$(info $(call cls,Binary: $@)) $(AR) $(ARFLAGS) $@ $^
$(LIBDY): $(OBJS) | $(BIN)
		$(info $(call cls,Binary: $@)) $(FC) $(FFLAGS) $^ -shared -o $@ -Wl,-soname,libLUGA2.so $(LDFLAGS) $(LDLIBS)

ifeq ($(PROFILE), debug)
# Testing profile.
TESTGOALS := test runtest coverage clean
ifneq ($(filter $(TESTGOALS), $(MAKECMDGOALS)), )
include buildsystem/Test.mk
endif
else
# The test battery is a property of the debug profile. Without this rule the
# existing test/ directory would answer for the goal and make would report it
# as done, while nothing was built or run.
.PHONY: test runtest coverage
test runtest coverage:
		@echo "Error: the '$@' goal requires PROFILE=debug." >&2
		@exit 1
endif

$(OBJ) $(BIN) $(DSC):
		$(info $(call cls,Directory: $@)) $(MKDIR) $@

clean::
		$(RM) $(OBJ) $(BIN) $(DSC)

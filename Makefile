# Header.
MKDIR := mkdir -p
CP    := cp
MV    := mv
RM    := rm -rf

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
ifeq ($(MAKECMDGOALS), )
override MAKECMDGOALS := main
endif

# Compiler, flags, definitions and linker options.
CC         := ./gccBin/bin/gcc #gcc
FC         := ./gccBin/bin/gfortran #gfortran
CPP        := cpp
DEPSCRIPT  := ./buildsystem/GetDeps.sh
ifeq ($(PROFILE), debug)
CFLAGS := -g -Wall -O0 -Wextra -pedantic -std=gnu23 --coverage -fPIC
FFLAGS := -g -Wall -O0 -Wextra -pedantic -std=gnu   --coverage -fPIC -Wno-c-binding-type -funsigned
DEFS   := -DTESTABLE
else
CFLAGS := -Werror -O3 -std=gnu23 -fPIC
FFLAGS := -Werror -O3 -std=gnu   -fPIC -funsigned
DEFS   := -DNDEBUG
endif
LDFLAGS :=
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
endif

$(OBJ) $(BIN) $(DSC):
		$(info $(call cls,Directory: $@)) $(MKDIR) $@

clean::
		$(RM) $(OBJ) $(BIN) $(DSC)

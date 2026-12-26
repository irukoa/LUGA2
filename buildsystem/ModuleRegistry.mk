LUGA2KNOWNMODULES := EINT FOA GRTP LDW MAC MCI TBCI
LUGA2MODULES ?= $(LUGA2KNOWNMODULES)

ifeq ($(strip $(LUGA2MODULES)),)
$(error No module selected in LUGA2MODULES; known modules: $(LUGA2KNOWNMODULES))
endif

ifneq ($(filter-out $(LUGA2KNOWNMODULES),$(LUGA2MODULES)),)
$(error Unknown module(s) in LUGA2MODULES: $(filter-out $(LUGA2KNOWNMODULES),$(LUGA2MODULES)))
endif

# TBCI calls the MAC container routines, so MAC is built whenever TBCI is.
ifneq ($(filter TBCI,$(LUGA2MODULES)),)
ifeq ($(filter MAC,$(LUGA2MODULES)),)
override LUGA2MODULES += MAC
endif
endif

# Fortran compiler-defined objects in interface-only files.

FMODDEFS :=

DIR := src/Core
include buildsystem/FModuleDefs.mk

ifneq ($(filter MAC,$(LUGA2MODULES)),)
DIR := src/MAC
include buildsystem/FModuleDefs.mk
endif

ifneq ($(filter EINT,$(LUGA2MODULES)),)
DIR := src/EINT
include buildsystem/FModuleDefs.mk
endif

ifneq ($(filter LDW,$(LUGA2MODULES)),)
DIR := src/LDW
include buildsystem/FModuleDefs.mk
endif

ifneq ($(filter GRTP,$(LUGA2MODULES)),)
DIR := src/GRTP
include buildsystem/FModuleDefs.mk
endif

ifneq ($(filter TBCI,$(LUGA2MODULES)),)
DIR := src/TBCI
include buildsystem/FModuleDefs.mk
endif

ifneq ($(filter FOA,$(LUGA2MODULES)),)
DIR := src/FOA
include buildsystem/FModuleDefs.mk
endif

ifneq ($(filter MCI,$(LUGA2MODULES)),)
DIR := src/MCI
include buildsystem/FModuleDefs.mk
endif

WEAKEN_SYMBOLS = $(foreach def, $(FMODDEFS), --weaken-symbols=$(def))

# Get module objects.

DIR := src/Core
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk

ifneq ($(filter MAC,$(LUGA2MODULES)),)
DIR := src/MAC
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

ifneq ($(filter EINT,$(LUGA2MODULES)),)
DIR := src/EINT
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

ifneq ($(filter LDW,$(LUGA2MODULES)),)
DIR := src/LDW
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

ifneq ($(filter GRTP,$(LUGA2MODULES)),)
DIR := src/GRTP
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

ifneq ($(filter TBCI,$(LUGA2MODULES)),)
DIR := src/TBCI
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

ifneq ($(filter FOA,$(LUGA2MODULES)),)
DIR := src/FOA
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

ifneq ($(filter MCI,$(LUGA2MODULES)),)
DIR := src/MCI
include buildsystem/CModuleRules.mk
include buildsystem/FModuleRules.mk
endif

# Fortran compiler-defined objects in interface-only files.

FTESTMODDEFS :=

DIR := test/CoreSupport
include buildsystem/FModuleTestDefs.mk

WEAKEN_TEST_SYMBOLS = $(foreach def, $(FTESTMODDEFS), --weaken-symbols=$(def))

# Get module objects.

DIR := test/CoreSupport
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk

DIR := test/Suites/Core
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk

ifneq ($(filter MAC,$(LUGA2MODULES)),)
DIR := test/Suites/MAC
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

ifneq ($(filter EINT,$(LUGA2MODULES)),)
DIR := test/Suites/EINT
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

ifneq ($(filter LDW,$(LUGA2MODULES)),)
DIR := test/Suites/LDW
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

ifneq ($(filter GRTP,$(LUGA2MODULES)),)
DIR := test/Suites/GRTP
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

ifneq ($(filter TBCI,$(LUGA2MODULES)),)
DIR := test/Suites/TBCI
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

ifneq ($(filter FOA,$(LUGA2MODULES)),)
DIR := test/Suites/FOA
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

ifneq ($(filter MCI,$(LUGA2MODULES)),)
DIR := test/Suites/MCI
include buildsystem/CTestRules.mk
include buildsystem/FTestRules.mk
endif

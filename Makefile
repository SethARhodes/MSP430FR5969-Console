# Makefile — MSP430FR5969 + DriverLib + DSLite (headless)

# ---- Toolchain ----
MSP430_GCC ?= $(HOME)/ti/msp430-gcc
PATH := $(MSP430_GCC)/bin:$(PATH)

# ---- Project ----
PRJ    := msp430fr5969-uart
MCU    := msp430fr5969
LDS    := $(MSP430_GCC)/include/$(MCU).ld

SRC_DIR := src
SRC     := $(wildcard $(SRC_DIR)/*.c)

BUILD   := build
OBJ     := $(SRC:%.c=$(BUILD)/%.o)
ELF     := $(BUILD)/$(PRJ).elf
HEX     := $(BUILD)/$(PRJ).hex
MAP     := $(BUILD)/$(PRJ).map
DEPS    := $(OBJ:.o=.d)

# ---- DriverLib (multi-family tree under ~/ti/driverlib) ----
DRIVERLIB_HOME ?= $(HOME)/ti/driverlib
# For MSP430FR5969 the correct family is FR5xx_6xx:
DRIVERLIB_ARCH ?= MSP430FR5xx_6xx

DL_BASE := $(DRIVERLIB_HOME)/$(DRIVERLIB_ARCH)
DL_INC  := $(DL_BASE)/inc
ifeq ($(wildcard $(DL_BASE)/driverlib.h),)
  $(error DriverLib not found at $(DL_BASE)/driverlib.h. \
Set DRIVERLIB_HOME=$(HOME)/ti/driverlib and DRIVERLIB_ARCH to your family, \
e.g. DRIVERLIB_ARCH=MSP430FR5xx_6xx)
endif

# Pull in all DriverLib modules (linker GC will drop unused ones)
DL_SRCS := $(wildcard $(DL_BASE)/*.c)
DL_OBJS := $(patsubst $(DL_BASE)/%.c,$(BUILD)/driverlib/%.o,$(DL_SRCS))

# ---- Versioning (opt-in increment with INCVER=1) ----
VERSION_BASE ?= v1.0
BUILD_DATE   := $(shell date +"%Y-%m-%d")
GIT_HASH     := $(shell git rev-parse --short HEAD 2>/dev/null || echo "nogit")

# If INCVER is set, increment .buildnum and persist it; otherwise reuse current value.
ifneq ($(INCVER),)
BUILD_NUM := $(shell n=$$(cat .buildnum 2>/dev/null || echo 0); n=$$((n+1)); echo $$n | tee .buildnum)
else
BUILD_NUM := $(shell cat .buildnum 2>/dev/null || echo 0)
endif

VERSION_STR := $(VERSION_BASE).$(BUILD_NUM) ($(BUILD_DATE), $(GIT_HASH))
# Escape quotes for the C preprocessor define
VERSION_CDEF := "\"$(VERSION_STR)\""

# ---- Flags ----
CINCS   := -I$(MSP430_GCC)/include -I$(DL_INC) -I$(DL_BASE)
CFLAGS  := -mmcu=$(MCU) -Os -std=c11 -Wall -Wextra \
           -ffunction-sections -fdata-sections -MMD -MP \
           $(CINCS) -D__MSP430FR5969__ \
           -DVERSION_STRING=$(VERSION_CDEF)
LDFLAGS := -L$(MSP430_GCC)/include -T$(LDS) \
           -Wl,--gc-sections -Wl,-Map=$(MAP)
# LDFLAGS += -Wl,--relax  # optional size tweak

# ---- DSLite (subcommand syntax) ----
TI_CCS     ?= $(HOME)/ti/ccs2031/ccs
DSLITE      = $(TI_CCS)/ccs_base/DebugServer/bin/DSLite
CCXML       ?= $(CURDIR)/FR5969_ezfet.ccxml
CCXML_PATH  := $(abspath $(strip $(CCXML)))

# ---- Targets ----
.PHONY: all clean size hex flash_dslite erase_dslite print print-driverlib buildinfo

all: buildinfo $(ELF)

$(BUILD):
	mkdir -p $(BUILD)/$(SRC_DIR) $(BUILD)/driverlib

# App objects
$(BUILD)/$(SRC_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	msp430-elf-gcc $(CFLAGS) -c $< -o $@

# DriverLib objects
$(BUILD)/driverlib/%.o: $(DL_BASE)/%.c | $(BUILD)
	msp430-elf-gcc $(CFLAGS) -c $< -o $@

# Link
$(ELF): $(OBJ) $(DL_OBJS)
	@test -f "$(LDS)" || { echo "Linker script not found: $(LDS)"; exit 1; }
	msp430-elf-gcc $(CFLAGS) $(OBJ) $(DL_OBJS) $(LDFLAGS) -o $@

hex: $(ELF)
	msp430-elf-objcopy -O ihex $(ELF) $(HEX)

size: $(ELF)
	msp430-elf-size -A $(ELF)

# ---- Flashing (DSLite) ----
flash: $(ELF)
	@[ -x "$(DSLITE)" ] || { echo "DSLite not found at $(DSLITE)."; exit 1; }
	@[ -f "$(CCXML_PATH)" ] || { echo "CCXML not found at $(CCXML_PATH)"; exit 1; }
	"$(DSLITE)" load --config="$(CCXML_PATH)" "$(ELF)"

erase:
	@[ -x "$(DSLITE)" ] || { echo "DSLite not found at $(DSLITE)."; exit 1; }
	@[ -f "$(CCXML_PATH)" ] || { echo "CCXML not found at $(CCXML_PATH)"; exit 1; }
	"$(DSLITE)" erase --config="$(CCXML_PATH)"

# ---- Helpers ----
buildinfo:
	@echo "==> Building $(PRJ)"
	@echo "    VERSION_STRING = $(VERSION_STR)"
	@echo "    INCVER         = $(if $(INCVER),yes,no)"
	@echo "    CCXML_PATH     = $(CCXML_PATH)"

print:
	@echo 'ELF           = $(ELF)'
	@echo 'CCXML_PATH    = $(CCXML_PATH)'
	@echo 'VERSION_BASE  = $(VERSION_BASE)'
	@echo 'BUILD_NUM     = $(BUILD_NUM)'
	@echo 'VERSION_STR   = $(VERSION_STR)'

print-driverlib:
	@echo 'DRIVERLIB_HOME = $(DRIVERLIB_HOME)'
	@echo 'DRIVERLIB_ARCH = $(DRIVERLIB_ARCH)'
	@echo 'DL_BASE        = $(DL_BASE)'
	@echo 'DL_INC         = $(DL_INC)'
	@echo 'DL_SRCS (count)= $(words $(DL_SRCS))'

clean:
	rm -rf $(BUILD)

-include $(DEPS)


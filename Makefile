# ============= #
# === Setup === #
# ============= #

FILENAME:=tc2

XDIR:=/u/cs452/public/xdev
TRIPLE=aarch64-none-elf
XBINDIR:=$(XDIR)/bin

CC:=$(XBINDIR)/$(TRIPLE)-g++ -ffreestanding
OBJCOPY:=$(XBINDIR)/$(TRIPLE)-objcopy
OBJDUMP:=$(XBINDIR)/$(TRIPLE)-objdump
OBJNAME:=$(XBINDIR)/$(TRIPLE)-nm

PY:=python

# allow delayed expansion in recipes
# .SECONDEXPANSION:

# utility helper macros
upper = $(shell echo $(1) | tr '[:lower:]' '[:upper:]')
ofilename = $(basename $(notdir $(1)))

# ========================== #
# === Performance Config === #
# ========================== #

DEBUG = on
MMU = on
OPT = on
CACHE = bcache

# ============================ #
# === Train Control Config === #
# ============================ #

TRAIN = 13
SPEED = 10
TRACK = d

# ============================== #
# === Directory Organization === #
# ============================== #

# source directories
KERN_DIR := kernel
ULIB_DIR := user/lib
USER_DIR := user/src
TEST_DIR := tests
DEBUG_DIR := debug

# build directories
BIN_DIR := bin
BUILD_DIR := build
KERN_BUILD := $(BUILD_DIR)/$(KERN_DIR)
ULIB_BUILD := $(BUILD_DIR)/$(ULIB_DIR)
USER_BUILD := $(BUILD_DIR)/$(USER_DIR)
TEST_BUILD := $(BUILD_DIR)/$(TEST_DIR)

# post-compile artifact directories
ARTIFACTS_DIR := $(BUILD_DIR)/__artifacts__
ELF_BUILD := $(ARTIFACTS_DIR)/elf
OUT_BUILD := $(ARTIFACTS_DIR)/readelf
SYM_BUILD := $(ARTIFACTS_DIR)/symbols
GEN_BUILD := $(ARTIFACTS_DIR)/symgen

# include flag groups
INCLUDE_DIR := include
USER_INCLUDES := -I$(INCLUDE_DIR) -I$(ULIB_DIR)


# ============================ #
# === File Name Resolution === #
# ============================ #

# ===============================
# kernel modules
KERN_SOURCES := $(shell find $(KERN_DIR) -type f \( -name '*.S' -o -name '*.cc' \))
KERN_OBJECTS := $(patsubst $(KERN_DIR)/%.S, $(KERN_BUILD)/%.o, \
				$(patsubst $(KERN_DIR)/%.cc, $(KERN_BUILD)/%.o, $(KERN_SOURCES)))
KERN_DEPENDS := $(KERN_OBJECTS:.o=.d)

# user library modules
ULIB_SOURCES := $(shell find $(ULIB_DIR) -type f \( -name '*.S' -o -name '*.cc' \))
ULIB_OBJECTS := $(patsubst $(ULIB_DIR)/%.S, $(ULIB_BUILD)/%.o, \
				$(patsubst $(ULIB_DIR)/%.cc, $(ULIB_BUILD)/%.o, $(ULIB_SOURCES)))
ULIB_DEPENDS := $(ULIB_OBJECTS:.o=.d)

# ===============================
# user source modules
USER_SOURCES := $(shell find $(USER_DIR) -type f \( -name '*.S' -o -name '*.cc' \))
USER_OBJECTS := $(patsubst $(USER_DIR)/%.S, $(USER_BUILD)/%.o, \
				$(patsubst $(USER_DIR)/%.cc, $(USER_BUILD)/%.o, $(USER_SOURCES)))
USER_DEPENDS := $(USER_OBJECTS:.o=.d)

# test source modules
define TEST_SOURCES
$(shell find $(TEST_DIR)/$1 -type f \( -name '*.S' -o -name '*.cc' \))
endef
define TEST_OBJECTS
$(patsubst $(TEST_DIR)/%.S, $(TEST_BUILD)/%.o, \
	$(patsubst $(TEST_DIR)/%.cc, $(TEST_BUILD)/%.o, \
		$(call TEST_SOURCES,$1)))
endef
define TEST_DEPENDS
$(patsubst %.o, %.d, $(call TEST_OBJECTS,$1))
endef

# ===============================
# dedicated files
LINK_FILE := $(KERN_DIR)/linker.ld
SYM_GEN := $(DEBUG_DIR)/generate_symbols.py

# debug files
GEN_DEFAULT := symbols_default
GEN_DEFAULT_SRC := $(DEBUG_DIR)/$(GEN_DEFAULT).cc
GEN_DEFAULT_OBJ := $(ARTIFACTS_DIR)/$(GEN_DEFAULT).o
GEN_DEFAULT_DEP := $(ARTIFACTS_DIR)/$(GEN_DEFAULT).d

# program dependecy objects
TEST_BINARIES := $(patsubst tests/%/, %, $(wildcard tests/*/))
BINARIES := $(FILENAME) $(TEST_BINARIES)

# aggregate files for convenient use cases, such as dependency trace and cleanup
IMG_FILES := $(patsubst %, $(BIN_DIR)/%.img, $(BINARIES))
ELF_FILES := $(patsubst %, $(ELF_BUILD)/%.elf, $(BINARIES))
OUT_FILES := $(patsubst %, $(OUT_BUILD)/%.S.out, $(BINARIES))
SYM_FILES := $(patsubst %, $(SYM_BUILD)/%.txt, $(BINARIES))
GEN_FILES := $(patsubst %, $(GEN_BUILD)/symbols_%.cc, $(BINARIES))
GEN_FILES += $(patsubst %, $(GEN_BUILD)/symbols_%.o, $(BINARIES))
GEN_FILES += $(patsubst %, $(GEN_BUILD)/symbols_%.d, $(BINARIES))
GEN_FILES += $(GEN_DEFAULT_OBJ) $(GEN_DEFAULT_DEP)

OBJECTS = $(KERN_OBJECTS) $(ULIB_OBJECTS) $(USER_OBJECTS) $(foreach tb,$(TEST_BINARIES),$(call TEST_OBJECTS,$(tb)))
DEPENDS = $(OBJECTS:.o=.d)
COMMON_OBJECTS = $(KERN_OBJECTS) $(ULIB_OBJECTS)


# ======================= #
# === Compile Options === #
# ======================= #

# mmu inclusion mode
MMUFLAGS:=-mgeneral-regs-only -g -fno-omit-frame-pointer
ifeq ($(MMU),on)
MMUFLAGS+=-DMMU 
else
MMUFLAGS+=-mstrict-align
endif

# debugging log mode
ifeq ($(DEBUG),on)
DEBUGFLAGS:=-DDEBUG
endif

# performance test flags
PERFFLAGS = -DPERF_$(call upper,$(CACHE))
ifeq ($(OPT),on)
PERFFLAGS += -DPERF_OPT -O3
else
PERFFLAGS += -Og
endif

# train control flags
TCFLAGS = -D__TRAIN=$(TRAIN) -D__SPEED=$(SPEED) -D__TRACK=\'$(TRACK)\'

# -Werror
WARNINGS:=-Wall -Wextra -Wno-unused-const-variable -fno-threadsafe-statics -fpermissive
CXXFLAGS:=-g -pipe -static -march=armv8-a -mcpu=cortex-a72 $(MMUFLAGS) $(DEBUGFLAGS) $(PERFFLAGS) $(TCFLAGS) $(WARNINGS)

# -Wl,option tells gcc to pass 'option' to the linker with commas replaced by spaces
# doing this rather than calling the linker directly simplifies the compilation procedure
LDFLAGS:=-Wl,-nmagic -Wl,-T$(LINK_FILE) -Wl,--no-warn-rwx-segments -nostartfiles


###################################################################################################
###################################################################################################
###################################################################################################


# ==================== #
# === Main Targets === #
# ==================== #

.PHONY: all clean tests
.PHONY: $(BINARIES)

all: $(FILENAME)

tests: $(TEST_BINARIES)

clean:
	rm -f $(OBJECTS) $(DEPENDS) $(ELF_FILES) $(OUT_FILES) $(SYM_FILES) $(GEN_FILES) $(IMG_FILES)


# ============================= #
# === Link/Assembly Targets === #
# ============================= #

$(BIN_DIR)/%.img: Makefile $(BIN_DIR) $(BUILD_DIR) $(ELF_BUILD)/%.elf
	$(OBJCOPY) -S -O binary $(lastword $^) $@; sync

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)
	mkdir -p $(ARTIFACTS_DIR) $(KERN_BUILD) $(ULIB_BUILD) $(USER_BUILD) $(TEST_BUILD)
	mkdir -p $(ELF_BUILD) $(OUT_BUILD) $(SYM_BUILD) $(GEN_BUILD)

ifneq ($(MMU),on)
	@$(OBJDUMP) -d $@ | grep -Fq q0 && printf "\n***** WARNING: SIMD DETECTED! *****\n\n" || true
endif


# ======================= #
# === Program Linking === #
# ======================= #

# Main application
$(FILENAME): $(BIN_DIR)/$(FILENAME).img
$(ELF_BUILD)/$(FILENAME).elf: $(LINK_FILE) $(GEN_DEFAULT_OBJ) $(COMMON_OBJECTS) $(USER_OBJECTS) 
	$(eval OUT_FILE := $(OUT_BUILD)/$(call ofilename,$@).S.out)
	$(eval SYM_FILE := $(SYM_BUILD)/$(call ofilename,$@).txt)
	$(eval GEN_SRC := $(GEN_BUILD)/symbols_$(call ofilename,$@).cc)
	$(eval GEN_OBJ := $(GEN_BUILD)/symbols_$(call ofilename,$@).o)
	
	# generate main linked elf binary
	$(CC) $(CXXFLAGS) $(wordlist 2,$(words $^),$^) -o $@ $(LDFLAGS)

	# generate symbol table struct from object dumps
	$(OBJDUMP) -xD $@ > $(OUT_FILE)
	$(OBJNAME) -nC $@ > $(SYM_FILE)
	$(PY) $(SYM_GEN) < $(SYM_FILE) > $(GEN_SRC)

	# compile generated symbols source
	$(CC) $(CXXFLAGS) -I$(KERN_DIR) -I$(DEBUG_DIR) -MMD -MP -c $(GEN_SRC) -o $(GEN_OBJ)

	# re-generate elf binary with the newly generated symbols
	$(CC) $(CXXFLAGS) $(GEN_OBJ) $(wordlist 3,$(words $^),$^) -o $@ $(LDFLAGS)


define GENERATE_TEST_RULE
$1: $(BIN_DIR)/$1.img
$(ELF_BUILD)/$1.elf: $(LINK_FILE) $(GEN_DEFAULT_OBJ) $(COMMON_OBJECTS) $(call TEST_OBJECTS,$1)
	$$(eval OUT_FILE := $(OUT_BUILD)/$$(call ofilename,$$@).S.out)
	$$(eval SYM_FILE := $(SYM_BUILD)/$$(call ofilename,$$@).txt)
	$$(eval GEN_SRC := $(GEN_BUILD)/symbols_$$(call ofilename,$$@).cc)
	$$(eval GEN_OBJ := $(GEN_BUILD)/symbols_$$(call ofilename,$$@).o)
	
	# generate main linked elf binary
	$(CC) $(CXXFLAGS) $$(wordlist 2,$$(words $$^),$$^) -o $$@ $(LDFLAGS)

	# generate symbol table struct from object dumps
	$(OBJDUMP) -xD $$@ > $$(OUT_FILE)
	$(OBJNAME) -nC $$@ > $$(SYM_FILE)
	$(PY) $(SYM_GEN) < $$(SYM_FILE) > $$(GEN_SRC)

	# compile generated symbols source
	$(CC) $(CXXFLAGS) -I$(KERN_DIR) -I$(DEBUG_DIR) -MMD -MP -c $$(GEN_SRC) -o $$(GEN_OBJ)

	# re-generate elf binary with the newly generated symbols
	$(CC) $(CXXFLAGS) $$(GEN_OBJ) $$(wordlist 3,$$(words $$^),$$^) -o $$@ $(LDFLAGS)
endef

$(foreach test,$(TEST_BINARIES),$(eval $(call GENERATE_TEST_RULE,$(test))))


# ====================== #
# === Source Targets === #
# ====================== #

# compile rules with supplied headers
define COMPILE
	mkdir -p $(dir $@)
	$(CC) $(CXXFLAGS) $(1) -MMD -MP -c $< -o $@
endef


# (sudo) debug: symbol table modules
$(GEN_DEFAULT_OBJ): $(GEN_DEFAULT_SRC) Makefile
	$(call COMPILE,-I$(KERN_DIR) -I$(DEBUG_DIR))

# (sudo) kernel modules
$(KERN_BUILD)/%.o: $(KERN_DIR)/%.S Makefile
	$(call COMPILE,-I$(KERN_DIR))
$(KERN_BUILD)/%.o: $(KERN_DIR)/%.cc Makefile
	$(call COMPILE,-I$(KERN_DIR))

# (sudo) user library modules
$(ULIB_BUILD)/%.o: $(ULIB_DIR)/%.S Makefile
	$(call COMPILE,-I$(KERN_DIR) -I$(ULIB_DIR))
$(ULIB_BUILD)/%.o: $(ULIB_DIR)/%.cc Makefile
	$(call COMPILE,-I$(KERN_DIR) -I$(ULIB_DIR))

# user source modules
$(USER_BUILD)/%.o: $(USER_DIR)/%.S Makefile
	$(call COMPILE,$(USER_INCLUDES) -I$(USER_DIR))
$(USER_BUILD)/%.o: $(USER_DIR)/%.cc Makefile
	$(call COMPILE,$(USER_INCLUDES) -I$(USER_DIR))

# test source modules
$(TEST_BUILD)/%.o: $(TEST_DIR)/%.S Makefile
	$(call COMPILE,$(USER_INCLUDES) -I$(TEST_DIR)/$(word 2,$(subst /, ,$<)))
$(TEST_BUILD)/%.o: $(TEST_DIR)/%.cc Makefile
	$(call COMPILE,$(USER_INCLUDES) -I$(TEST_DIR)/$(word 2,$(subst /, ,$<)))


-include $(DEPENDS)

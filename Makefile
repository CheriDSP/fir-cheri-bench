# compiler constants
CC = $(HOME)/cheri/output/sdk/bin/clang
PYTHON ?= python3
TARGET = riscv64-unknown-freebsd
SYSROOT ?= $(HOME)/cheri/output/rootfs-riscv64-purecap
COMMON_FLAGS = -target $(TARGET) --sysroot="$(SYSROOT)" -fuse-ld=lld -mno-relax -Wall -Wextra -Wcheri -g -O2
TEST_FLAGS = -ffp-contract=off

FLAGS_purecap = $(COMMON_FLAGS) -march=rv64imafdcxcheri -mabi=l64pc128d
FLAGS_hybrid = $(COMMON_FLAGS) -march=rv64imafdcxcheri -mabi=lp64d
FLAGS_plain = $(COMMON_FLAGS) -march=rv64imafdc -mabi=lp64d

# binaries
OUT_DIR ?= out
ABIS = purecap hybrid plain
IMPLS = conv
BINS = $(foreach abi,$(ABIS),$(foreach impl,$(IMPLS),$(OUT_DIR)/$(abi)/fir_$(impl)))

# deployment constants
TARGET_DEST ?= localhost
TARGET_PORT ?= 2222
TARGET_USER ?= root
TARGET_DIR ?= /root/fir
DEPLOY_STAMP = .deploy_stamp

# test-related
GOLDEN_SCRIPT = tests/scripts/gen_golden_vectors.py
GOLDEN_HEADER = tests/golden_vectors.h

.DEFAULT_GOAL := all
all: $(BINS)

# compiling of binary in given ABI
define BIN_RULE
$(OUT_DIR)/$(1)/fir_%: fir.h fir_main.c fir_impl_%.c Makefile | $(OUT_DIR)/$(1)
	$$(CC) $$(FLAGS_$(1)) fir_impl_$$*.c fir_main.c -o $$@
endef

# allows for `make out/purecap/fir_conv` and similar
$(foreach abi,$(ABIS),$(eval $(call BIN_RULE,$(abi))))

$(addprefix $(OUT_DIR)/,$(ABIS)):
	mkdir -p $@

# allows for `make purecap` `make hybrid` and `make plain` rules
$(ABIS): %: $(foreach impl,$(IMPLS),$(OUT_DIR)/%/fir_$(impl))

golden:
	$(PYTHON) $(GOLDEN_SCRIPT)

$(GOLDEN_HEADER): $(GOLDEN_SCRIPT)
	$(PYTHON) $(GOLDEN_SCRIPT)

deploy: $(DEPLOY_STAMP)

# deploys binaries on qemu
$(DEPLOY_STAMP): $(BINS)
	scp -P $(TARGET_PORT) -pr $(OUT_DIR) $(TARGET_USER)@$(TARGET_DEST):$(TARGET_DIR)
	touch $@

clean:
	rm -rf $(OUT_DIR)

.PHONY: all golden clean deploy $(ABIS)

help:
	@echo "Usage: make [target]"
	@echo
	@echo "Targets:"
	@echo "  all                          Build all ABI/impl binaries (default)"
	@echo "  purecap                      Build purecap binaries"
	@echo "  hybrid                       Build hybrid binaries"
	@echo "  plain                        Build plain RV64 binaries"
	@echo "  out/<abi>/fir_<impl>         Build one binary, e.g. out/purecap/fir_conv"
	@echo "  golden                       Regenerate tests/golden_vectors.h"
	@echo "  deploy                       Copy out/ directory to the guest (scp, port $(TARGET_PORT))"
	@echo "  clean                        Delete out/ directory on host"

.DELETE_ON_ERROR:

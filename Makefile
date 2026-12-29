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
TEST_SUITES = test_fir test_sigprot
TEST_BINS = $(foreach abi,$(ABIS),$(foreach impl,$(IMPLS),$(foreach suite,$(TEST_SUITES),$(OUT_DIR)/$(abi)/$(suite)_$(impl))))

# deployment constants
CHERIBUILD ?= $(HOME)/Dev/cheribuild/cheribuild.py
CHERIBUILD_QEMU_TARGET = run-riscv64-purecap
TARGET_DEST ?= localhost
TARGET_PORT ?= 2222
TARGET_USER ?= root
TARGET_DIR ?= /root/fir
DEPLOY_STAMP = .deploy_stamp
SSH_KEY = $(HOME)/.ssh/cheri_fir_ed25519
SSH = ssh -n -i $(SSH_KEY) -o IdentitiesOnly=yes -o BatchMode=yes -p $(TARGET_PORT) $(TARGET_USER)@$(TARGET_DEST)
SCP = scp -i $(SSH_KEY) -o IdentitiesOnly=yes -o BatchMode=yes -P $(TARGET_PORT)

# test-related
GOLDEN_SCRIPT = tests/scripts/gen_golden_vectors.py
GOLDEN_HEADER = tests/golden_vectors.h
TEST_COMMON_SRC = tests/common/test_helpers.c
TEST_DEPS = tests/common/test_helpers.h $(GOLDEN_HEADER) fir.h
TEST_REMOTE_OUT = $(TARGET_DIR)/$(OUT_DIR)

.DEFAULT_GOAL := build
build: $(BINS)

start-qemu:
	$(CHERIBUILD) $(CHERIBUILD_QEMU_TARGET) --run/ssh-forwarding-port $(TARGET_PORT)

# compiling of binary in given ABI
define BIN_RULE
$(OUT_DIR)/$(1)/fir_%: fir.h fir_main.c fir_impl_%.c Makefile | $(OUT_DIR)/$(1)
	$$(CC) $$(FLAGS_$(1)) fir_impl_$$*.c fir_main.c -o $$@
endef

define TEST_RULE
$(OUT_DIR)/$(1)/%_$(2): tests/%.c $(TEST_COMMON_SRC) $(TEST_DEPS) fir_impl_$(2).c Makefile | $(OUT_DIR)/$(1)
	$$(CC) $$(FLAGS_$(1)) $$(TEST_FLAGS) tests/$$*.c $(TEST_COMMON_SRC) fir_impl_$(2).c -o $$@
endef

# allows for `make out/purecap/fir_conv` and similar
$(foreach abi,$(ABIS),$(eval $(call BIN_RULE,$(abi))))

# allows for `make out/purecap/test_fir_conv` and similar
$(foreach abi,$(ABIS),$(foreach impl,$(IMPLS),$(eval $(call TEST_RULE,$(abi),$(impl)))))

$(addprefix $(OUT_DIR)/,$(ABIS)):
	mkdir -p $@

# allows for `make purecap` `make hybrid` and `make plain` rules
$(ABIS): %: $(foreach impl,$(IMPLS),$(OUT_DIR)/%/fir_$(impl))

test-build: $(TEST_BINS)

golden:
	$(PYTHON) $(GOLDEN_SCRIPT)

$(GOLDEN_HEADER): $(GOLDEN_SCRIPT)
	$(PYTHON) $(GOLDEN_SCRIPT)

# one-time: generate ssh key for easy target access and install it on the target
setup-ssh:
	@mkdir -p $(dir $(SSH_KEY))
	@test -f $(SSH_KEY) || ssh-keygen -t ed25519 -N "" -f $(SSH_KEY)
	@echo "Installing $(SSH_KEY).pub in the guest..."
	@ssh -p $(TARGET_PORT) $(TARGET_USER)@$(TARGET_DEST) \
		'mkdir -p ~/.ssh && chmod 700 ~/.ssh && cat >> ~/.ssh/authorized_keys && chmod 600 ~/.ssh/authorized_keys' \
		< $(SSH_KEY).pub
	@echo "Done. You can now run 'make test'."

# deploys binaries on qemu
deploy: $(DEPLOY_STAMP)

$(DEPLOY_STAMP): $(BINS) $(TEST_BINS) Makefile
	$(SSH) "mkdir -p $(TARGET_DIR)"
	$(SCP) -pr $(OUT_DIR) $(TARGET_USER)@$(TARGET_DEST):$(TARGET_DIR)
	touch $@

test: deploy
	@failed=0; \
	for abi in $(ABIS); do \
		for impl in $(IMPLS); do \
			for suite in $(TEST_SUITES); do \
				echo "===== $$abi / $$impl / $$suite ====="; \
				$(SSH) "$(TEST_REMOTE_OUT)/$$abi/$${suite}_$${impl}" || failed=1; \
			done; \
		done; \
	done; \
	exit $$failed

clean:
	rm -rf $(OUT_DIR) $(DEPLOY_STAMP)

help:
	@echo "Usage: make [target]"
	@echo
	@echo "Targets:"
	@echo "  build                         Build all ABI/impl binaries (default)"
	@echo "  start-qemu                    Starts CheriBSD in QEMU"
	@echo "  purecap                       Build purecap binaries"
	@echo "  hybrid                        Build hybrid binaries"
	@echo "  plain                         Build plain RV64 binaries"
	@echo "  out/<abi>/fir_<impl>          Build one binary, e.g. out/purecap/fir_conv"
	@echo "  out/<abi>/test_<suite>_<impl> Build one test binary, e.g. out/purecap/test_fir_conv"
	@echo "  test-build                    Build all ABI/impl/test-suite binaries"
	@echo "  golden                        Regenerate tests/golden_vectors.h"
	@echo "  setup-ssh                     Generate and deploy ssh key for the ssh target access"
	@echo "  deploy                        Build and copy out/ directory to the guest (scp, port $(TARGET_PORT))"
	@echo "  test                          Deploy and run all test binaries on the guest (ssh, port $(TARGET_PORT))"
	@echo "  clean                         Delete out/ and .deploy_stamp on host"

.PHONY: build $(ABIS) test-build golden setup-ssh deploy test clean help

.DELETE_ON_ERROR:

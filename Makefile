KDIR      ?= $(HOME)/OSS/common
WORKSPACE ?= $(HOME)/OSS
ARCH      := arm64

obj-m := cpu_identity_spoof.o

CLANG_PREBUILT_BIN := $(shell grep -E "^CLANG_PREBUILT_BIN=" $(WORKSPACE)/common/build.config.common 2>/dev/null | cut -d= -f2 | head -1)

ifneq ($(CLANG_PREBUILT_BIN),)
  CLANG_PATH := $(WORKSPACE)/$(CLANG_PREBUILT_BIN)
else
  CLANG_PATH := $(shell ls -d $(WORKSPACE)/prebuilts/clang/host/linux-x86/clang-r*/bin 2>/dev/null | sort -V | tail -1)
endif

CC            := $(CLANG_PATH)/clang
CLANG_TRIPLE  := aarch64-linux-gnu-
CROSS_COMPILE := aarch64-linux-gnu-
LLVM          := 1

EXTRA_CFLAGS := --target=aarch64-linux-gnu -Wno-unused-variable -Wno-unused-function -Wno-unused-command-line-argument

.PHONY: all clean check-clang

all:
	@if [ -z "$(CLANG_PATH)" ]; then echo "ERROR: GKI Clang not found"; exit 1; fi
	PATH="$(CLANG_PATH):$$PATH" $(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=$(ARCH) CC=$(CC) CLANG_TRIPLE=$(CLANG_TRIPLE) CROSS_COMPILE=$(CROSS_COMPILE) LLVM=1 LLVM_IAS=1 EXTRA_CFLAGS="$(EXTRA_CFLAGS)" modules
	$(CLANG_PATH)/llvm-strip --strip-debug cpu_identity_spoof.ko
	ls -lh cpu_identity_spoof.ko

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean

check-clang:
	@test -x "$(CLANG_PATH)/clang" || { echo "GKI Clang not found"; exit 1; }
	$(CLANG_PATH)/clang --version
	@grep -E "^CONFIG_CFI_CLANG=|^CONFIG_KPROBES=" $(KDIR)/.config || true

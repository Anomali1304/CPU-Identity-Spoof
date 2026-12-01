# CPU Identity Spoof

A lightweight out-of-tree Linux kernel module for ARM64 devices using the MediaTek MT6789 platform.

## Overview

The module hooks the kernel's `seq_printf()` function with a kprobe. While the kernel generates `/proc/cpuinfo`, it changes the reported CPU part value for logical CPU6 to `0xD05`, the Arm Cortex-A55 part number.

All other CPU entries remain unchanged.

## Behavior

- Target: logical CPU6.
- Reported CPU part: `0xD05`.
- Interface affected: `/proc/cpuinfo`.
- Hook: kprobe on `seq_printf`.
- Build output: `cpu_identity_spoof.ko`.

This changes the text reported by `/proc/cpuinfo` only. It does not change the physical CPU, MIDR_EL1, hardware capabilities, scheduler topology, CPU capacity, or device-tree configuration.

## Build

GitHub Actions builds the module against the Android Common Kernel 5.10 GKI source tree.

The workflow uses the Clang toolchain provided by the GKI manifest, runs `gki_defconfig` and `modules_prepare`, then builds the external module. It does not build the kernel image.

Run the **Build CPU Identity Spoof** workflow manually from the Actions tab, or push a change to the source, Makefile, or workflow.

The generated artifact contains:

```text
cpu_identity_spoof.ko
```

The build strips debug information before uploading the module.

## Installation

Copy the module to the device and load it as root:

```sh
adb push cpu_identity_spoof.ko /data/local/tmp/
adb shell su -c 'insmod /data/local/tmp/cpu_identity_spoof.ko'
```

Check the reported CPU part:

```sh
adb shell su -c "grep -A3 -B2 'CPU part' /proc/cpuinfo"
```

Unload the module:

```sh
adb shell su -c 'rmmod cpu_identity_spoof'
```

## Compatibility

The module targets ARM64 Linux 5.10 kernels with kprobes enabled. Successful compilation against GKI headers does not guarantee compatibility with every vendor kernel. The running kernel must support the required kprobe target and compatible module ABI.

## License

GPL-2.0

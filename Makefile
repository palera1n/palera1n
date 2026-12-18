.PHONY: all clean

WITH_GUI          ?= 0
WITH_TUI          ?= 0
WITH_RAMDISK      ?= 1
WITH_BINPACK      ?= 1
WITH_STATIC       ?= 0
WITH_CIDERRAIN    ?= 0
FORCE_STATIC_WX   ?= 0
BUILD_TYPE        ?= Debug

CMAKE_SYSROOT     ?=
CROSS_HOST_TRIPLE ?=
JOBS              ?= 1

PLATFORM ?= host

UNAME_S := $(shell uname -s)

ifneq ($(strip $(CROSS_HOST_TRIPLE)),)
	CROSS_ARCH := $(firstword $(subst -, ,$(CROSS_HOST_TRIPLE)))

	TOOLCHAIN_PREFIX := $(CROSS_HOST_TRIPLE)
	TOOLCHAIN_DIR    := $(CURDIR)/$(TOOLCHAIN_PREFIX)
	TOOLCHAIN_BIN    := $(TOOLCHAIN_DIR)/bin

	export PATH := $(TOOLCHAIN_BIN):$(PATH)

	CC  := $(TOOLCHAIN_PREFIX)-gcc
	CXX := $(TOOLCHAIN_PREFIX)-g++
	export CC CXX

	ifeq ($(strip $(CMAKE_SYSROOT)),)
		CMAKE_SYSROOT := $(shell $(TOOLCHAIN_BIN)/$(TOOLCHAIN_PREFIX)-gcc -print-sysroot 2>/dev/null)
	endif

	CMAKE_CROSS_ARGS := \
		-DCMAKE_SYSTEM_NAME=Linux \
		-DCMAKE_SYSTEM_PROCESSOR="$(CROSS_ARCH)" \
		-DCMAKE_C_COMPILER="$(TOOLCHAIN_BIN)/$(CC)" \
		-DCMAKE_CXX_COMPILER="$(TOOLCHAIN_BIN)/$(CXX)"
else
	CMAKE_CROSS_ARGS :=
endif

ifeq ($(PLATFORM),iphoneos)
	ifneq ($(UNAME_S),Darwin)
		$(error iOS targets are only supported on macOS)
	endif

	CMAKE_GENERATOR := -G Xcode
	APPLE_SYSROOT := $(shell xcrun --sdk iphoneos --show-sdk-path)

	CMAKE_PLATFORM_ARGS := \
		-DCMAKE_SYSTEM_NAME=iOS \
		-DCMAKE_OSX_SYSROOT="$(APPLE_SYSROOT)" \
		-DCMAKE_OSX_ARCHITECTURES=arm64

else ifeq ($(UNAME_S),Windows_NT)
	CMAKE_GENERATOR := -G "MinGW Makefiles"
else
	CMAKE_GENERATOR :=
endif

CMAKE_ARGS := \
	$(CMAKE_GENERATOR) \
	-DCROSS_HOST_TRIPLE="$(CROSS_HOST_TRIPLE)" \
	-DCMAKE_BUILD_TYPE="$(BUILD_TYPE)" \
	-DWITH_GUI=$(WITH_GUI) \
	-DFORCE_STATIC_WX=$(FORCE_STATIC_WX) \
	-DWITH_TUI=$(WITH_TUI) \
	-DWITH_RAMDISK=$(WITH_RAMDISK) \
	-DWITH_BINPACK=$(WITH_BINPACK) \
	-DWITH_STATIC=$(WITH_STATIC) \
	-DWITH_CIDERRAIN=$(WITH_CIDERRAIN) \
	$(CMAKE_CROSS_ARGS) \
	$(CMAKE_PLATFORM_ARGS)

ifneq ($(strip $(CMAKE_SYSROOT)),)
	CMAKE_ARGS += -DCMAKE_SYSROOT="$(CMAKE_SYSROOT)"
endif

ifneq ($(strip $(JOBS)),)
	BUILD_ARGS := --parallel $(JOBS)
endif

all: palera1n

palera1n:
	@cmake -S . -B build $(CMAKE_ARGS)
	@cmake --build build $(BUILD_ARGS)
ifeq ($(PLATFORM),iphoneos)
	@codesign --force --sign - --entitlements resources/entitlements.xml build/Debug-iphoneos/palera1n.app/palera1n
endif
ifneq ($(strip $(CMAKE_SYSROOT)),)
	@$(TOOLCHAIN_PREFIX)-strip -s build/palera1n || true
else ifeq ($(PLATFORM),Linux)
	@strip -s build/palera1n || true
else ifeq ($(PLATFORM),macos)
	@strip -x build/palera1n || true
	@strip -x build/palera1n.app/Contents/MacOS/palera1n || true
else ifeq ($(PLATFORM),iphoneos)
	@strip -s build/Debug-iphoneos/palera1n.app/palera1n || true
endif

package: palera1n
	cpack --config build/CPackConfig.cmake -C $(BUILD_TYPE)

clean:
	@rm -rf build src/gen apple-include-*
	@if [ -d 1stparty/libciderra1n ]; then \
		$(MAKE) -C 1stparty/libciderra1n clean; \
	fi
	@$(MAKE) -C 1stparty/libopenra1n clean

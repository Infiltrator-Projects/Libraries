# SPDX-License-Identifier: GPL-3.0-or-later
# Standalone Linux ELF sample. Only the verification host uses the operating system loader.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
CXX ?= c++
MODULE := $(strip $(file <MODULE))
OUTPUT := build/$(MODULE).so
HEADERS := $(wildcard *.hpp include/infiltratr/*.h)
FLAGS := -std=c++20 -O2 -Iinclude -I. -Wall -Wextra -Wpedantic -Werror -Wshadow
PROVIDER := -ffreestanding -fno-builtin -fno-exceptions -fno-rtti -fPIC -fvisibility=hidden \
	-fno-threadsafe-statics -fno-asynchronous-unwind-tables -fno-unwind-tables \
	-fno-stack-protector -nostdlib -shared -Wl,-z,defs,-z,noexecstack,-z,relro,-z,now
.PHONY: all check audit clean
all: audit

build:
	mkdir -p $@

$(OUTPUT): provider.cpp $(HEADERS) Makefile MODULE | build
	$(CXX) $(FLAGS) $(PROVIDER) $< -o "$@"

audit: $(OUTPUT)
	sha256sum --check CONTRACT.sha256
	LC_ALL=C readelf -d "$<" > build/dynamic.txt
	nm -D --undefined-only "$<" > build/imports.txt
	nm -D --defined-only --format=posix "$<" > build/exports.txt
	@test -s build/exports.txt
	@if grep -Ev '^(infiltrator_filesystem_api_v2|infiltratr_datatype_provider_v1|infiltratr_temporal_(resource_metadata|clock_provider|calendar_provider)_v1) ' build/exports.txt; then exit 1; fi
	@test ! -s build/imports.txt || { cat build/imports.txt; exit 1; }
	@if grep -E '\((NEEDED|INIT|FINI|INIT_ARRAY|FINI_ARRAY|PREINIT_ARRAY|TEXTREL|RPATH|RUNPATH)\)' build/dynamic.txt; then exit 1; fi

build/check: tests/check.cpp $(wildcard tests/*.hpp) $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $< -ldl -o "$@"

check: audit build/check
	./build/check "./$(OUTPUT)"

clean:
	rm -rf build

// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Local verification host. Only open modules you just built yourself.
#include "identity.hpp"
#ifdef NDEBUG
#error "Provider checks require assertions"
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>

template <class Entry> auto load(void *module, const char *name)
{
    void *symbol = dlsym(module, name);
    assert(symbol);
    Entry entry{};
    static_assert(sizeof(entry) == sizeof(symbol));
    std::memcpy(&entry, &symbol, sizeof(entry));
    auto value = entry();
    assert(value);
    return value;
}

void verify(void *module);

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    void *module = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!module) {
        std::fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
    verify(module);
    assert(dlclose(module) == 0);
    std::puts("Passed " SAMPLE_ID);
}

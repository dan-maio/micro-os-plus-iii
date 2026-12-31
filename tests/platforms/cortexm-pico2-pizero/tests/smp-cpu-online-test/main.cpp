/*
 * This file is part of the µOS++ project (https://micro-os-plus.github.io/).
 * Copyright (c) 2026 Liviu Ionescu. All rights reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose is hereby granted, under the terms of the MIT license.
 *
 * If a copy of the license was not distributed with this file, it can be
 * obtained from https://opensource.org/licenses/mit.
 */

// The portable smp-cpu-online-test (tests/sources/smp-cpu-online-test/), with core 1 started.

#include <rp2350-smp-start.hpp>

#define os_main uos_portable_test_main
#include "../../../../sources/smp-cpu-online-test/main.cpp"

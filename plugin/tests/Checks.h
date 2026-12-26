// Clinamen — engine tests: what their files share. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string>

/** Prints [ok] or [FAIL] and counts the failures. */
void check (bool ok, const std::string& what);

/** The C++ engine against what the web's gave (tests/web/reference). */
void referenceTests (double sampleRate);

/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#pragma once

#include "common/basic_types.h"

namespace MouseInput {

// Convert a pixel coordinate to the 0..65535 absolute coordinate range used
// by Windows SendInput. The returned value maps back to the requested pixel
// under Windows' floor(normalized * size / 65536) rule.
UInt32 normalizeAbsoluteCoordinate(SInt32 pixel, SInt32 origin, SInt32 size);

} // namespace MouseInput

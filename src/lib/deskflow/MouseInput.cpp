/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "deskflow/MouseInput.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace MouseInput {

UInt32 normalizeAbsoluteCoordinate(SInt32 pixel, SInt32 origin, SInt32 size)
{
  if (size <= 0) {
    return 0;
  }

  const auto offset =
      std::clamp<std::int64_t>(static_cast<std::int64_t>(pixel) - origin, 0, static_cast<std::int64_t>(size) - 1);
  const auto normalized =
      static_cast<std::int64_t>(std::floor((static_cast<double>(offset) + 0.5) * 65536.0 / static_cast<double>(size)));
  return static_cast<UInt32>(std::clamp<std::int64_t>(normalized, 0, 65535));
}

} // namespace MouseInput

/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "deskflow/MonitorRectProtocol.h"

#include <bit>

namespace {

UInt32 encodeSigned(SInt32 value)
{
  return std::bit_cast<UInt32>(value);
}

SInt32 decodeSigned(UInt32 value)
{
  return std::bit_cast<SInt32>(value);
}

} // namespace

namespace MonitorRectProtocol {

std::vector<UInt32> encode(const std::vector<MonitorRect> &rects)
{
  std::vector<UInt32> values;
  values.reserve(rects.size() * 4);
  for (const auto &rect : rects) {
    values.push_back(encodeSigned(rect.x));
    values.push_back(encodeSigned(rect.y));
    values.push_back(encodeSigned(rect.w));
    values.push_back(encodeSigned(rect.h));
  }
  return values;
}

bool decode(const std::vector<UInt32> &values, std::vector<MonitorRect> &rects)
{
  std::vector<MonitorRect> decoded;
  if (values.size() % 4 != 0 || values.size() / 4 > kMaxMonitorRects) {
    rects.clear();
    return false;
  }

  decoded.reserve(values.size() / 4);
  for (std::size_t i = 0; i < values.size(); i += 4) {
    MonitorRect rect = {
        decodeSigned(values[i]), decodeSigned(values[i + 1]), decodeSigned(values[i + 2]), decodeSigned(values[i + 3])
    };
    if (rect.w > 0 && rect.h > 0) {
      decoded.push_back(rect);
    }
  }

  rects.swap(decoded);
  return true;
}

} // namespace MonitorRectProtocol

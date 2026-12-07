/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "deskflow/MonitorRectProtocol.h"

#include <algorithm>
#include <bit>
#include <cstdint>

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

ClipResult clipToBounds(const std::vector<MonitorRect> &rects, const MonitorRect &bounds)
{
  ClipResult result;
  result.rects.reserve(rects.size());

  const auto boundsRight = static_cast<std::int64_t>(bounds.x) + bounds.w;
  const auto boundsBottom = static_cast<std::int64_t>(bounds.y) + bounds.h;
  for (const auto &rect : rects) {
    const auto left = std::max<std::int64_t>(rect.x, bounds.x);
    const auto top = std::max<std::int64_t>(rect.y, bounds.y);
    const auto right = std::min(static_cast<std::int64_t>(rect.x) + rect.w, boundsRight);
    const auto bottom = std::min(static_cast<std::int64_t>(rect.y) + rect.h, boundsBottom);
    if (right <= left || bottom <= top) {
      ++result.droppedCount;
      continue;
    }

    MonitorRect clipped = {
        static_cast<SInt32>(left), static_cast<SInt32>(top), static_cast<SInt32>(right - left),
        static_cast<SInt32>(bottom - top)
    };
    if (clipped != rect) {
      ++result.clippedCount;
    }
    result.rects.push_back(clipped);
  }

  return result;
}

bool areConnected(const std::vector<MonitorRect> &rects)
{
  if (rects.size() <= 1) {
    return true;
  }

  const auto adjacent = [](const MonitorRect &a, const MonitorRect &b) {
    const auto aRight = static_cast<std::int64_t>(a.x) + a.w;
    const auto bRight = static_cast<std::int64_t>(b.x) + b.w;
    const auto aBottom = static_cast<std::int64_t>(a.y) + a.h;
    const auto bBottom = static_cast<std::int64_t>(b.y) + b.h;
    const bool horizontal = std::max<std::int64_t>(a.x, b.x) <= std::min(aRight, bRight) &&
                            std::max<std::int64_t>(a.y, b.y) < std::min(aBottom, bBottom);
    const bool vertical = std::max<std::int64_t>(a.y, b.y) <= std::min(aBottom, bBottom) &&
                          std::max<std::int64_t>(a.x, b.x) < std::min(aRight, bRight);
    return horizontal || vertical;
  };

  std::vector<bool> visited(rects.size(), false);
  std::vector<std::size_t> pending = {0};
  visited[0] = true;
  for (std::size_t i = 0; i < pending.size(); ++i) {
    const auto current = pending[i];
    for (std::size_t candidate = 0; candidate < rects.size(); ++candidate) {
      if (!visited[candidate] && adjacent(rects[current], rects[candidate])) {
        visited[candidate] = true;
        pending.push_back(candidate);
      }
    }
  }

  return pending.size() == rects.size();
}

} // namespace MonitorRectProtocol

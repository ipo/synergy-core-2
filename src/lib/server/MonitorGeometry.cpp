/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "server/MonitorGeometry.h"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace {

SInt32 clampCoordinate(SInt32 value, SInt32 origin, SInt32 size)
{
  if (size <= 0) {
    return value;
  }

  const auto low = static_cast<std::int64_t>(origin);
  const auto high = low + static_cast<std::int64_t>(size) - 1;
  return static_cast<SInt32>(std::clamp(static_cast<std::int64_t>(value), low, high));
}

const MonitorRect *findContaining(const std::vector<MonitorRect> &rects, SInt32 x, SInt32 y)
{
  for (const auto &rect : rects) {
    if (MonitorGeometry::contains(rect, x, y)) {
      return &rect;
    }
  }
  return nullptr;
}

} // namespace

namespace MonitorGeometry {

bool contains(const MonitorRect &rect, SInt32 x, SInt32 y)
{
  if (rect.w <= 0 || rect.h <= 0) {
    return false;
  }

  const auto right = static_cast<std::int64_t>(rect.x) + rect.w;
  const auto bottom = static_cast<std::int64_t>(rect.y) + rect.h;
  return x >= rect.x && y >= rect.y && static_cast<std::int64_t>(x) < right && static_cast<std::int64_t>(y) < bottom;
}

void clampPoint(SInt32 &x, SInt32 &y, const std::vector<MonitorRect> &rects)
{
  if (rects.empty() || findContaining(rects, x, y) != nullptr) {
    return;
  }

  long double bestDistance = std::numeric_limits<long double>::max();
  SInt32 bestX = x;
  SInt32 bestY = y;
  for (const auto &rect : rects) {
    if (rect.w <= 0 || rect.h <= 0) {
      continue;
    }

    const SInt32 candidateX = clampCoordinate(x, rect.x, rect.w);
    const SInt32 candidateY = clampCoordinate(y, rect.y, rect.h);
    const auto dx = static_cast<long double>(x) - candidateX;
    const auto dy = static_cast<long double>(y) - candidateY;
    const auto distance = dx * dx + dy * dy;
    if (distance < bestDistance) {
      bestDistance = distance;
      bestX = candidateX;
      bestY = candidateY;
    }
  }

  x = bestX;
  y = bestY;
}

void clampMove(
    SInt32 xOld, SInt32 yOld, SInt32 &xNew, SInt32 &yNew, SInt32 ax, SInt32 ay, SInt32 aw, SInt32 ah,
    const std::vector<MonitorRect> &rects
)
{
  xNew = clampCoordinate(xNew, ax, aw);
  yNew = clampCoordinate(yNew, ay, ah);

  if (rects.empty() || findContaining(rects, xNew, yNew) != nullptr) {
    return;
  }

  if (const auto *oldRect = findContaining(rects, xOld, yOld); oldRect != nullptr) {
    xNew = clampCoordinate(xNew, oldRect->x, oldRect->w);
    yNew = clampCoordinate(yNew, oldRect->y, oldRect->h);
  } else {
    clampPoint(xNew, yNew, rects);
  }
}

void clampExitCoordinate(
    SInt32 xOld, SInt32 yOld, bool horizontalExit, SInt32 &xNew, SInt32 &yNew, const std::vector<MonitorRect> &rects
)
{
  const auto *oldRect = findContaining(rects, xOld, yOld);
  if (oldRect == nullptr) {
    return;
  }

  if (horizontalExit) {
    yNew = clampCoordinate(yNew, oldRect->y, oldRect->h);
  } else {
    xNew = clampCoordinate(xNew, oldRect->x, oldRect->w);
  }
}

} // namespace MonitorGeometry

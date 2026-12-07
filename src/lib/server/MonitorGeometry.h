/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#pragma once

#include "deskflow/MonitorRect.h"

#include <vector>

namespace MonitorGeometry {

bool contains(const MonitorRect &rect, SInt32 x, SInt32 y);

void clampPoint(SInt32 &x, SInt32 &y, const std::vector<MonitorRect> &rects);

void clampMove(
    SInt32 xOld, SInt32 yOld, SInt32 &xNew, SInt32 &yNew, SInt32 ax, SInt32 ay, SInt32 aw, SInt32 ah,
    const std::vector<MonitorRect> &rects
);

void clampExitCoordinate(
    SInt32 xOld, SInt32 yOld, bool horizontalExit, SInt32 &xNew, SInt32 &yNew, const std::vector<MonitorRect> &rects
);

} // namespace MonitorGeometry

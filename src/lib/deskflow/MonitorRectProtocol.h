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

namespace MonitorRectProtocol {

constexpr std::size_t kMaxMonitorRects = 64;

std::vector<UInt32> encode(const std::vector<MonitorRect> &rects);
bool decode(const std::vector<UInt32> &values, std::vector<MonitorRect> &rects);

} // namespace MonitorRectProtocol

/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#pragma once

#include "base/EventTypes.h"

struct MonitorRect
{
  SInt32 x;
  SInt32 y;
  SInt32 w;
  SInt32 h;

  bool operator==(const MonitorRect &) const = default;
};

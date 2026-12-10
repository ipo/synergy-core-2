/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#pragma once

class WindowsPowerState
{
public:
  enum class Action
  {
    None,
    Suspend,
    Resume,
  };

  Action onSystemSuspend();
  Action onSystemResumeAutomatic();
  Action onSystemResumeUser();
  Action onTimeChange();
  Action onLidStateChanged(bool lidClosed);
  Action onConsoleDisplayStateChanged(bool displayOff);

  bool isSuspended() const;
  bool isSystemSuspended() const;
  bool isLidClosed() const;
  bool isDisplayOff() const;

private:
  Action updateSuspendedState();

  bool m_systemSuspended = false;
  bool m_lidClosed = false;
  bool m_displayOff = false;
  bool m_effectiveSuspended = false;
};

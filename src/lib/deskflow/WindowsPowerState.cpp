/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "deskflow/WindowsPowerState.h"

WindowsPowerState::Action WindowsPowerState::onSystemSuspend()
{
  m_systemSuspended = true;
  return updateSuspendedState();
}

WindowsPowerState::Action WindowsPowerState::onSystemResumeAutomatic()
{
  // Modern Standby periodically fires PBT_APMRESUMEAUTOMATIC for background
  // maintenance while the display stays off. Stay suspended until an
  // interactive resume or display-on notification arrives.
  if (!m_displayOff) {
    m_systemSuspended = false;
  }
  return updateSuspendedState();
}

WindowsPowerState::Action WindowsPowerState::onSystemResumeUser()
{
  m_systemSuspended = false;
  return updateSuspendedState();
}

WindowsPowerState::Action WindowsPowerState::onTimeChange()
{
  // Preserve the Windows 10 WM_TIMECHANGE resume fallback without allowing
  // background clock syncs to reconnect while the display is off or lid closed.
  if (!m_displayOff) {
    m_systemSuspended = false;
  }
  return updateSuspendedState();
}

WindowsPowerState::Action WindowsPowerState::onLidStateChanged(bool lidClosed)
{
  m_lidClosed = lidClosed;
  return updateSuspendedState();
}

WindowsPowerState::Action WindowsPowerState::onConsoleDisplayStateChanged(bool displayOff)
{
  m_displayOff = displayOff;
  if (!displayOff) {
    // An active console display indicates the system is awake and interactive.
    m_systemSuspended = false;
  }
  return updateSuspendedState();
}

bool WindowsPowerState::isSuspended() const
{
  return m_effectiveSuspended;
}

bool WindowsPowerState::isSystemSuspended() const
{
  return m_systemSuspended;
}

bool WindowsPowerState::isLidClosed() const
{
  return m_lidClosed;
}

bool WindowsPowerState::isDisplayOff() const
{
  return m_displayOff;
}

WindowsPowerState::Action WindowsPowerState::updateSuspendedState()
{
  const bool nextSuspended = m_systemSuspended || (m_lidClosed && m_displayOff);
  if (nextSuspended == m_effectiveSuspended) {
    return Action::None;
  }

  m_effectiveSuspended = nextSuspended;
  return m_effectiveSuspended ? Action::Suspend : Action::Resume;
}

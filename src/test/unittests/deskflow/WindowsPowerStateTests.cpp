#include "deskflow/WindowsPowerState.h"

#include <gtest/gtest.h>

TEST(WindowsPowerStateTests, lidClosedWithDisplayOffSuspendsAndResumesOnOpen)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onLidStateChanged(true), WindowsPowerState::Action::None);
  EXPECT_FALSE(state.isSuspended());

  EXPECT_EQ(state.onConsoleDisplayStateChanged(true), WindowsPowerState::Action::Suspend);
  EXPECT_TRUE(state.isSuspended());

  // Duplicate notifications should not re-emit suspend.
  EXPECT_EQ(state.onSystemSuspend(), WindowsPowerState::Action::None);
  EXPECT_TRUE(state.isSuspended());

  // Background Modern Standby maintenance wakes while lid is closed must not reconnect.
  EXPECT_EQ(state.onSystemResumeAutomatic(), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onTimeChange(), WindowsPowerState::Action::None);
  EXPECT_TRUE(state.isSuspended());

  // Opening lid + turning display back on resumes cleanly.
  EXPECT_EQ(state.onLidStateChanged(false), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onConsoleDisplayStateChanged(false), WindowsPowerState::Action::Resume);
  EXPECT_FALSE(state.isSuspended());
}

TEST(WindowsPowerStateTests, lidClosedWhileDockedWithDisplayOnStaysConnected)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onConsoleDisplayStateChanged(false), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onLidStateChanged(true), WindowsPowerState::Action::None);
  EXPECT_FALSE(state.isSuspended());
}

TEST(WindowsPowerStateTests, desktopDisplayIdleOffStaysConnectedForWakeOnMouse)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onConsoleDisplayStateChanged(true), WindowsPowerState::Action::None);
  EXPECT_FALSE(state.isSuspended());

  EXPECT_EQ(state.onConsoleDisplayStateChanged(false), WindowsPowerState::Action::None);
  EXPECT_FALSE(state.isSuspended());
}

TEST(WindowsPowerStateTests, modernStandbyWithOpenLidIgnoresDarkBackgroundWake)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onConsoleDisplayStateChanged(true), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onSystemSuspend(), WindowsPowerState::Action::Suspend);
  EXPECT_TRUE(state.isSuspended());

  // Dark background maintenance wakeup must stay suspended.
  EXPECT_EQ(state.onSystemResumeAutomatic(), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onTimeChange(), WindowsPowerState::Action::None);
  EXPECT_TRUE(state.isSuspended());

  // Display turning back on resumes even if PBT_APMRESUMESUSPEND is delayed.
  EXPECT_EQ(state.onConsoleDisplayStateChanged(false), WindowsPowerState::Action::Resume);
  EXPECT_FALSE(state.isSuspended());
}

TEST(WindowsPowerStateTests, userResumeClearsSuspendWhenLidOpen)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onConsoleDisplayStateChanged(true), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onSystemSuspend(), WindowsPowerState::Action::Suspend);
  EXPECT_TRUE(state.isSuspended());

  EXPECT_EQ(state.onSystemResumeUser(), WindowsPowerState::Action::Resume);
  EXPECT_FALSE(state.isSuspended());
}

TEST(WindowsPowerStateTests, userResumeDoesNotReconnectWhileLidClosedAndDisplayOff)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onLidStateChanged(true), WindowsPowerState::Action::None);
  EXPECT_EQ(state.onConsoleDisplayStateChanged(true), WindowsPowerState::Action::Suspend);
  EXPECT_EQ(state.onSystemSuspend(), WindowsPowerState::Action::None);

  EXPECT_EQ(state.onSystemResumeUser(), WindowsPowerState::Action::None);
  EXPECT_TRUE(state.isSuspended());

  EXPECT_EQ(state.onLidStateChanged(false), WindowsPowerState::Action::Resume);
  EXPECT_FALSE(state.isSuspended());
}

TEST(WindowsPowerStateTests, legacySystemSuspendResumesOnAutomaticOrTimeChangeWhenDisplayStateUnknown)
{
  WindowsPowerState state;

  EXPECT_EQ(state.onSystemSuspend(), WindowsPowerState::Action::Suspend);
  EXPECT_EQ(state.onSystemResumeAutomatic(), WindowsPowerState::Action::Resume);
  EXPECT_FALSE(state.isSuspended());

  EXPECT_EQ(state.onSystemSuspend(), WindowsPowerState::Action::Suspend);
  EXPECT_EQ(state.onTimeChange(), WindowsPowerState::Action::Resume);
  EXPECT_FALSE(state.isSuspended());
}

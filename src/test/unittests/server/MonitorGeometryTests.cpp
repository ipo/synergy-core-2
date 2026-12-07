#include "server/MonitorGeometry.h"

#include <gtest/gtest.h>

namespace {

const std::vector<MonitorRect> kLShape = {
    {0, 0, 3413, 1440},
    {3413, 0, 1440, 2560},
};

TEST(MonitorGeometryTests, preservesPointsInsideEitherMonitor)
{
  SInt32 x = 3500;
  SInt32 y = 2000;
  MonitorGeometry::clampMove(3300, 1000, x, y, 0, 0, 4853, 2560, kLShape);
  EXPECT_EQ(x, 3500);
  EXPECT_EQ(y, 2000);
}

TEST(MonitorGeometryTests, slidesAlongBottomOfShorterMonitor)
{
  SInt32 x = 120;
  SInt32 y = 1500;
  MonitorGeometry::clampMove(100, 1430, x, y, 0, 0, 4853, 2560, kLShape);
  EXPECT_EQ(x, 120);
  EXPECT_EQ(y, 1439);
}

TEST(MonitorGeometryTests, slidesAlongLeftOfTallerMonitor)
{
  SInt32 x = 3300;
  SInt32 y = 2050;
  MonitorGeometry::clampMove(3500, 2000, x, y, 0, 0, 4853, 2560, kLShape);
  EXPECT_EQ(x, 3413);
  EXPECT_EQ(y, 2050);
}

TEST(MonitorGeometryTests, allowsFastFlickAcrossMonitors)
{
  SInt32 x = 3600;
  SInt32 y = 2200;
  MonitorGeometry::clampMove(100, 100, x, y, 0, 0, 4853, 2560, kLShape);
  EXPECT_EQ(x, 3600);
  EXPECT_EQ(y, 2200);
}

TEST(MonitorGeometryTests, recoversFromOldPointInDeadZoneUsingNearestMonitor)
{
  SInt32 x = 3000;
  SInt32 y = 2100;
  MonitorGeometry::clampMove(3000, 2000, x, y, 0, 0, 4853, 2560, kLShape);
  EXPECT_EQ(x, 3413);
  EXPECT_EQ(y, 2100);
}

TEST(MonitorGeometryTests, projectsEntryPointToNearestMonitor)
{
  SInt32 x = 100;
  SInt32 y = 2000;
  MonitorGeometry::clampPoint(x, y, kLShape);
  EXPECT_EQ(x, 100);
  EXPECT_EQ(y, 1439);

  x = 3000;
  y = 2000;
  MonitorGeometry::clampPoint(x, y, kLShape);
  EXPECT_EQ(x, 3413);
  EXPECT_EQ(y, 2000);
}

TEST(MonitorGeometryTests, handlesNegativeMonitorOrigins)
{
  const std::vector<MonitorRect> rects = {
      {-1920, 0, 1920, 1080},
      {0, -373, 2560, 1440},
  };
  EXPECT_TRUE(MonitorGeometry::contains(rects[0], -1920, 0));
  EXPECT_TRUE(MonitorGeometry::contains(rects[1], 100, -373));

  SInt32 x = -100;
  SInt32 y = -200;
  MonitorGeometry::clampMove(-100, 100, x, y, -1920, -373, 4480, 1453, rects);
  EXPECT_EQ(x, -100);
  EXPECT_EQ(y, 0);
}

TEST(MonitorGeometryTests, emptyRectsFallBackToBoundingRectangle)
{
  SInt32 x = 5000;
  SInt32 y = 3000;
  MonitorGeometry::clampMove(100, 100, x, y, 0, 0, 4853, 2560, {});
  EXPECT_EQ(x, 4852);
  EXPECT_EQ(y, 2559);

  x = 100;
  y = 2000;
  MonitorGeometry::clampMove(100, 100, x, y, 0, 0, 4853, 2560, {});
  EXPECT_EQ(x, 100);
  EXPECT_EQ(y, 2000);
}

TEST(MonitorGeometryTests, clampsPerpendicularCoordinateBeforeHorizontalExit)
{
  SInt32 x = -5;
  SInt32 y = 1459;
  MonitorGeometry::clampExitCoordinate(0, 1439, true, x, y, kLShape);
  EXPECT_EQ(x, -5);
  EXPECT_EQ(y, 1439);
}

TEST(MonitorGeometryTests, clampsPerpendicularCoordinateBeforeVerticalExit)
{
  SInt32 x = 3300;
  SInt32 y = 2600;
  MonitorGeometry::clampExitCoordinate(3500, 2559, false, x, y, kLShape);
  EXPECT_EQ(x, 3413);
  EXPECT_EQ(y, 2600);
}

} // namespace

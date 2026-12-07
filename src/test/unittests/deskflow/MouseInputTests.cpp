#include "deskflow/MouseInput.h"

#include <cstdint>
#include <gtest/gtest.h>

namespace {

void expectEveryPixelRoundTrips(SInt32 origin, SInt32 size)
{
  for (SInt32 pixel = origin; pixel < origin + size; ++pixel) {
    const auto normalized = MouseInput::normalizeAbsoluteCoordinate(pixel, origin, size);
    const auto roundTripped =
        origin + static_cast<SInt32>((static_cast<std::uint64_t>(normalized) * static_cast<UInt32>(size)) / 65536u);
    ASSERT_EQ(roundTripped, pixel) << "normalized coordinate " << normalized;
  }
}

TEST(MouseInputTests, everyPixelRoundTripsAcrossVirtualDesktopWidths)
{
  expectEveryPixelRoundTrips(0, 4853);
  expectEveryPixelRoundTrips(-1920, 4480);
}

TEST(MouseInputTests, everyPixelRoundTripsAcrossNegativeOriginVirtualDesktopHeight)
{
  expectEveryPixelRoundTrips(-1120, 2560);
}

TEST(MouseInputTests, clampsCoordinatesToVirtualDesktop)
{
  EXPECT_EQ(
      MouseInput::normalizeAbsoluteCoordinate(-2000, -1920, 4480),
      MouseInput::normalizeAbsoluteCoordinate(-1920, -1920, 4480)
  );
  EXPECT_EQ(
      MouseInput::normalizeAbsoluteCoordinate(3000, -1920, 4480),
      MouseInput::normalizeAbsoluteCoordinate(2559, -1920, 4480)
  );
}

} // namespace

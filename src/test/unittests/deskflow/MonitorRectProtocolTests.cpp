#include "deskflow/MonitorRectProtocol.h"

#include "deskflow/ProtocolUtil.h"
#include "deskflow/protocol_types.h"
#include "io/IStream.h"

#include <algorithm>
#include <cstring>
#include <gtest/gtest.h>

namespace {

class BufferStream : public deskflow::IStream
{
public:
  void close() override
  {
  }

  UInt32 read(void *buffer, UInt32 count) override
  {
    const auto remaining = m_data.size() - m_readOffset;
    const auto readCount = std::min<std::size_t>(remaining, count);
    if (readCount != 0) {
      std::memcpy(buffer, m_data.data() + m_readOffset, readCount);
      m_readOffset += readCount;
    }
    return static_cast<UInt32>(readCount);
  }

  void write(const void *buffer, UInt32 count) override
  {
    const auto *bytes = static_cast<const UInt8 *>(buffer);
    m_data.insert(m_data.end(), bytes, bytes + count);
  }

  void flush() override
  {
  }
  void shutdownInput() override
  {
  }
  void shutdownOutput() override
  {
  }
  void *getEventTarget() const override
  {
    return nullptr;
  }
  bool isReady() const override
  {
    return m_readOffset < m_data.size();
  }
  UInt32 getSize() const override
  {
    return static_cast<UInt32>(m_data.size() - m_readOffset);
  }

private:
  std::vector<UInt8> m_data;
  std::size_t m_readOffset = 0;
};

TEST(MonitorRectProtocolTests, messageRoundTripsNegativeCoordinates)
{
  const std::vector<MonitorRect> expected = {
      {-1920, 0, 1920, 1080},
      {0, -373, 3413, 1440},
      {3413, -373, 1440, 2560},
  };
  auto outgoing = MonitorRectProtocol::encode(expected);

  BufferStream stream;
  ProtocolUtil::writef(&stream, kMsgDMonitorRects, &outgoing);

  std::vector<UInt32> incoming;
  ASSERT_TRUE(ProtocolUtil::readf(&stream, kMsgDMonitorRects, &incoming));
  std::vector<MonitorRect> actual;
  ASSERT_TRUE(MonitorRectProtocol::decode(incoming, actual));
  EXPECT_EQ(actual, expected);
}

TEST(MonitorRectProtocolTests, ignoresNonPositiveRectangles)
{
  const std::vector<MonitorRect> input = {
      {0, 0, 1920, 1080},
      {1920, 0, 0, 1080},
      {1920, 0, 1080, -1},
  };
  std::vector<MonitorRect> actual = {{1, 1, 1, 1}};
  ASSERT_TRUE(MonitorRectProtocol::decode(MonitorRectProtocol::encode(input), actual));
  ASSERT_EQ(actual.size(), 1u);
  EXPECT_EQ(actual.front(), input.front());
}

TEST(MonitorRectProtocolTests, rejectsMalformedOrExcessiveListsAtomically)
{
  std::vector<MonitorRect> actual = {{1, 1, 1, 1}};
  EXPECT_FALSE(MonitorRectProtocol::decode({1, 2, 3}, actual));
  EXPECT_TRUE(actual.empty());

  std::vector<UInt32> excessive((MonitorRectProtocol::kMaxMonitorRects + 1) * 4, 1);
  actual = {{1, 1, 1, 1}};
  EXPECT_FALSE(MonitorRectProtocol::decode(excessive, actual));
  EXPECT_TRUE(actual.empty());
}

TEST(MonitorRectProtocolTests, zeroValidRectanglesClearsFallbackState)
{
  const std::vector<MonitorRect> invalid = {{0, 0, 0, 100}};
  std::vector<MonitorRect> actual = {{1, 1, 1, 1}};
  EXPECT_TRUE(MonitorRectProtocol::decode(MonitorRectProtocol::encode(invalid), actual));
  EXPECT_TRUE(actual.empty());
}

TEST(MonitorRectProtocolTests, clipsPartiallyOverlappingRectsAndDropsDisjointRects)
{
  const std::vector<MonitorRect> input = {
      {-1, 0, 101, 100},
      {100, 50, 101, 51},
      {250, 0, 10, 10},
  };

  const auto result = MonitorRectProtocol::clipToBounds(input, {0, 0, 200, 100});

  const std::vector<MonitorRect> expected = {
      {0, 0, 100, 100},
      {100, 50, 100, 50},
  };
  EXPECT_EQ(result.rects, expected);
  EXPECT_EQ(result.clippedCount, 2u);
  EXPECT_EQ(result.droppedCount, 1u);
}

TEST(MonitorRectProtocolTests, connectedLShapeIsConnected)
{
  EXPECT_TRUE(MonitorRectProtocol::areConnected({
      {0, 0, 1920, 1080},
      {1920, 0, 1080, 1920},
      {1920, 1920, 1080, 1080},
  }));
}

TEST(MonitorRectProtocolTests, cornerOnlyDiagonalTouchIsNotConnected)
{
  EXPECT_FALSE(MonitorRectProtocol::areConnected({
      {0, 0, 1920, 1080},
      {1920, 1080, 1080, 1920},
  }));
}

TEST(MonitorRectProtocolTests, horizontalGapIsNotConnected)
{
  EXPECT_FALSE(MonitorRectProtocol::areConnected({
      {0, 0, 2560, 1440},
      {3413, 0, 1440, 2560},
  }));
}

TEST(MonitorRectProtocolTests, threeMonitorChainIsConnected)
{
  EXPECT_TRUE(MonitorRectProtocol::areConnected({
      {-1920, 0, 1920, 1080},
      {0, 0, 2560, 1440},
      {2560, 500, 1440, 2560},
  }));
}

TEST(MonitorRectProtocolTests, overlappingRectsAreConnected)
{
  EXPECT_TRUE(MonitorRectProtocol::areConnected({
      {0, 0, 1920, 1080},
      {1000, 500, 1920, 1080},
  }));
}

} // namespace

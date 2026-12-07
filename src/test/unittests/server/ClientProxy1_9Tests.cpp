#define TEST_ENV

#include "server/ClientProxy1_9.h"

#include "base/EventTypes.h"
#include "deskflow/AppUtil.h"
#include "deskflow/MonitorRectProtocol.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/protocol_types.h"
#include "io/IStream.h"
#include "mt/Thread.h"
#include "server/Server.h"
#include "test/mock/deskflow/MockEventQueue.h"

#include <algorithm>
#include <cstring>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <vector>

namespace {

using testing::_;
using testing::Invoke;
using testing::NiceMock;
using testing::ReturnRef;

class MemoryWriteStream : public deskflow::IStream
{
public:
  const std::vector<UInt8> &data() const
  {
    return m_data;
  }

  void close() override
  {
  }
  UInt32 read(void *, UInt32) override
  {
    return 0;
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
    return false;
  }
  UInt32 getSize() const override
  {
    return 0;
  }

private:
  std::vector<UInt8> m_data;
};

class DuplexStream : public deskflow::IStream
{
public:
  void appendMessagePayload(const std::vector<UInt8> &message)
  {
    ASSERT_GE(message.size(), 4u);
    m_input.insert(m_input.end(), message.begin() + 4, message.end());
  }

  void close() override
  {
  }
  UInt32 read(void *buffer, UInt32 count) override
  {
    const auto remaining = m_input.size() - m_readOffset;
    const auto readCount = std::min<std::size_t>(remaining, count);
    if (readCount != 0) {
      std::memcpy(buffer, m_input.data() + m_readOffset, readCount);
      m_readOffset += readCount;
    }
    return static_cast<UInt32>(readCount);
  }
  void write(const void *buffer, UInt32 count) override
  {
    const auto *bytes = static_cast<const UInt8 *>(buffer);
    m_output.insert(m_output.end(), bytes, bytes + count);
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
    return const_cast<DuplexStream *>(this);
  }
  bool isReady() const override
  {
    return m_readOffset < m_input.size();
  }
  UInt32 getSize() const override
  {
    return static_cast<UInt32>(m_input.size() - m_readOffset);
  }

private:
  std::vector<UInt8> m_input;
  std::vector<UInt8> m_output;
  std::size_t m_readOffset = 0;
};

class TestClientProxy1_9 : public ClientProxy1_9
{
public:
  using ClientProxy1_9::ClientProxy1_9;

  bool parseHandshake(const char *code)
  {
    return parseHandshakeMessage(reinterpret_cast<const UInt8 *>(code));
  }

  bool parseNormal(const char *code)
  {
    return parseMessage(reinterpret_cast<const UInt8 *>(code));
  }
};

class TestAppUtil : public AppUtil
{
public:
  int run(int, char **) override
  {
    return 0;
  }
  void startNode() override
  {
  }
  std::vector<String> getKeyboardLayoutList() override
  {
    return {};
  }
  String getCurrentLanguageCode() override
  {
    return {};
  }
  void showNotification(const String &, const String &) const override
  {
  }
};

void ensureAppUtilExists()
{
  static TestAppUtil appUtil;
}

class EventQueueHarness
{
public:
  EventQueueHarness()
  {
    m_streamEvents.setEvents(&events);
    m_fileEvents.setEvents(&events);
    m_clipboardEvents.setEvents(&events);
    m_clientProxyEvents.setEvents(&events);
    m_screenEvents.setEvents(&events);

    ON_CALL(events, forIStream()).WillByDefault(ReturnRef(m_streamEvents));
    ON_CALL(events, forFile()).WillByDefault(ReturnRef(m_fileEvents));
    ON_CALL(events, forClipboard()).WillByDefault(ReturnRef(m_clipboardEvents));
    ON_CALL(events, forClientProxy()).WillByDefault(ReturnRef(m_clientProxyEvents));
    ON_CALL(events, forIScreen()).WillByDefault(ReturnRef(m_screenEvents));
    ON_CALL(events, registerTypeOnce(_, _)).WillByDefault(Invoke([](Event::Type &type, const char *name) {
      if (type == Event::kUnknown) {
        type = std::strcmp(name, "shapeChanged") == 0 ? kShapeChanged : kOtherEvent;
      }
      return type;
    }));
    ON_CALL(events, addEvent(_)).WillByDefault(Invoke([this](const Event &event) {
      addedEventTypes.push_back(event.getType());
    }));
  }

  static constexpr Event::Type kOtherEvent = Event::kLast + 100;
  static constexpr Event::Type kShapeChanged = Event::kLast + 101;

  NiceMock<MockEventQueue> events;
  std::vector<Event::Type> addedEventTypes;

private:
  IStreamEvents m_streamEvents;
  FileEvents m_fileEvents;
  ClipboardEvents m_clipboardEvents;
  ClientProxyEvents m_clientProxyEvents;
  IScreenEvents m_screenEvents;
};

TEST(ClientProxy1_9Tests, splitMonitorRectsMessageEmitsShapeChangedAfterInfo)
{
  ensureAppUtilExists();
  EventQueueHarness eventHarness;
  Server server;
  auto *stream = new DuplexStream;
  TestClientProxy1_9 proxy("secondary", stream, &server, &eventHarness.events);

  MemoryWriteStream infoMessage;
  ProtocolUtil::writef(&infoMessage, kMsgDInfo, 0, 0, 4853, 2560, 0, 100, 100);
  stream->appendMessagePayload(infoMessage.data());
  ASSERT_TRUE(proxy.parseHandshake(kMsgDInfo));

  eventHarness.addedEventTypes.clear();
  const std::vector<MonitorRect> expected = {
      {0, 0, 3413, 1440},
      {3413, 0, 1440, 2560},
  };
  auto encoded = MonitorRectProtocol::encode(expected);
  MemoryWriteStream rectMessage;
  ProtocolUtil::writef(&rectMessage, kMsgDMonitorRects, &encoded);
  stream->appendMessagePayload(rectMessage.data());
  ASSERT_TRUE(proxy.parseNormal(kMsgDMonitorRects));

  std::vector<MonitorRect> actual;
  proxy.getMonitorRects(actual);
  EXPECT_EQ(actual, expected);
  EXPECT_EQ(eventHarness.addedEventTypes, std::vector<Event::Type>{EventQueueHarness::kShapeChanged});

  eventHarness.addedEventTypes.clear();
  MemoryWriteStream unchangedRectMessage;
  ProtocolUtil::writef(&unchangedRectMessage, kMsgDMonitorRects, &encoded);
  stream->appendMessagePayload(unchangedRectMessage.data());
  ASSERT_TRUE(proxy.parseNormal(kMsgDMonitorRects));
  EXPECT_TRUE(eventHarness.addedEventTypes.empty());
}

TEST(ClientProxy1_9Tests, clipsMonitorRectsToInfoShapeAndDropsDisjointRects)
{
  ensureAppUtilExists();
  EventQueueHarness eventHarness;
  Server server;
  auto *stream = new DuplexStream;
  TestClientProxy1_9 proxy("secondary", stream, &server, &eventHarness.events);

  MemoryWriteStream infoMessage;
  ProtocolUtil::writef(&infoMessage, kMsgDInfo, 0, 0, 200, 100, 0, 100, 50);
  stream->appendMessagePayload(infoMessage.data());
  ASSERT_TRUE(proxy.parseHandshake(kMsgDInfo));

  eventHarness.addedEventTypes.clear();
  const std::vector<MonitorRect> incoming = {
      {-1, 0, 101, 100},
      {250, 0, 10, 10},
  };
  auto encoded = MonitorRectProtocol::encode(incoming);
  MemoryWriteStream rectMessage;
  ProtocolUtil::writef(&rectMessage, kMsgDMonitorRects, &encoded);
  stream->appendMessagePayload(rectMessage.data());
  ASSERT_TRUE(proxy.parseNormal(kMsgDMonitorRects));

  std::vector<MonitorRect> actual;
  proxy.getMonitorRects(actual);
  EXPECT_EQ(actual, std::vector<MonitorRect>({{0, 0, 100, 100}}));
  EXPECT_EQ(eventHarness.addedEventTypes, std::vector<Event::Type>{EventQueueHarness::kShapeChanged});
}

TEST(ClientProxy1_9Tests, rejectsDisconnectedMonitorRectsAndFallsBackToBoundingBox)
{
  ensureAppUtilExists();
  EventQueueHarness eventHarness;
  Server server;
  auto *stream = new DuplexStream;
  TestClientProxy1_9 proxy("secondary", stream, &server, &eventHarness.events);

  MemoryWriteStream infoMessage;
  ProtocolUtil::writef(&infoMessage, kMsgDInfo, 0, 0, 4853, 2560, 0, 100, 100);
  stream->appendMessagePayload(infoMessage.data());
  ASSERT_TRUE(proxy.parseHandshake(kMsgDInfo));

  const std::vector<MonitorRect> connected = {
      {0, 0, 3413, 1440},
      {3413, 0, 1440, 2560},
  };
  auto connectedEncoded = MonitorRectProtocol::encode(connected);
  MemoryWriteStream connectedMessage;
  ProtocolUtil::writef(&connectedMessage, kMsgDMonitorRects, &connectedEncoded);
  stream->appendMessagePayload(connectedMessage.data());
  ASSERT_TRUE(proxy.parseNormal(kMsgDMonitorRects));

  eventHarness.addedEventTypes.clear();
  const std::vector<MonitorRect> incoming = {
      {0, 0, 2560, 1440},
      {3413, 0, 1440, 2560},
  };
  auto encoded = MonitorRectProtocol::encode(incoming);
  MemoryWriteStream rectMessage;
  ProtocolUtil::writef(&rectMessage, kMsgDMonitorRects, &encoded);
  stream->appendMessagePayload(rectMessage.data());
  ASSERT_TRUE(proxy.parseNormal(kMsgDMonitorRects));

  std::vector<MonitorRect> actual;
  proxy.getMonitorRects(actual);
  EXPECT_TRUE(actual.empty());
  EXPECT_EQ(eventHarness.addedEventTypes, std::vector<Event::Type>{EventQueueHarness::kShapeChanged});
}

} // namespace

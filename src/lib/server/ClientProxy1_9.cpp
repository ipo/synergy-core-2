/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "server/ClientProxy1_9.h"

#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/MonitorRectProtocol.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/protocol_types.h"

#include <cstring>
#include <utility>

ClientProxy1_9::ClientProxy1_9(
    const String &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events
)
    : ClientProxy1_8(name, adoptedStream, server, events),
      m_events(events)
{
}

void ClientProxy1_9::getMonitorRects(std::vector<MonitorRect> &rects) const
{
  rects = m_monitorRects;
}

bool ClientProxy1_9::parseHandshakeMessage(const UInt8 *code)
{
  if (memcmp(code, kMsgDInfo, 4) == 0) {
    m_monitorRects.clear();
  }
  return ClientProxy1_8::parseHandshakeMessage(code);
}

bool ClientProxy1_9::parseMessage(const UInt8 *code)
{
  if (memcmp(code, kMsgDMonitorRects, 4) == 0) {
    return recvMonitorRects();
  }
  if (memcmp(code, kMsgDInfo, 4) == 0) {
    m_monitorRects.clear();
  }
  return ClientProxy1_8::parseMessage(code);
}

bool ClientProxy1_9::recvMonitorRects()
{
  std::vector<UInt32> values;
  if (!ProtocolUtil::readf(getStream(), kMsgDMonitorRects + 4, &values)) {
    updateMonitorRects({});
    return false;
  }

  std::vector<MonitorRect> decoded;
  if (!MonitorRectProtocol::decode(values, decoded)) {
    updateMonitorRects({});
    LOG((CLOG_WARN "ignoring invalid monitor rectangle list from client \"%s\"", getName().c_str()));
    return true;
  }

  SInt32 x, y, w, h;
  getShape(x, y, w, h);
  auto clipped = MonitorRectProtocol::clipToBounds(decoded, {x, y, w, h});
  if (clipped.clippedCount != 0 || clipped.droppedCount != 0) {
    LOG(
        (CLOG_WARN "adjusted monitor rectangles from client \"%s\": %zu clipped, %zu dropped", getName().c_str(),
         clipped.clippedCount, clipped.droppedCount)
    );
  }
  updateMonitorRects(std::move(clipped.rects));
  LOG((CLOG_DEBUG1 "received %zu monitor rectangles from client \"%s\"", m_monitorRects.size(), getName().c_str()));
  return true;
}

void ClientProxy1_9::updateMonitorRects(std::vector<MonitorRect> rects)
{
  if (rects == m_monitorRects) {
    return;
  }

  m_monitorRects = std::move(rects);
  m_events->addEvent(Event(m_events->forIScreen().shapeChanged(), getEventTarget()));
}

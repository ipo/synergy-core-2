/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#include "server/ClientProxy1_9.h"

#include "base/Log.h"
#include "deskflow/MonitorRectProtocol.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/protocol_types.h"

#include <cstdint>
#include <cstring>

ClientProxy1_9::ClientProxy1_9(
    const String &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events
)
    : ClientProxy1_8(name, adoptedStream, server, events)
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
    m_monitorRects.clear();
    return false;
  }

  std::vector<MonitorRect> decoded;
  if (!MonitorRectProtocol::decode(values, decoded)) {
    m_monitorRects.clear();
    LOG((CLOG_WARN "ignoring invalid monitor rectangle list from client \"%s\"", getName().c_str()));
    return true;
  }

  SInt32 x, y, w, h;
  getShape(x, y, w, h);
  const auto right = static_cast<std::int64_t>(x) + w;
  const auto bottom = static_cast<std::int64_t>(y) + h;
  std::vector<MonitorRect> validated;
  validated.reserve(decoded.size());
  for (const auto &rect : decoded) {
    if (rect.x >= x && rect.y >= y && static_cast<std::int64_t>(rect.x) + rect.w <= right &&
        static_cast<std::int64_t>(rect.y) + rect.h <= bottom) {
      validated.push_back(rect);
    }
  }
  m_monitorRects.swap(validated);
  LOG((CLOG_DEBUG1 "received %zu monitor rectangles from client \"%s\"", m_monitorRects.size(), getName().c_str()));
  return true;
}

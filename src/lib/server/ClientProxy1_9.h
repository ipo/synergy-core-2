/*
 * Synergy -- mouse and keyboard sharing utility
 * Copyright (C) 2026 Symless Ltd.
 *
 * This package is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * found in the file LICENSE that should have accompanied this file.
 */

#pragma once

#include "server/ClientProxy1_8.h"

class ClientProxy1_9 : public ClientProxy1_8
{
public:
  ClientProxy1_9(const String &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events);
  ~ClientProxy1_9() override = default;

  void getMonitorRects(std::vector<MonitorRect> &rects) const override;

protected:
  bool parseHandshakeMessage(const UInt8 *code) override;
  bool parseMessage(const UInt8 *code) override;

private:
  bool recvMonitorRects();
  void updateMonitorRects(std::vector<MonitorRect> rects);

  IEventQueue *m_events;
  std::vector<MonitorRect> m_monitorRects;
};

// ===================================================================
//  NetworkTask.h — public facade of the Core 0 network task.
//
//  Design: the queue handles and the active ActionCamera instance are
//  private statics inside NetworkTask.cpp. The rest of the firmware
//  interacts exclusively through the three functions below, so no
//  QueueHandle_t ever leaks into UI code and misuse is impossible.
//
//  Threading contract:
//    - start()         : call once from setup(), before the others.
//    - sendCommand()   : Core 1 (UI/button) context. Bounded wait of
//                        cfg::ipc::kCmdEnqueueTimeoutMs — never blocks
//                        the render loop.
//    - receiveStatus() : Core 1, non-blocking. Drains the status queue
//                        and keeps only the freshest snapshot.
// ===================================================================
#pragma once

#include "AppTypes.h"

namespace net {

// Creates both IPC queues and spawns the network task pinned to
// Core 0 (cfg::task::kNetCore). Returns false if queue or task
// allocation fails — treat that as a fatal boot error.
bool start();

// Enqueue a command for the network task. Returns false if the queue
// stayed full past the bounded timeout (command dropped; UI should
// surface a brief "busy" hint rather than retry-spin).
bool sendCommand(const CamCommand& cmd);

// Non-blocking. Returns true and fills `out` if at least one new
// status snapshot arrived since the last call; when several are
// pending, `out` receives the most recent one.
bool receiveStatus(CamStatus& out);

}  // namespace net

// main.swift — KeplerWorker XPC Service entry point (Swift).
// C++ inference logic lives in xpc_handler.cpp; this file only handles XPC
// connection setup and delegates to C bridge functions via Bridging Header.

import XPC
import os

private let log = Logger(subsystem: "com.proxima.kepler.worker", category: "main")

// ---------------------------------------------------------------------------
// Connection handler
// ---------------------------------------------------------------------------

private func handleConnection(_ connection: xpc_connection_t) {
    xpc_connection_set_event_handler(connection) { event in
        KWHandleMessage(connection, event)
    }
    xpc_connection_resume(connection)
    log.debug("peer connection accepted")
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

log.info("KeplerWorker starting")
KWTryLoadDefaultModel()
xpc_main(handleConnection)

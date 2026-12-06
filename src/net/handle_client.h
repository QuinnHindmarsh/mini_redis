#pragma once
#include "../store/store.h" // Store
#include "../types/fd.h"    // Fd

// Main event loop for each client. Returns when the client disconnects (or must be disconnected).
// The caller keeps ownership of client_fd and closes it afterwards.
namespace Handle_client
{
    void handle_client(const Fd &client_fd, Store &store);
}

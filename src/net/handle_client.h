#pragma once
#include "../store/store.h" // Store
#include "../types/fd.h"    // Fd

// Main event loop for each client. Returns when the client disconnects (or the connection fails).
// Borrows client_fd: the caller still owns it, and closes it after this returns.
namespace Handle_client
{
    void handle_client(const Fd &client_fd, Store &store);
}

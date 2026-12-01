#pragma once
#include "../store/store.h" // Store
#include "fd.h"             // Fd

// Main event loop for each client. Takes ownership of client_fd; it is closed when this returns.
void handle_client(Fd client_fd, Store &store);

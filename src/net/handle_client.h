#pragma once
#include "../store/store.h" //store

// Main event loop for each client
inline void handle_client(int client_fd, Store &store);

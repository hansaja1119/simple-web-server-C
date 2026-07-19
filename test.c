#include <stdio.h>
#include <signal.h>
#include "Server.h"
#include "Router.h"

struct Server *global_server = NULL;

void handle_sigint(int sig) {
    if (global_server != NULL) {
        printf("\nCaught signal %d (SIGINT). Initiating graceful shutdown...\n", sig);
        server_shutdown(global_server->socket);
    }
}

int main()
{
    // Set up signal handler
    signal(SIGINT, handle_sigint);

    // Initialize server and pass the handle_client router function
    struct Server server = server_constructor(AF_INET, SOCK_STREAM, 0, INADDR_ANY, 8080, 10, handle_client);
    global_server = &server;
    
    // Start the server loop
    server.launch(&server);
    
    return 0;
}
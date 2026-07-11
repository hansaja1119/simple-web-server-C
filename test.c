#include <stdio.h>
#include "Server.h"
#include "Router.h"

int main()
{
    // Initialize server and pass the handle_client router function
    struct Server server = server_constructor(AF_INET, SOCK_STREAM, 0, INADDR_ANY, 8080, 10, handle_client);
    
    // Start the server loop
    server.launch(&server);
    
    return 0;
}
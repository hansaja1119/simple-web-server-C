#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "Server.h"

void launch(struct Server *server)
{
    char buffer[30000];
    char *hello =
        "HTTP/1.1 200 OK\n"
        "Content-Type: text/html\n"
        "Connection: Closed\n\n"
        "<html><body><h1>Hello World</h1></body></html>";
    int addrlen = sizeof(server->address);
    int new_socekt;

    while (1)
    {
        printf("Waiting for connections...\n");
        new_socekt = accept(server->socket, (struct sockaddr *)&server->address, (socklen_t *)&addrlen);
        read(new_socekt, buffer, 30000);
        printf("%s\n", buffer);
        write(new_socekt, hello, strlen(hello));
        close(new_socekt);
    }
}

int main()
{
    struct Server server = server_constructor(AF_INET, SOCK_STREAM, 0, INADDR_ANY, 8080, 10, launch);
    server.launch(&server);
    return 0;
}
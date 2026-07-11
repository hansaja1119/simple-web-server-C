#include "Server.h"
#include <stdio.h>
#include <stdlib.h>

struct Server server_constructor(int domain, int service, int protocol, u_long interface, int port, int backlog, void (*launch)(struct Server *))
{
    struct Server server;

    server.domain = domain;
    server.service = service;
    server.protocol = protocol;
    server.interface = interface;
    server.port = port;
    server.backlog = backlog;

    server.address.sin_family = domain;
    server.address.sin_addr.s_addr = interface;
    server.address.sin_port = htons(port);

    server.socket = socket(domain, service, protocol);
    if (server.socket == 0)
    {
        perror("socket failed");
        exit(1);
    }

    int opt = 1;
    if (setsockopt(server.socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt SO_REUSEADDR failed");
        exit(1);
    }

    if ((bind(server.socket, (struct sockaddr *)&server.address, sizeof(server.address))) < 0)
    {
        perror("bind failed");
        exit(1);
    }

    if (listen(server.socket, server.backlog) < 0)
    {
        perror("listen failed");
        exit(1);
    }

    server.launch = launch;

    return server;
};

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "Server.h"
#include "HTTPRequest.h"

const char *get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (ext) {
        if (strcmp(ext, ".html") == 0) return "text/html";
        if (strcmp(ext, ".css") == 0) return "text/css";
        if (strcmp(ext, ".js") == 0) return "application/javascript";
    }
    return "text/plain";
}

void launch(struct Server *server)
{
    char buffer[30000];
    int addrlen = sizeof(server->address);
    int new_socket;

    while (1)
    {
        printf("Waiting for connections...\n");
        new_socket = accept(server->socket, (struct sockaddr *)&server->address, (socklen_t *)&addrlen);
        
        memset(buffer, 0, sizeof(buffer));
        int bytes_read = read(new_socket, buffer, sizeof(buffer) - 1);
        if (bytes_read > 0) {
            printf("%s\n", buffer);

            // Parse the request
            struct HTTPRequest req = http_request_constructor(buffer);

            if (req.URI) {
                char filepath[256];
                
                if (strcmp(req.URI, "/") == 0) {
                    snprintf(filepath, sizeof(filepath), "public/index.html");
                } else {
                    const char *file = req.URI;
                    if (file[0] == '/') file++;
                    snprintf(filepath, sizeof(filepath), "public/%s", file);
                }

                // Try to open the file
                FILE *f = fopen(filepath, "rb");
                if (f) {
                    // Find file size
                    fseek(f, 0, SEEK_END);
                    long fsize = ftell(f);
                    fseek(f, 0, SEEK_SET);

                    // Read file into memory
                    char *file_buffer = malloc(fsize + 1);
                    fread(file_buffer, 1, fsize, f);
                    fclose(f);

                    char header[512];
                    snprintf(header, sizeof(header), 
                             "HTTP/1.1 200 OK\r\n"
                             "Content-Type: %s\r\n"
                             "Content-Length: %ld\r\n"
                             "Connection: close\r\n\r\n", 
                             get_content_type(filepath), fsize);
                    
                    write(new_socket, header, strlen(header));
                    // Send File Content
                    write(new_socket, file_buffer, fsize);
                    
                    free(file_buffer);
                } else {
                    char *not_found = 
                        "HTTP/1.1 404 Not Found\r\n"
                        "Content-Type: text/html\r\n"
                        "Connection: close\r\n\r\n"
                        "<html><body><h1>404 Not Found</h1></body></html>";
                    write(new_socket, not_found, strlen(not_found));
                }
                
                free(req.URI);
            }
        }
        
        close(new_socket);
    }
}

int main()
{
    struct Server server = server_constructor(AF_INET, SOCK_STREAM, 0, INADDR_ANY, 8080, 10, launch);
    server.launch(&server);
    return 0;
}
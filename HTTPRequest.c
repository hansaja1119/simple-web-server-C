#include "HTTPRequest.h"
#include <string.h>
#include <stdlib.h>

int method_selector(char *method)
{
    if(strcmp(method, "GET") == 0){
        return GET;
    }else if(strcmp(method, "POST") == 0){
        return POST;
    }else if(strcmp(method, "PUT") == 0){
        return PUT;
    }else if(strcmp(method, "DELETE") == 0){
        return DELETE;
    }else if(strcmp(method, "PATCH") == 0){
        return PATCH;
    }else if(strcmp(method, "HEAD") == 0){
        return HEAD;
    }else if(strcmp(method, "OPTIONS") == 0){
        return OPTIONS;
    }else if(strcmp(method, "TRACE") == 0){
        return TRACE;
    }else if(strcmp(method, "CONNECT") == 0){
        return CONNECT;
    }
}

struct HTTPRequest http_request_constructor(char *request_string)
{
    struct HTTPRequest request;
    request.Method = -1; // Default/invalid
    request.URI = NULL;
    request.HTTPVersion = 0.0;

    char *requested = malloc(strlen(request_string) + 1);
    if (!requested) return request;
    strcpy(requested, request_string);

    // Get the first line
    char *request_line = strtok(requested, "\r\n");
    if (request_line) {
        char *method = strtok(request_line, " ");
        if (method) {
            request.Method = method_selector(method);
        }

        char *URI = strtok(NULL, " ");
        if (URI) {
            request.URI = malloc(strlen(URI) + 1);
            strcpy(request.URI, URI);
        }

        char *HTTPVersion = strtok(NULL, " ");
        if (HTTPVersion) {
            HTTPVersion = strchr(HTTPVersion, '/');
            if (HTTPVersion) {
                request.HTTPVersion = atof(HTTPVersion + 1);
            }
        }
    }

    free(requested);
    return request;
}

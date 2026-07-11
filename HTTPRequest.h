#ifndef HTTPRequest_h
#define HTTPRequest_h

enum HTTPMethods{
    GET,
    POST,
    PUT,
    DELETE,
    PATCH,
    HEAD,
    OPTIONS,
    TRACE,
    CONNECT
};

struct HTTPRequest
{
    int Method;
    char *URI;
    float HTTPVersion;
    
};

struct HTTPRequest http_request_constructor(char *request_string);

#endif /* HTTPRequest_h */
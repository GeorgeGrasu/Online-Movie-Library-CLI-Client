#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"

char *compute_get_request(const char *host, const char *url, const char *content_type, const char *extra_header) {
    char *message = calloc(BUFLEN, sizeof(char));
    char line[BUFLEN];

    sprintf(line, "GET %s HTTP/1.1\r\n", url);
    strcat(message, line);

    sprintf(line, "Host: %s\r\n", host);
    strcat(message, line);

    if (content_type != NULL) {
        sprintf(line, "Content-Type: %s\r\n", content_type);
        strcat(message, line);
    }

    if (extra_header != NULL) {
        sprintf(line, "%s\r\n", extra_header);
        strcat(message, line);
    }

    strcat(message, "\r\n");

    return message;
}

char *compute_post_request(const char *host, const char *url,
    const char *content_type, const char *body,
    const char *cookie)
{
    char *message = malloc(8192);
    if (!message) return NULL;

    sprintf(message,
        "POST %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n",
        url, host, content_type, strlen(body));

    if (cookie != NULL && strlen(cookie) > 0) {
        strcat(message, "Cookie: ");
        strcat(message, cookie);
        strcat(message, "\r\n");
    }

    strcat(message, "\r\n");
    strcat(message, body);

    return message;
}

char *compute_delete_request(const char *host, const char *url,
    const char *content_type, const char *extra_header) {
    char *message = calloc(BUFLEN, sizeof(char));
    char line[BUFLEN];

    sprintf(line, "DELETE %s HTTP/1.1\r\n", url);
    strcat(message, line);

    sprintf(line, "Host: %s\r\n", host);
    strcat(message, line);

    if (extra_header != NULL) {
        sprintf(line, "%s\r\n", extra_header);
        strcat(message, line);
    }

    strcat(message, "\r\n");

    return message;
}

char *compute_post_request_jwt(const char *host, const char *url,
    const char *content_type, const char *body,
    const char *auth_header) 
{
    char *message = malloc(8192);
    if (!message) return NULL;

    sprintf(message,
        "POST %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n",
        url, host, content_type, strlen(body));

    if (auth_header != NULL && strlen(auth_header) > 0) {
        strcat(message, auth_header);
        strcat(message, "\r\n");
    }

    strcat(message, "\r\n");
    strcat(message, body);

    return message;
}

char *compute_post_request_jwt_and_Own(const char *host, const char *url,
    const char *content_type, const char *body,
    const char *auth_header, const char *custom_header) {
    
    char *message = malloc(8192);
    if (!message) return NULL;

    sprintf(message,
        "POST %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %ld\r\n",
        url, host, content_type, strlen(body));

    if (auth_header != NULL && strlen(auth_header) > 0) {
        strcat(message, auth_header);
        strcat(message, "\r\n");
    }

    if (custom_header != NULL && strlen(custom_header) > 0) {
        strcat(message, custom_header);
        strcat(message, "\r\n");
    }

    strcat(message, "\r\n");
    strcat(message, body);

    return message;
}

char *compute_delete_request_jwt_and_Own(const char *host, const char *url,
    const char *auth_header,
    const char *cookie_header) {
    char *message = malloc(2048);
    if (!message) return NULL;

    sprintf(message,
        "DELETE %s HTTP/1.1\r\n"
        "Host: %s\r\n", url, host);

    if (auth_header && strlen(auth_header) > 0) {
        strcat(message, auth_header);
        strcat(message, "\r\n");
    }

    if (cookie_header && strlen(cookie_header) > 0) {
        strcat(message, cookie_header);
        strcat(message, "\r\n");
    }

    strcat(message, "\r\n");

    return message;
}

char *compute_put_request(const char *host, const char *url, const char *content_type, const char *body_data, const char *auth_header) {
    int content_length = body_data ? strlen(body_data) : 0;
    char *message = calloc(4096 + content_length, sizeof(char));
    
    if (!message) {
        perror("calloc");
        return NULL;
    }

    sprintf(message,
        "PUT %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n",
        url, host, content_type, content_length);

    if (auth_header != NULL && strlen(auth_header) > 0) {
        strcat(message, auth_header);
        strcat(message, "\r\n");
    }

    strcat(message, "\r\n");

    if (body_data != NULL) {
        strcat(message, body_data);
    }

    return message;
}

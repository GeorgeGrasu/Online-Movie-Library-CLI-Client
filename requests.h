#ifndef _REQUESTS_
#define _REQUESTS_

// computes and returns a GET request string (query_params
// and cookies can be set to NULL if not needed)
char *compute_get_request(const char *host, const char *url, const char *content_type, const char *extra_header);

// computes and returns a POST request string (cookies can be NULL if not needed)
char *compute_post_request(const char *host, const char *url,
	const char *content_type, const char *body_data,
	const char *cookie); // optional
;

char *compute_delete_request(const char *host, const char *url,
    const char *content_type, const char *extra_header);

char *compute_post_request_jwt(const char *host, const char *url,
		const char *content_type, const char *body,
		const char *auth_header);
		
		
char *compute_put_request(const char *host, const char *url, const char *content_type, const char *body_data, const char *auth_header);


char *compute_post_request_jwt_and_Own(const char *host, const char *url,
    const char *content_type, const char *body,
    const char *auth_header, const char *custom_header);


char *compute_delete_request_jwt_and_Own(const char *host, const char *url,
		const char *auth_header,
		const char *cookie_header);
#endif

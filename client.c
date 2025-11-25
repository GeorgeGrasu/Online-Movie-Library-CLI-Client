#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h> 
#include <math.h>
#include "helpers.h"
#include "requests.h"
#include "parson.h"



#define HOST "63.32.125.183"
#define PORT 8081

#define TOKEN_SIZE 1024
char jwt_token[TOKEN_SIZE] = {0};
int global_movie_id = 0;
int global_colection_id = 0;


#define COOKIE_SIZE 256
char session_cookie[COOKIE_SIZE] = {0};
char session_cookie_nonadmin[COOKIE_SIZE] = {0};

void extract_cookie(const char *response, char *cookie_buf, size_t buf_size) {
    char *cookie_line = strstr(response, "Set-Cookie: ");
    if (cookie_line) {
        cookie_line += strlen("Set-Cookie: ");
        char *cookie_end = strchr(cookie_line, ';');
        if (cookie_end) {
            size_t len = cookie_end - cookie_line;
            if (len < buf_size) {
                strncpy(cookie_buf, cookie_line, len);
                cookie_buf[len] = '\0';
            }
        }
    }
}

char *read_line(const char *prompt) {
    printf("%s", prompt);
    char buffer[512];
    
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return NULL;
    }

    // Elimină '\n' dacă există
    buffer[strcspn(buffer, "\n")] = 0;

    // Alocă memorie și copiază string-ul
    char *line = malloc(strlen(buffer) + 1);
    if (line) {
        strcpy(line, buffer);
    }
    return line;
}


int main() {
    char command[50];

    while (1) {
        printf("> ");
        scanf("%s", command);

        if (strcmp(command, "exit") == 0) {
            break;
        }

        if (strcmp(command, "login_admin") == 0) {
            char username[100], password[100];

            printf("username=");
            scanf("%s", username);
            printf("password=");
            scanf("%s", password);

            char *body_data = build_login_payload(username, password);

            char *request = compute_post_request(HOST,
                "/api/v1/tema/admin/login", "application/json", body_data, NULL);

            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);

            printf("%s\n", request);
            printf("%s\n", response);
            printf("%s\n", body_data);

            if (strstr(response, "200")) {
                printf("SUCCESS: Admin logged in successfully\n");
                extract_cookie(response, session_cookie, COOKIE_SIZE);
                if (session_cookie[0] != '\0') {
                    printf("DEBUG: Cookie saved: %s\n", session_cookie);
                } else {
                    printf("WARNING: No session cookie received!\n");
                }
            } else if (strstr(response, "401")) {
                printf("ERROR: Invalid credentials.\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Already logged in.\n");
                session_cookie[0] = '\0';
            } else {
                printf("%s\n", response);
                printf("%s", body_data);
            }

            close_connection(sockfd);
            free(body_data);
            free(request);
            free(response);
        } else if (strcmp(command, "add_user") == 0) {
            if (session_cookie[0] == '\0') {
                printf("ERROR: You must be logged in as admin to add users.\n");
            } else {
                char new_username[100], new_password[100];
                printf("new username=");
                scanf("%s", new_username);
                printf("new password=");
                scanf("%s", new_password);

                char *body_data = build_login_payload(new_username, new_password);
                char *request = compute_post_request(HOST,
                    "/api/v1/tema/admin/users", "application/json",
                    body_data, session_cookie);

                int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
                send_to_server(sockfd, request);
                char *response = receive_from_server(sockfd);

                printf("%s\n", request);
                printf("%s\n", response);
                printf("%s\n", body_data);

                if (strstr(response, "201")) {
                    printf("SUCCESS: User added successfully.\n");
                } else if (strstr(response, "403")) {
                    printf("ERROR: Admin role required.\n");
                } else if (strstr(response, "400")) {
                    printf("ERROR: Invalid data or user already exists.\n");
                } else {
                    printf("ERROR: %s\n", response);
                }

                free(body_data);
                free(request);
                free(response);
                close_connection(sockfd);
            }
        } else if (strcmp(command, "get_users") == 0) {
            if (session_cookie[0] == '\0') {
                printf("ERROR: Not authenticated as admin.\n");
                continue;
            }

            char header_cookie[256];
            snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie);

            char *request = compute_get_request(HOST,
                "/api/v1/tema/admin/users",
                NULL,
                header_cookie);

            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);

            char *json_body = strstr(response, "\r\n\r\n");
            if (json_body != NULL) {
                json_body += 4;
            } else {
                json_body = response;
            }

            JSON_Value *root_value = json_parse_string(json_body);
            if (root_value == NULL) {
                printf("ERROR: Invalid JSON response.\n");
            } else {
                JSON_Object *root_obj = json_value_get_object(root_value);
                JSON_Array *users = json_object_get_array(root_obj, "users");
                if (users == NULL) {
                    printf("ERROR: Missing 'users' field in response.\n");
                } else {
                    printf("SUCCESS: List of users\n");
                    size_t count = json_array_get_count(users);
                    for (size_t i = 0; i < count; i++) {
                        JSON_Object *user = json_array_get_object(users, i);
                        const char *username = json_object_get_string(user, "username");
                        const char *password = json_object_get_string(user, "password");
                        printf("#%zu %s:%s\n", i + 1, username, password);
                    }
                }
                json_value_free(root_value);
            }

            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "delete_user") == 0) {
            if (session_cookie[0] == '\0') {
                printf("ERROR: Not authenticated as admin.\n");
                continue;
            }

            char username_to_delete[100];
            printf("username=");
            scanf("%s", username_to_delete);

            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/admin/users/%s", username_to_delete);

            char header_cookie[256];
            snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie);

            char *request = compute_delete_request(HOST, url, NULL, header_cookie);

            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);

            printf("%s\n", request);
            printf("%s\n", response);

            if (strstr(response, "200")) {
                printf("SUCCESS: User deleted\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Admin permissions required.\n");
            } else if (strstr(response, "404")) {
                printf("ERROR: Invalid username.\n");
            } else {
                printf("ERROR: %s\n", response);
            }

            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "login") == 0) {
            if (session_cookie[0] == '\0') {
                printf("Not authenticated as admin.\n");
            }

            char admin_username[100], username[100], password[100];

            printf("admin_username=");
            scanf("%s", admin_username);
            printf("username=");
            scanf("%s", username);
            printf("password=");
            scanf("%s", password);

            JSON_Value *val = json_value_init_object();
            JSON_Object *obj = json_value_get_object(val);
            json_object_set_string(obj, "admin_username", admin_username);
            json_object_set_string(obj, "username", username);
            json_object_set_string(obj, "password", password);
            char *body_data = json_serialize_to_string(val);

            char cookie_header[256];
            snprintf(cookie_header, sizeof(cookie_header), "Cookie: %s", session_cookie);

            char *request = compute_post_request(HOST,
                "/api/v1/tema/user/login",
                "application/json",
                body_data,
                cookie_header);

            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);

            printf("%s\n", request);
            printf("%s\n", response);

            if (strstr(response, "200")) {
                printf("SUCCESS: User login successful\n");
                extract_cookie(response, session_cookie_nonadmin, COOKIE_SIZE);
                printf("DEBUG: User session cookie salvat: %s\n", session_cookie_nonadmin);
            } else if (strstr(response, "401")) {
                printf("ERROR: Credentials do not match.\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Re-authentication not allowed.\n");
            } else {
                printf("ERROR: %s\n", response);
            }

            json_free_serialized_string(body_data);
            json_value_free(val);
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "logout_admin") == 0) {
            if (session_cookie[0] == '\0') {
                printf("ERROR: Nu esti autentificat.\n");
                continue;
            }

            char header_cookie[256];
            snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie);

            char *request = compute_get_request(HOST, "/api/v1/tema/admin/logout", NULL, header_cookie);

            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);

            printf("%s\n", request);
            printf("%s\n", response);

            if (strstr(response, "200")) {
                printf("SUCCESS: Admin delogat\n");
                session_cookie[0] = '\0';  // sterge sesiunea
            } else if (strstr(response, "401")) {
                printf("ERROR: Nu esti autentificat.\n");
            } else {
                printf("ERROR: %s\n", response);
            }

            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "get_access") == 0) {
            if (session_cookie[0] == '\0' && session_cookie_nonadmin[0] == '\0') {
                printf("ERROR: You must be logged in first\n");
                continue;
            }
        
            char header_cookie[256];
            if (session_cookie_nonadmin[0] == '\0') {
                snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie);
            } else {
                snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie_nonadmin);
            }
        
            char *request = compute_get_request(HOST,
                "/api/v1/tema/library/access",
                NULL,
                header_cookie);
        
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            printf("%s\n", request);
            printf("%s\n", response);
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Token JWT primit\n");
        
                // Extract token JWT from JSON body
                char *json_body = strstr(response, "\r\n\r\n");
                if (json_body != NULL) {
                    json_body += 4;
                    JSON_Value *val = json_parse_string(json_body);
                    if (val != NULL) {
                        JSON_Object *obj = json_value_get_object(val);
                        const char *token = json_object_get_string(obj, "token");
                        if (token) {
                            strncpy(jwt_token, token, TOKEN_SIZE - 1);
                            jwt_token[TOKEN_SIZE - 1] = '\0';  // just in case
                            printf("DEBUG: JWT Token salvat: %s\n", jwt_token);
                        } else {
                            printf("WARNING: Token lipsa in raspuns.\n");
                        }
                        json_value_free(val);
                    } else {
                        printf("ERROR: JSON invalid\n");
                    }
                }
            } else if (strstr(response, "401")) {
                printf("ERROR: Nu esti autentificat.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "get_movies") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            char *request = compute_get_request(HOST,
                "/api/v1/tema/library/movies",
                NULL,
                auth_header);
        
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            printf("%s\n", request);
            printf("%s\n", response);
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Lista filmelor\n");
        
                char *json_body = strstr(response, "\r\n\r\n");
                if (json_body != NULL) {
                    json_body += 4;
        
                    JSON_Value *val = json_parse_string(json_body);
                    if (val != NULL) {
                        JSON_Object *root_obj = json_value_get_object(val);
                        JSON_Array *movies = json_object_get_array(root_obj, "movies");
                        if (movies != NULL) {
                            for (size_t i = 0; i < json_array_get_count(movies); i++) {
                                JSON_Object *movie = json_array_get_object(movies, i);
                                int id = (int)json_object_get_number(movie, "id");
                                const char *title = json_object_get_string(movie, "title");
                                printf("#%d %s\n", id, title);
                                
                                global_movie_id = id;  // actualizezi globalul
                            }
                        } else {
                            printf("WARNING: Nu am gasit campul 'movies' in JSON.\n");
                        }
                        json_value_free(val);
                    } else {
                        printf("WARNING: Nu am putut parsa JSON-ul.\n");
                    }
                }
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Fă întâi comanda get_access.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            free(request);
            free(response);
            close_connection(sockfd);        
        } else if (strcmp(command, "add_movie") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            char title[100], description[300];
            int year;
            float rating;
        
            printf("title=");
            scanf(" %[^\n]", title);
            printf("year=");
            scanf("%d", &year);
            getchar();
        
            printf("description=");
            scanf(" %[^\n]", description);
            printf("rating=");
            scanf("%f", &rating);
        
            // Construim payload JSON
            JSON_Value *val = json_value_init_object();
            JSON_Object *obj = json_value_get_object(val);
            json_object_set_string(obj, "title", title);
            json_object_set_number(obj, "year", year);
            json_object_set_string(obj, "description", description);
            json_object_set_number(obj, "rating", rating);
            char *body_data = json_serialize_to_string(val);
        
            // Header de autorizare
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Construim request-ul POST
            char *request = compute_post_request_jwt(
                HOST,
                "/api/v1/tema/library/movies",
                "application/json",
                body_data,
                auth_header
            );
        
            // Trimitem cererea
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            printf("%s\n", response);
        
            if (strstr(response, "200") || strstr(response, "201")) {
                printf("SUCCESS: Film adăugat\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește get_access.\n");
            } else if (strstr(response, "400")) {
                printf("ERROR: Date invalide sau incomplete.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            // Cleanup
            json_free_serialized_string(body_data);
            json_value_free(val);
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "get_movie") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            int id;
            printf("id=");
            scanf("%d", &id);
        

            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", id);
        
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        

            char *request = compute_get_request(HOST, url, NULL, auth_header);

            printf("%s\n", request);
        
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Detalii film\n");
        
                // Extract JSON body
                char *json_body = strstr(response, "\r\n\r\n");
                if (json_body) {
                    json_body += 4; // skip headers
                    JSON_Value *root_val = json_parse_string(json_body);
                    if (root_val) {
                        JSON_Object *root_obj = json_value_get_object(root_val);
        
                        const char *title = json_object_get_string(root_obj, "title");
                        int year = (int)json_object_get_number(root_obj, "year");
                        const char *description = json_object_get_string(root_obj, "description");
                        const char *rating_str = json_object_get_string(root_obj, "rating");
                        float rating = rating_str ? atof(rating_str) : 0.0;
        
                        printf("title: %s\n", title);
                        printf("year: %d\n", year);
                        printf("description: %s\n", description);
                        printf("rating: %.1f\n", rating);
        
                        json_value_free(root_val);
                    } else {
                        printf("ERROR: Nu s-a putut parsa raspunsul JSON.\n");
                    }
                }
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește get_access.\n");
            } else if (strstr(response, "404")) {
                printf("ERROR: Filmul cu id %d nu a fost găsit.\n", id);
            } else {
                printf("ERROR: %s\n", response);
            }
        
            free(request);
            free(response);
            close_connection(sockfd);
        }  else if (strcmp(command, "delete_movie") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            int id;
            printf("id=");
            scanf("%d", &id);
        
            // Construim URL-ul: DELETE /api/v1/tema/library/movies/:id
            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", id);
        
            // Construim headerul de autorizare
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Construim cererea DELETE
            char *request = compute_delete_request(HOST, url, NULL, auth_header);
        
            // Trimitem cererea
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            printf("%s\n", request);
            printf("%s\n", response);
        
            // Verificăm codurile de răspuns
            if (strstr(response, "200")) {
                printf("SUCCESS: Film șters cu succes\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
            } else if (strstr(response, "404")) {
                printf("ERROR: ID invalid. Filmul nu a fost găsit.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            // Cleanup
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "update_movie") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            int id;
            char title[100], description[300], rating_str[150];
            int year;

        
            printf("id=");
            scanf("%d", &id);
        
            printf("title=");
            getchar(); // consume leftover newline from previous input
            scanf(" %[^\n]", title);
        
            printf("year=");
            scanf("%d", &year);
            getchar(); // consume leftover newline
        
            printf("description=");
            scanf(" %[^\n]", description);
        
            printf("rating=");
            scanf("%s", &rating_str);
        
            // Construim payload JSON pentru update
            JSON_Value *val = json_value_init_object();
            JSON_Object *obj = json_value_get_object(val);
        
            json_object_set_string(obj, "title", title);
            json_object_set_number(obj, "year", year);
            json_object_set_string(obj, "description", description);
            json_object_set_number(obj, "rating", atof(rating_str));
        
            char *body_data = json_serialize_to_string(val);
        
            // Construim headerul de autorizare
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Construim URL-ul pentru update
            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", id);
        
            char *request = compute_put_request(HOST, url, "application/json", body_data, auth_header);
        
            // Trimitem cererea
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            printf("%s\n", response);
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Film actualizat cu succes\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
            } else if (strstr(response, "404")) {
                printf("ERROR: Filmul cu id %d nu a fost găsit.\n", id);
            } else if (strstr(response, "400")) {
                printf("ERROR: Date invalide pentru actualizare.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            // Cleanup
            json_free_serialized_string(body_data);
            json_value_free(val);
            free(request);
            free(response);
            close_connection(sockfd);
        }  else if (strcmp(command, "get_collections") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
                continue;
            }
        
            // Build Authorization header
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Send GET request
            char *request = compute_get_request(HOST, "/api/v1/tema/library/collections", NULL, auth_header);
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Lista colecțiilor\n");
        
                // Get JSON from body
                char *json_body = strstr(response, "\r\n\r\n");
                if (json_body) {
                    json_body += 4;
        
                    JSON_Value *root_value = json_parse_string(json_body);
                    if (root_value) {
                        JSON_Object *root_object = json_value_get_object(root_value);
                        JSON_Array *collections = json_object_get_array(root_object, "collections"); 
        
                        if (collections) {
                            size_t count = json_array_get_count(collections);
                            for (size_t i = 0; i < count; i++) {
                                JSON_Object *collection = json_array_get_object(collections, i);
                                int id = (int)json_object_get_number(collection, "id");
                                const char *title = json_object_get_string(collection, "title");
                                printf("#%d: %s\n", id, title);
        
                                global_colection_id = id; 
                            }
                        } else {
                            printf("INFO: Nu există colecții.\n");
                        }
        
                        json_value_free(root_value);
                    } else {
                        printf("ERROR: JSON invalid.\n");
                    }
                }
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            free(request);
            free(response);
            close_connection(sockfd);
        }
        else if (strcmp(command, "get_collection") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            int id;
            printf("id=");
            scanf("%d", &id);
        
            // Construim URL-ul
            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d", id);
        
            // Construim headerul de autorizare
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Construim cererea GET
            char *request = compute_get_request(HOST, url, NULL, auth_header);
        
            // Trimitem cererea
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Detalii colecție\n");
        
                char *json_body = strstr(response, "\r\n\r\n");
                if (json_body) {
                    json_body += 4; 
                    JSON_Value *val = json_parse_string(json_body);
                    if (val) {
                        JSON_Object *obj = json_value_get_object(val);
                        const char *title = json_object_get_string(obj, "title");
                        const char *owner = json_object_get_string(obj, "owner");
        
                        printf("title: %s\n", title);
                        printf("owner: %s\n", owner);
        
                        JSON_Array *movies = json_object_get_array(obj, "movies");
                        size_t count = json_array_get_count(movies);
                        for (size_t i = 0; i < count; i++) {
                            JSON_Object *movie = json_array_get_object(movies, i);
                            int movie_id = (int)json_object_get_number(movie, "id");
                            const char *movie_title = json_object_get_string(movie, "title");
        
                            printf("#%d: %s\n", movie_id, movie_title);
                        }
        
                        json_value_free(val);
                    } else {
                        printf("ERROR: Nu s-a putut parsa JSON-ul.\n");
                    }
                }
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
            } else if (strstr(response, "404")) {
                printf("ERROR: ID invalid. Colecția nu a fost găsită.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "add_collection") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Trebuie să obții mai întâi un JWT token cu comanda get_access.\n");
                continue;
            }
        
            // Citim titlul 
            char title[256];
            printf("title=");
            scanf(" %[^\n]s", title); 
        
            int num_movies;
            printf("num_movies=");
            scanf("%d", &num_movies);
        
            if (num_movies <= 0) {
                printf("ERROR: Număr invalid de filme.\n");
                continue;
            }
        
            int *movie_ids = malloc(num_movies * sizeof(int));
            if (!movie_ids) {
                printf("ERROR: Alocare eșuată.\n");
                continue;
            }
        
            int valid = 1;
            for (int i = 0; i < num_movies; i++) {
                printf("movie_id[%d]=", i);
                scanf("%d", &movie_ids[i]);
        

                char check_url[256];
                snprintf(check_url, sizeof(check_url), "/api/v1/tema/library/movies/%d", movie_ids[i]);
        
                char auth_header[512];
                snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
                char *check_request = compute_get_request(HOST, check_url, NULL, auth_header);
                int check_sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
                send_to_server(check_sockfd, check_request);
                char *check_response = receive_from_server(check_sockfd);
        
                if (!strstr(check_response, "200")) {
                    printf("ERROR: Filmul cu ID %d nu există.\n", movie_ids[i]);
                    valid = 0;
        
                    free(check_request);
                    free(check_response);
                    close_connection(check_sockfd);
                    break;
                }
        
                free(check_request);
                free(check_response);
                close_connection(check_sockfd);
            }
        
            if (!valid) {
                free(movie_ids);
                continue;
            }
        
            // Construim JSON-ul 
            JSON_Value *val = json_value_init_object();
            JSON_Object *obj = json_value_get_object(val);
            json_object_set_string(obj, "title", title);
            char *body_data = json_serialize_to_string(val);
        
            // Header-uri
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
            char header_cookie[256];
            snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s",
                     session_cookie_nonadmin[0] != '\0' ? session_cookie_nonadmin : session_cookie);
        
            const char *content_type = "application/json";
            char *request = compute_post_request_jwt_and_Own(HOST, "/api/v1/tema/library/collections",
                                                             content_type, body_data, auth_header, header_cookie);
        
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            int collection_id = -1;
        
            if (strstr(response, "200") || strstr(response, "201")) {
                JSON_Value *resp_val = json_parse_string(strchr(response, '{'));
                if (resp_val) {
                    JSON_Object *resp_obj = json_value_get_object(resp_val);
                    collection_id = (int)json_object_get_number(resp_obj, "id");
                    json_value_free(resp_val);
                }
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
            } else if (strstr(response, "400")) {
                printf("ERROR: Date invalide/incomplete.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            json_free_serialized_string(body_data);
            json_value_free(val);
            free(request);
            free(response);
            close_connection(sockfd);
        
            if (collection_id == -1) {
                free(movie_ids);
                continue;
            }
        
            // Trimitem fiecare film individual 
            for (int i = 0; i < num_movies; i++) {
                JSON_Value *movie_val = json_value_init_object();
                JSON_Object *movie_obj = json_value_get_object(movie_val);
                json_object_set_number(movie_obj, "id", movie_ids[i]);
                char *movie_json = json_serialize_to_string(movie_val);
        
                char url[256];
                snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", collection_id);
        
                char *movie_req = compute_post_request_jwt_and_Own(HOST, url,
                                                                   "application/json", movie_json,
                                                                   auth_header, header_cookie);
                int movie_sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
                send_to_server(movie_sockfd, movie_req);
                char *movie_resp = receive_from_server(movie_sockfd);
        
                if (!strstr(movie_resp, "200") && !strstr(movie_resp, "201")) {
                    printf("WARNING: Nu s-a putut adăuga filmul cu ID %d la colecție.\n", movie_ids[i]);
                }
        
                // Cleanup
                json_free_serialized_string(movie_json);
                json_value_free(movie_val);
                free(movie_req);
                free(movie_resp);
                close_connection(movie_sockfd);
            }
        
            printf("SUCCESS: Colecție adăugată\n");
        
            // Cleanup final
            free(movie_ids);
        } else if (strcmp(command, "delete_collection") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
                continue;
            }
        
            // Prompt pentru ID 
            int collection_id;
            printf("id=");
            scanf("%d", &collection_id);
        
            if (collection_id <= 0) {
                printf("ERROR: ID invalid.\n");
                continue;
            }
        
            // Construim URL-ul
            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d", collection_id);
        
            // Construim header-ul JWT
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Cookie (daca e nevoie)
            char header_cookie[256];
            if (session_cookie_nonadmin[0] == '\0') {
                snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie);
            } else {
                snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie_nonadmin);
            }
        
            // Construim requestul DELETE
            char *request = compute_delete_request_jwt_and_Own(HOST, url, auth_header, header_cookie);
        
            // Trimitem cererea
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            if (strstr(response, "200") || strstr(response, "204")) {
                printf("SUCCESS: Colecție ștearsă\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu aveți permisiunea. Nu sunteți owner sau nu aveți acces la library.\n");
            } else if (strstr(response, "404")) {
                printf("ERROR: Colecția nu a fost găsită. ID invalid.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            // Cleanup
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "add_movie_to_collection") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
                continue;
            }
        
            int collection_id, movie_id;
        
            printf("collection_id=");
            scanf("%d", &collection_id);
            printf("movie_id=");
            scanf("%d", &movie_id);
        
            if (collection_id <= 0 || movie_id <= 0) {
                printf("ERROR: ID-uri invalide.\n");
                continue;
            }
        
            // Construim JSON-ul cu id-ul filmului
            JSON_Value *val = json_value_init_object();
            JSON_Object *obj = json_value_get_object(val);
            json_object_set_number(obj, "id", movie_id);
            char *body_data = json_serialize_to_string(val);
        
            // Construim URL-ul
            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", collection_id);
        
            // Construim headerele
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            char cookie_header[256];
            if (session_cookie_nonadmin[0] == '\0') {
                snprintf(cookie_header, sizeof(cookie_header), "Cookie: %s", session_cookie);
            } else {
                snprintf(cookie_header, sizeof(cookie_header), "Cookie: %s", session_cookie_nonadmin);
            }
        
            const char *content_type = "application/json";
        
            
            char *request = compute_post_request_jwt_and_Own(HOST, url, content_type, body_data, auth_header, cookie_header);
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            if (strstr(response, "200") || strstr(response, "201")) {
                printf("SUCCESS: Film adăugat în colecție\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library sau nu ești owner.\n");
            } else if (strstr(response, "400")) {
                printf("ERROR: Date invalide/incomplete.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            // Cleanup
            json_free_serialized_string(body_data);
            json_value_free(val);
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "delete_movie_from_collection") == 0) {
            if (jwt_token[0] == '\0') {
                printf("ERROR: Nu ai acces la library. Folosește comanda get_access.\n");
                continue;
            }
        
            int collection_id, movie_id;
        
            printf("collection_id=");
            scanf("%d", &collection_id);
            printf("movie_id=");
            scanf("%d", &movie_id);
        
            if (collection_id <= 0 || movie_id <= 0) {
                printf("ERROR: ID invalid.\n");
                continue;
            }
        
            // Construim URL-ul: /collections/:collectionId/movies/:movieId
            char url[256];
            snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies/%d", collection_id, movie_id);
        
            // Header JWT
            char auth_header[512];
            snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
        
            // Cookie
            char cookie_header[256];
            if (session_cookie_nonadmin[0] == '\0') {
                snprintf(cookie_header, sizeof(cookie_header), "Cookie: %s", session_cookie);
            } else {
                snprintf(cookie_header, sizeof(cookie_header), "Cookie: %s", session_cookie_nonadmin);
            }
        
            // Request DELETE
            char *request = compute_delete_request_jwt_and_Own(HOST, url, auth_header, cookie_header);
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            
            if (strstr(response, "200") || strstr(response, "204")) {
                printf("SUCCESS: Film șters din colecție\n");
            } else if (strstr(response, "403")) {
                printf("ERROR: Nu ai acces la library sau nu ești owner.\n");
            } else if (strstr(response, "400") || strstr(response, "404")) {
                printf("ERROR: ID invalid sau filmul nu există în colecție.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            // Cleanup
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "logout") == 0) {
            if (session_cookie[0] == '\0' && session_cookie_nonadmin[0] == '\0') {
                printf("ERROR: Nu ești autentificat.\n");
                continue;
            }
        
            char header_cookie[256];
            if (session_cookie_nonadmin[0] == '\0') {
                snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie);
            } else {
                snprintf(header_cookie, sizeof(header_cookie), "Cookie: %s", session_cookie_nonadmin);
            }
        
            char *request = compute_get_request(HOST, "/api/v1/tema/user/logout", NULL, header_cookie);
        
            int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            send_to_server(sockfd, request);
            char *response = receive_from_server(sockfd);
        
            if (strstr(response, "200")) {
                printf("SUCCESS: Utilizator delogat\n");
        
            
                memset(jwt_token, 0, sizeof(jwt_token));
                memset(session_cookie, 0, sizeof(session_cookie));
                memset(session_cookie_nonadmin, 0, sizeof(session_cookie_nonadmin));
            } else if (strstr(response, "403") || strstr(response, "401")) {
                printf("ERROR: Nu ești autentificat.\n");
            } else {
                printf("ERROR: %s\n", response);
            }
        
            free(request);
            free(response);
            close_connection(sockfd);
        } else if (strcmp(command, "exit") == 0) {
            break;
        } else {
            printf("Unknown command. Use 'login_admin' or 'exit'.\n");
        }
    }

    return 0;
}

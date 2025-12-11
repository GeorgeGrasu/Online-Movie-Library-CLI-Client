## Online Movie Library CLI Client

A C/C++ command-line client that interacts with a REST API simulating an online movie library.  
The application communicates with the server over raw TCP sockets, builds HTTP requests manually, and parses JSON responses to provide a keyboard-driven interface for managing users and movies.

---

### Features

- **User management**
  - Register new users
  - Log in / log out
  - Access control using session cookies and/or tokens

- **Movie library operations**
  - View the list of available movies
  - View details for a specific movie
  - Add new movies to the library (admin)
  - Delete movies from the library (admin)

- **Networking & protocols**
  - Build and send **HTTP requests** over sockets (GET, POST, DELETE)
  - Handle HTTP response status codes and headers
  - Manage cookies / authorization data between requests

- **JSON handling**
  - Build JSON payloads for requests (e.g., login data, movie data)
  - Parse JSON responses from the server to extract relevant information

- **CLI experience**
  - Text-based, keyboard-driven interface
  - Input validation and clear feedback messages based on server responses

---

### Tech Stack

- **Language**: C (with a bit of Makefile for build automation)
- **Networking**: POSIX sockets / TCP
- **Protocol**: HTTP/1.1 (manually constructed requests)
- **Data format**: JSON (parsed using `parson`)
- **Build system**: `Makefile`

Key source files (from [`Online-Movie-Library-CLI-Client`](https://github.com/GeorgeGrasu/Online-Movie-Library-CLI-Client)):

- `client.c` – main CLI loop and user interaction
- `requests.c` / `requests.h` – HTTP request builders (GET, POST, DELETE, etc.)
- `helpers.c` / `helpers.h` – utility functions for sockets and communication
- `buffer.c` / `buffer.h` – dynamic buffer implementation for sending/receiving data
- `parson.c` / `parson.h` – JSON parsing library

---

### Prerequisites

- A C compiler (e.g. `gcc`)
- `make`
- A POSIX-like environment (Linux, macOS, or WSL on Windows)
- Access to the corresponding movie library REST API server (URL/port configured in `client.c` / `helpers.c` / `requests.c` as needed)

---

### Building the Project

From the project root:

makeThis will compile the client and generate an executable (commonly named `client`).

To clean build artifacts:

make clean---

### Running the Client

After building:

./clientThe program will start a command-line loop where you can type commands such as:

- `register` – create a new user account
- `login` – authenticate and obtain access to the library
- `enter_library` – gain access to the movie library (often using a token)
- `get_books` / `get_movies` – list movies in the library
- `get_book <id>` / `get_movie <id>` – view details for a specific movie
- `add_book` / `add_movie` – add a new movie (admin rights required)
- `delete_book <id>` / `delete_movie <id>` – remove a movie by ID
- `logout` – end the current session
- `exit` – close the client

> Note: The exact command names and endpoints may depend on the server specification for your assignment. Adjust the commands above to match your actual implementation.

---

### Implementation Details

- **HTTP layer**
  - Manually constructs HTTP request lines, headers, and bodies.
  - Sends raw HTTP messages over TCP sockets to the server.
  - Reads responses into a dynamic `buffer` and parses status lines, headers, and bodies.

- **Session handling**
  - Extracts cookies and/or tokens from HTTP responses.
  - Reuses those in subsequent requests to maintain authenticated sessions and library access.

- **JSON processing**
  - Uses `parson` to:
    - Build JSON payloads (e.g. `{ "username": "...", "password": "..." }`)
    - Parse response payloads to display errors, movie lists, and movie details in a user-friendly way.

---

### Possible Extensions

- Add better error handling and reconnect logic for network failures.
- Improve the CLI UX (command history, better prompts, colored output).
- Add support for updating existing movies.
- Add automated tests for parsing and request-building functions.

---

### License

This project is for educational purposes (networking, HTTP, and client-server concepts).  
If you plan to publish or reuse it, consider adding an appropriate open-source license (e.g. MIT, GPL) to the repository.

# c-http-server
A minimal, multi-threaded HTTP/1.1 static file server written from scratch in C using POSIX sockets and pthreads.

## main function
I used `int argc` and `char *argv[]` so i can use a custom ports or a custom root folder.
First we set the server port to the default then check if there is any argument used when running the command we check if there is any error getting port (should be between 1 and 65535).
Then we use `socket` to start a socket then `setsockopt` to change the socket option and check if there is any errors.
Then we set an address family to use IPV4 and to let any address to connect (0.0.0.0) using `bind` and to `listen` on the `server_port` and we use `htons` so the program is compatible with any cpu architecture.
Then we make the kernel skip `SIGPIPE` signal and make the `keep_running` variable set to 0 when a `SIGINT` is triggered so the server shut down cleanly.
Then we enter the while loop and accept clients and check if accept is errored by a `SIGINT` or it did failed.
Then for every client accepted we allocate memory using `malloc` for each client to create him his own thread with `pthread_create` so the server handle multiple thread at once.

### handle_client function
First we set a timeout of 5 seconds for each client so they don't hold a thread forever.
Then we read request using `read_request(int client_fd, char *buffer, size_t max_len)` function and we get the method, path and version then we check that we don't get a malformed request.
Then we decode the url to get the right path using `url_decode(char *str)`.
And for every request we print every request details like time, method, etc using `log_request(const char *ip, const char *method, const char *path, int status)` and if there are errors in our request we only return a message for using `send_response(int client_fd, const char *status, const char *content_type, const char *body)` and if there is no error we serve a file using `serve_file(int client_fd, const char *path, int send_body)`.

### read_request function
This function read the request sent from the client using a buffer so the full request is read without any problem.

### url_decode function
This function get the full url and decode any %XX section and this algorithme use `hex_val(char c)` that return a value between 0 and 15 of an hexadecimal character.

### log_request function
This print information about the request: time, ip, method, path and status.

### send_response function
This function send a simple page with text with the status of the response and write it to the client with `write_all(int fd, const void *buf, size_t len)`.

### write_all function
Do the same as read_request and make sure that all of the response get written.

### serve_file function
First this function checks the path / or /about so it set the file path to index.html or about.html else it will set the file path to the one in the url then it will open the files then start by serving the header with 512B buffer using `write_all(int fd, const void *buf, size_t len)` and knowing the `Content-Type` by using `*get_content_type(const char *path)` function then we start writing using a 4kB buffer using `write_all(int fd, const void *buf, size_t len)` function.

### get_content_type function
Get the content type `text/html`, `text/css` etc with a simple if statement.

## build & run
```bash
git clone https://github.com/MohamedYemen-Sellemi/c-http-server.git
cd c-http-server
make
./server
```
**you can use** `./server [port number] [root folder]`
**default port is 8081 and default root folder is ./public** 
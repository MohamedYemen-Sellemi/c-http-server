#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>

#define port 8081

void send_response (int client_fd, const char *status, const char *content_type, const char *body)
{
  char header[512];
  size_t body_len = strlen(body);
  
  int header_len = snprintf(header, sizeof(header), 
    "HTTP/1.1 %s\r\n"
    "Content-Type: %s\r\n"
    "Content-Length: %zu\r\n"
    "Connection: close\r\n"
    "\r\n", 
    status, content_type, body_len
  );

  if (header_len < 0 || (size_t)header_len >= sizeof(header))
  {
    fprintf(stderr, "buffer overflow of header\n");
    return;
  }
  if (write(client_fd, header, header_len) < 0)
  {
    perror("header write failed");
  }
  if (write(client_fd, body, body_len) < 0)
  {
    perror("body write failed");
  }
}

int main()
{
  int socket_fd;
  struct sockaddr_in address = {0};
  int opt = 1;
  socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (socket_fd < 0)
  {
    perror("socket failed");
    exit(EXIT_FAILURE);
  }
  if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
  {
    perror("setsockopt failed");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(port);
  if (bind(socket_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
  {
    perror("bind failed");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }
  if (listen(socket_fd, 10) < 0)
  {
    perror("listen failed");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }
  printf("listening on http://127.0.0.1:%d\n", port);
  printf("Press Ctrl+c to stop\n");
  while (1)
  {
    int client_fd = accept(socket_fd, NULL, NULL);
    if (client_fd < 0){
      perror("accept failed");
      continue;
    }
    printf("-- client accepted --\n");
    char buffer[4096];
    ssize_t bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
    if (bytes_read > 0)
    {
      buffer[bytes_read] = '\0';
      printf("incoming request (%zd bytes)\n%s\n", bytes_read, buffer);
      char method[16];
      char path[256];
      char version[16];
      if (sscanf(buffer, "%15s %255s %15s", method, path, version) == 3)
      {
        printf("method : %s\npath : %s\nversion : %s\n", method, path, version);
      }
      else
      {
        fprintf(stderr, "malformed http request\n");
        send_response(client_fd, "400 Bad Request", "text/plain", "Malformed request\n");
        close(client_fd);
        continue;
      }
      if (strcmp(method, "GET") != 0)
      {
        fprintf(stderr, "method is not GET\n");
        send_response(client_fd, "405 Method Not Allowed", "text/plain", "only GET method is allowed\n");
        close(client_fd);
        continue;
      }
      if (strstr(path, "..") != NULL || path[0] != '/')
      {
        fprintf(stderr, "forbidden request\n");
        send_response(client_fd, "403 Forbidden", "text/plain", "forbidden\n");
        close(client_fd);
        continue;
      }
      if (strcmp(path, "/") == 0)
      {
        send_response(client_fd, "200 OK", "text/plain", "home page\n");
      }
      else if(strcmp("/about", path) == 0)
      {
        send_response(client_fd, "200 OK", "text/plain", "about page\n");
      }
      else
      {
        send_response(client_fd, "404 Not Found", "text/plain", "not found\n");
      } 
    }
    close(client_fd);
  }
  close(socket_fd);
  return 0;
}
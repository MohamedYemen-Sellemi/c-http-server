#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>

#define port 8081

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
      char method[16];
      char path[256];
      char version[16];
      if (sscanf(buffer, "%15s %255s %15s", method, path, version) == 3)
      {
        printf("method : %s\npath : %s\nversion : %s\n", method, path, version);
      }
      else
      {
        fprintf(stderr, "failed to get method, path and version\n");
        close(client_fd);
        continue;
      }
      printf("incoming request (%zd bytes)\n%s\n", bytes_read, buffer);
      const char *response;
      if (strcmp(path, "/") == 0)
      {
        response = 
          "HTTP/1.1 200 OK\r\n"
          "Content-Type: text/plain\r\n"
          "Content-Length: 10\r\n"
          "Connection: close\r\n"
          "\r\n"
          "home page\n";
      }
      else if(strcmp("/about", path) == 0)
      {
        response = 
          "HTTP/1.1 200 OK\r\n"
          "Content-Type: text/plain\r\n"
          "Content-Length: 11\r\n"
          "Connection: close\r\n"
          "\r\n"
          "about page\n";
      }
      else
      {
        response = 
          "HTTP/1.1 404 Not Found\r\n"
          "Content-Type: text/plain\r\n"
          "Content-Length: 10\r\n"
          "Connection: close\r\n"
          "\r\n"
          "not found\n";
      }
      ssize_t bytes_written = write(client_fd, response, strlen(response));
      if (bytes_written < 0)
      {
        perror("write failed");
      }
    }
    close(client_fd);
  }
  close(socket_fd);
  return 0;
}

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
      printf("incoming request (%zd bytes)\n%s\n", bytes_read, buffer);
    }
    const char *response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 12\r\nConnection: close\r\n\r\nHello World\n";
    ssize_t bytes_written = write(client_fd, response, strlen(response));
    if (bytes_written < 0)
    {
      perror("write failed");
    }
    close(client_fd);
  }
  close(socket_fd);
  return 0;
}

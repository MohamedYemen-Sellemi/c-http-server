#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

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
    sleep(1);
  }
  close(socket_fd);
  return 0;
}

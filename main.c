#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#include <errno.h>
#include <ctype.h>
#include <pthread.h>

#define port 8081

ssize_t write_all(int fd, const void *buf, size_t len)
{
  const char *ptr = (const char *)buf;
  size_t total_written = 0;
  while (total_written < len)
  {
    ssize_t n = write(fd, ptr + total_written, len - total_written);
    if (n < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }
      return -1;
    }
    total_written += (size_t)n;
  }
  return (ssize_t)total_written;
}

ssize_t read_request(int client_fd, char *buffer, size_t max_len)
{
  size_t total_read = 0;

  while (total_read < max_len - 1)
  {
    ssize_t n = read(client_fd, buffer + total_read, max_len - 1 - total_read);
    if (n < 0)
    {
      if (errno == EINTR)
      {
        continue;
      }
      return -1; 
    }
    if (n == 0)
    {
      break;
    }
    total_read += (size_t)n;
    buffer[total_read] = '\0';
    if (strstr(buffer, "\r\n\r\n") != NULL)
    {
      break;
    }
  }
  return (ssize_t)total_read;
}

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
  if (write_all(client_fd, header, header_len) < 0)
  {
    perror("header write failed");
    return;
  }
  if (write_all(client_fd, body, body_len) < 0)
  {
    perror("body write failed");
  }
}

const char *get_content_type(const char *path)
{
  const char *extension = strrchr(path, '.');
  if (extension == NULL) return "application/octet-stream";
  if (strcmp(extension, ".html") == 0) return "text/html";
  if (strcmp(extension, ".css") == 0) return "text/css";
  if (strcmp(extension, ".js") == 0) return "application/javascript";
  if (strcmp(extension, ".png") == 0) return "image/png";
  if (strcmp(extension, ".jpg") == 0) return "image/jpeg";
  if (strcmp(extension, ".txt") == 0) return "text/plain";

  return "application/octet-stream";
}

void serve_file(int client_fd, const char *path, int send_body)
{
  char file_path[512];
  if (strcmp(path, "/") == 0)
  {
    snprintf(file_path, sizeof(file_path), "public/index.html");
  }
  else if (strcmp(path, "/about") == 0)
  {
    snprintf(file_path, sizeof(file_path), "public/about.html");
  }
  else
  {
    snprintf(file_path, sizeof(file_path), "public%s", path);
  }

  int file_fd = open(file_path, O_RDONLY);
  if (file_fd < 0)
  {
    send_response(client_fd, "404 Not Found", "text/plain", "404 not found\n");
    return;
  }

  struct stat st;
  if (fstat(file_fd, &st) < 0 || !S_ISREG(st.st_mode))
  {
    close(file_fd);
    send_response(client_fd, "404 Not Found", "text/plain", "404 not found\n");
    return;
  }

  char header[512];
  int header_len = snprintf(header, sizeof(header), 
    "HTTP/1.1 200 OK\r\n"
    "Content-Type: %s\r\n"
    "Content-Length: %lld\r\n"
    "Connection: close\r\n"
    "\r\n",
    get_content_type(file_path),
    (long long)st.st_size
  );

  if(header_len < 0 || (size_t)header_len >= sizeof(header))
  {
    close(file_fd);
    fprintf(stderr, "Header buffer overflow\n");
    return;
  }

  if (write_all(client_fd, header, header_len) < 0)
  {
    perror("failed to write header");
    close(file_fd);
    return;
  }

  if (!send_body)
  {
    close(file_fd);
    return;
  }

  char file_buf[4096];
  ssize_t bytes_read;
  while ((bytes_read = read(file_fd, file_buf, sizeof(file_buf))) > 0)
  {
    if (write_all(client_fd, file_buf, bytes_read) < 0)
    {
      fprintf(stderr, "failed to write on body\n");
      break;
    }
  }
  close(file_fd);
}

static volatile sig_atomic_t keep_running = 1;
void handle_sigint(int sig)
{
  (void)sig;
  keep_running = 0;
}

int hex_val(char c)
{
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
void url_decode(char *str)
{
  char *src = str;
  char *dst = str;
  while (*src)
  {
    if (*src == '%' && isxdigit((unsigned char)*(src + 1)) && isxdigit((unsigned char)*(src + 2)))
    {
      int high = hex_val(*(src + 1));
      int low = hex_val(*(src + 2));
      *dst++ = (char)((high << 4) | low);
      src += 3;
    }
    else
    {
      *dst++ = *src++;
    }
  }
  *dst = '\0';
}

void *handle_client(void *arg)
{
  int client_fd = *(int *)arg;
  free(arg);
  printf("-- client accepted --\n");
  char buffer[4096];
  ssize_t bytes_read = read_request(client_fd, buffer, sizeof(buffer));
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
      return NULL;
    }
    char *query = strchr(path, '?');
    if (query != NULL)
    {
      *query = '\0';
    }
    url_decode(path);
    int is_head = (strcmp(method, "HEAD") == 0);
    if (strcmp(method, "GET") != 0 && !is_head)
    {
      fprintf(stderr, "method is not GET or HEAD\n");
      send_response(client_fd, "405 Method Not Allowed", "text/plain", "only GET method is allowed\n");
      close(client_fd);
      return NULL;
    }
    if (strstr(path, "..") != NULL || path[0] != '/')
    {
      fprintf(stderr, "forbidden request\n");
      send_response(client_fd, "403 Forbidden", "text/plain", "forbidden\n");
      close(client_fd);
      return NULL;
    }
    serve_file(client_fd, path, !is_head);
  }
  close(client_fd);
  return NULL;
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

  signal(SIGPIPE, SIG_IGN);
  struct sigaction sa = {0};
  sa.sa_handler = handle_sigint;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  if (sigaction(SIGINT, &sa, NULL) < 0)
  {
    perror("sigaction failed");
    close(socket_fd);
    exit(EXIT_FAILURE);
  }

  while (keep_running)
  {
    int client_fd = accept(socket_fd, NULL, NULL);
    if (client_fd < 0){
      if (errno == EINTR)
      {
        break;
      }
      perror("accept failed");
      continue;
    }

    int *pclient = malloc(sizeof(int));
    if (pclient == NULL)
    {
      perror("malloc failed");
      close(client_fd);
      continue;
    }
    *pclient = client_fd;

    pthread_t tid;
    if (pthread_create(&tid, NULL, handle_client, pclient) != 0)
    {
      perror("pthread_create failed");
      close(client_fd);
      free(pclient);
      continue;
    }
    pthread_detach(tid);
  }
  printf("server shutting down cleanly\n");
  close(socket_fd);
  return 0;
}
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

// all header files
#include "../core/types.h"
#include "player.h"
#include "server_data.h"
#include "../core/history_manager.h"

// global variables definitions
#include "state.c"

HistoryManager history_manager;
Player players[MAX_PLAYERS];
pthread_mutex_t players_mutex = PTHREAD_MUTEX_INITIALIZER;
ServerData server_data;
char** global_argv;

// data structures/utils implementations
#include "../core/network_utils.c"
#include "../core/history_manager.c"
#include "../core/stroke_manager.c"
#include "../core/uncommitted_strokes_queue.c"
#include "player.c"
#include "server_data.c"

// program components
#include "handle_client.c"

// get sockaddr, IPv4 or IPv6:
void* get_in_addr(struct sockaddr* sa) {
  if (sa->sa_family == AF_INET) { return &(((struct sockaddr_in*)sa)->sin_addr); }
  return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

int main(int argc, char* argv[]) {
  if (argc < 2) {
    printf("Please add a file location.\n");
    return 0;
  }

  global_argv = argv;

  FILE* fptr = fopen(argv[1], "r");

  if (fptr == NULL) {
    printf("File does not exist, creating one.\n");

    fptr = fopen(argv[1], "w");
    if (fptr == NULL) {
      fprintf(stderr, "Error: could not create file '%s'\n", argv[1]);
      return 1;
    }

    if (fprintf(fptr, "0") < 0) {
      fprintf(stderr, "Error: failed to write default config\n");
      fclose(fptr);
      return 1;
    }

    fclose(fptr);

    // Reopen for reading
    fptr = fopen(argv[1], "r");
    if (fptr == NULL) {
      fprintf(stderr, "Error: could not reopen file '%s'\n", argv[1]);
      return 1;
    }
  }

  SD_reconstruct_memory(&server_data, fptr);
  fclose(fptr);

  // listen on sock_fd, new connection on new_fd
  int sockfd, new_fd;
  struct addrinfo hints, *servinfo, *p;
  struct sockaddr_storage their_addr;  // connector's address info
  socklen_t sin_size;
  int yes = 1;
  char s[INET6_ADDRSTRLEN];
  int rv;

  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;  // use my IP

  if ((rv = getaddrinfo(NULL, PORT, &hints, &servinfo)) != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
    return 1;
  }

  // loop through all the results and bind to the first we can
  for (p = servinfo; p != NULL; p = p->ai_next) {
    if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
      perror("server: socket");
      continue;
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
      perror("setsockopt");
      exit(1);
    }

    if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
      close(sockfd);
      perror("server: bind");
      continue;
    }

    break;
  }

  freeaddrinfo(servinfo);  // all done with this structure

  if (p == NULL) {
    fprintf(stderr, "server: failed to bind\n");
    exit(1);
  }

  if (listen(sockfd, BACKLOG) == -1) {
    perror("listen");
    exit(1);
  }

  printf("server: waiting for connections...\n");

  // initalize all players to inactive
  // shouldn't need a lock here since this happens
  // before accepting any connections or creating threads
  for (size_t i = 0; i < MAX_PLAYERS; i++) {
    players[i].active = false;
    players[i].x = 0;
    players[i].y = 0;
  }


  // initialize the history manager
  HM_init(&history_manager);

  print_players();

  while (1) {  // main accept() loop
    sin_size = sizeof their_addr;
    new_fd = accept(sockfd, (struct sockaddr*)&their_addr, &sin_size);
    if (new_fd == -1) {
      perror("accept");
      continue;
    }

    inet_ntop(their_addr.ss_family, get_in_addr((struct sockaddr*)&their_addr), s, sizeof s);

    printf("server: got connection from %s\n", s);

    // save the fd somewhere because it might be
    // overwritten if connections are coming in fast
    // enough!!
    int* new_sock = malloc(sizeof(int));
    *new_sock = new_fd;

    // create the threads for each player
    pthread_t thread_id;
    pthread_create(&thread_id, NULL, handle_client, new_sock);
    pthread_detach(thread_id);
  }

  return 0;
}

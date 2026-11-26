#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// all headers
#include "../core/network_utils.h"
#include "../core/types.h"
#include "queue.h"

// global variables
#include "globals.c"

#define PORT "3490"
#define MAXDATASIZE 500

int sockfd;
_Atomic bool is_network_thread_running = true;

void handle_server_packet(HeaderMessage* header, void* buf) {
  printf("I have been called! %hd\n", header->type);

  switch (header->type) {
    case PLAYER_JOIN_EVENT: {
      PlayerPositionUpdatePacket* cast_helper = (PlayerPositionUpdatePacket*)buf;

      PlayerPositionUpdatePacket player = {
          .player_index = (int16_t)ntohs((uint16_t)cast_helper->player_index),
          .x = (int16_t)ntohs((uint16_t)cast_helper->x),
          .y = (int16_t)ntohs((uint16_t)cast_helper->y),
      };

      join_player(player);
      return;
    }
    case PLAYER_MOVE_UPDATE: {
      PlayerPositionUpdatePacket* cast_helper = (PlayerPositionUpdatePacket*)buf;

      printf(
          "Player %hd moving at %hd and %hd\n", (int16_t)ntohs((uint16_t)cast_helper->player_index),
          (int16_t)ntohs((uint16_t)cast_helper->x), ntohs((uint16_t)cast_helper->y)
      );

      move_player_position(
          (int16_t)ntohs((uint16_t)cast_helper->player_index),
          (int16_t)ntohs((uint16_t)cast_helper->x), (int16_t)ntohs((uint16_t)cast_helper->y)
      );
      return;
    }
    case PLAYER_LEAVE_EVENT: {
      uint16_t* cast_helper = (uint16_t*)buf;
      uint16_t player_index = (uint16_t)ntohs(*cast_helper);

      mark_player_inactive(player_index);
      return;
    }
    case PLAYER_DATA_ASSIGNMENT: {
      PlayerJoinData* cast_helper = (PlayerJoinData*)buf;
      PlayerJoinData player_join_data = *cast_helper;

      uint32_t strokes_len = (uint32_t)ntohl(player_join_data.strokes_len);
      uint32_t points_len = (uint32_t)ntohl(player_join_data.points_len);

      uint32_t s_entries_len = (uint32_t)ntohl(player_join_data.entry_indexes_len);
      uint32_t starting_refs_len = (uint32_t)ntohl(player_join_data.starting_refs_len);

      // this is easily the most disgusting part of the entire codebase
      // mainly due to the pointer manipulation fuckery to obtain the buffer 
      // addresses of every single buffer we have to process (restore/reconstruct
      // the memory using them).
      //
      // Examples of buffers:
      //  - strokes
      //  - points
      //  - entries
      //  - starting_refs players
      //  - starting_refs stroke_indexes
      //
      // Essentially, we have along buffer of contiguous data arrays,
      // each array of a specific item-size and total-length.
      // The pointers here figure out where each array starts.
      if (strokes_len > 0 && points_len > 0) {
        printf("Restoring state....\n");
        Stroke* strokes = (Stroke*)&cast_helper[1];

        int points_offset = sizeof(PlayerJoinData) + strokes_len * sizeof(Stroke);
        StrokePoint* points = (StrokePoint*)&((char*)cast_helper)[points_offset];

        int s_entries_offset = points_offset + points_len * sizeof(StrokePoint);
        SEntry* s_entries =
            s_entries_len > 0 ? (SEntry*)&((char*)cast_helper)[s_entries_offset] : NULL;

        int starting_refs_players_offset = s_entries_offset + s_entries_len * sizeof(SEntry);
        uint16_t* starting_refs_players =
            starting_refs_len > 0 ? (uint16_t*)&((char*)cast_helper)[starting_refs_players_offset]
                                  : NULL;

        int starting_refs_stroke_indexes_offset =
            starting_refs_players_offset + starting_refs_len * sizeof(uint16_t);
        int32_t* starting_refs_stroke_indexes =
            starting_refs_len > 0
                ? (int32_t*)&((char*)cast_helper)[starting_refs_stroke_indexes_offset]
                : NULL;

        HM_restore_state(
            &history_manager, strokes, strokes_len, points, points_len, s_entries, s_entries_len,
            starting_refs_players, starting_refs_stroke_indexes, starting_refs_len
        );
      }

      // --- Setting the global my_player_index variable LAST THING here ---
      // This is because things on the main thread depend on this variable
      // to start rendering UI elements
      my_player_index = (uint16_t)ntohs(player_join_data.player_index);

      printf("Assigned my unique index to be %d\n", my_player_index);
      return;
    }
    case PLAYER_STROKE_START: {
      printf("SOMEONE STARTED A STROKE\n");
      int16_t* cast_helper = (int16_t*)buf;
      uint16_t drawing_player_index = (uint16_t)ntohs(*cast_helper);

      player_current_strokes[drawing_player_index] =
          HM_start_stroke(&history_manager, drawing_player_index);
      return;
    }
    case PLAYER_POINT_ADD: {
      printf("SOMEONE ADDED A POINT\n");
      AddPointMessage* cast_helper = (AddPointMessage*)buf;
      uint16_t drawing_player_index = (uint16_t)ntohs(cast_helper->player_index);

      int16_t mouseX = (uint16_t)ntohs(cast_helper->mouseX);
      int16_t mouseY = (uint16_t)ntohs(cast_helper->mouseY);

      HM_add_points(
          player_current_strokes[drawing_player_index],
          &(StrokePoint){.opacity = 1, .x = (int16_t)mouseX, .y = (int16_t)mouseY}, 1
      );
      return;
    }
    case PLAYER_STROKE_END: {
      printf("SOMEONE ENDED A STROKE\n");

      int16_t* cast_helper = (int16_t*)buf;
      uint16_t drawing_player_index = (uint16_t)ntohs(*cast_helper);

      HM_end_stroke(&history_manager, &player_current_strokes[drawing_player_index]);
      return;
    }
    case PLAYER_UNDO_STROKE: {
      printf("SOMEONE UNDO A STROKE\n");

      int16_t* cast_helper = (int16_t*)buf;
      uint16_t drawing_player_index = (uint16_t)ntohs(*cast_helper);

      HM_undo(&history_manager, drawing_player_index);
      return;
    }
    case PLAYER_REDO_STROKE: {
      printf("SOMEONE REDO A STROKE\n");

      int16_t* cast_helper = (int16_t*)buf;
      uint16_t drawing_player_index = (uint16_t)ntohs(*cast_helper);

      HM_redo(&history_manager, drawing_player_index);
      return;
    }
    default: {
      printf("Recieved a header message of unknown type\n");
      return;
    }
  }
}

void* receive_server_updates() {
  while (is_network_thread_running) {
    HeaderMessage header;
    int status = recv_exact(sockfd, &header, sizeof(HeaderMessage));
    if (status == 1) {
      printf("Connection closed!\n");
      break;
    }
    if (status == -1) {
      perror("recv header");
      break;
    }

    header.length = ntohs(header.length);
    header.type = ntohs(header.type);

    if (header.length == 0) {
      handle_server_packet(&header, NULL);
      continue;
    }

    if (header.length > MAX_HEADER_LENGTH) {
      printf("Suspicously large payload length %u\n", header.length);
      break;
    }

    char body[header.length];
    printf(" --- recieving length %u\n", header.length);
    status = recv_exact(sockfd, body, header.length);
    if (status == 1) {
      printf("Connection closed!\n");
      break;
    }
    if (status == -1) {
      perror("recv header");
      break;
    }
    printf("The status is %d\n", status);

    handle_server_packet(&header, body);
  }

  return NULL;
}

// get sockaddr, IPv4 or IPv6:
void* get_in_addr(struct sockaddr* sa) {
  if (sa->sa_family == AF_INET) { return &(((struct sockaddr_in*)sa)->sin_addr); }

  return &(((struct sockaddr_in6*)sa)->sin6_addr);
}

void* network_worker_handler() {
  struct addrinfo hints, *servinfo, *p;
  int rv;
  int yes = 1;
  char s[INET6_ADDRSTRLEN];

  if (strnlen(host, 499) == 0) {
    printf("Select the host plz: ");
    if (scanf("%s", host) == EOF) perror("host scanf");
  }

  memset(&hints, 0, sizeof hints);
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  if ((rv = getaddrinfo(host, PORT, &hints, &servinfo)) != 0) {
    fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
    exit(1);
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

    if (connect(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
      perror("client: connect");
      close(sockfd);
      continue;
    }

    break;
  }

  if (p == NULL) {
    fprintf(stderr, "server: failed to find address\n");
    exit(1);
  }

  inet_ntop(p->ai_family, get_in_addr((struct sockaddr*)p->ai_addr), s, sizeof s);
  printf("sizeof s: %ld\n ", sizeof(s));
  printf("client: connected to %s\n", s);

  freeaddrinfo(servinfo);  // all done with this structure

  // flag for main to start SDL2 window
  connected = true;

  /// --- send the username of the player to the server ---
  HeaderMessage send_header;

  // TODO: the size of the username is hardcoded to 50 here
  size_t username_len = strnlen(global_argv[2], 50);
  printf("Sending a %ld byte username\n", username_len);
  send_header =
      (HeaderMessage){.length = htons(username_len), .type = htons(PLAYER_USERNAME_ASSIGNMENT)};

  send(sockfd, &send_header, sizeof(send_header), 0);
  send(sockfd, global_argv[2], username_len, 0);

  // ---- LISTENING TO SERVER UPDATES -----
  // spawn a different thread for listening to server updates and adding the
  // updates to the queue so that the main thread can dequeue server updates and
  // show them on the UI

  pthread_t updates_listener_thread;
  pthread_create(&updates_listener_thread, NULL, receive_server_updates, NULL);

  // the sender thread goes through this loop
  send_header = (HeaderMessage){.length = htons(sizeof(MoveAction)), .type = htons(MOVE_ACTION)};

  HeaderMessage start_stroke_header = {.length = 0, .type = htons(PLAYER_STROKE_START)};
  HeaderMessage end_stroke_header = {.length = 0, .type = htons(PLAYER_STROKE_END)};
  HeaderMessage undo_stroke_header = {.length = 0, .type = htons(PLAYER_UNDO_STROKE)};
  HeaderMessage redo_stroke_header = {.length = 0, .type = htons(PLAYER_REDO_STROKE)};
  HeaderMessage add_points_header = {
      .length = htons(sizeof(AddPointMessage)), .type = htons(PLAYER_POINT_ADD)
  };

  // ------ This thread dequeues the events generated by UI thread ------
  // It sends these events to the server
  while (is_network_thread_running) {
    pthread_mutex_lock(&strokes_queue.mutex);
    while (QU_is_empty(&strokes_queue)) {
      pthread_cond_wait(&strokes_queue.cond, &strokes_queue.mutex);
    }

    QueueItem data = QU_dequeue(&strokes_queue).QueueItem;

    pthread_mutex_unlock(&strokes_queue.mutex);

    switch (data.type) {
      case StartStroke: {
        printf("START_STROKE\n");
        send(sockfd, &start_stroke_header, sizeof(start_stroke_header), 0);
        continue;
      }
      case EndStroke: {
        printf("END_POINT\n");
        send(sockfd, &end_stroke_header, sizeof(end_stroke_header), 0);
        continue;
      }
      case UndoStroke: {
        printf("UNDO_STROKE\n");
        send(sockfd, &undo_stroke_header, sizeof(redo_stroke_header), 0);
        continue;
      }
      case RedoStroke: {
        printf("UNDO_STROKE\n");
        send(sockfd, &redo_stroke_header, sizeof(redo_stroke_header), 0);
        continue;
      }
      case AddPoint: {
        printf("ADD_POINT\n");
        data.AddPointMessage.mouseX = (int16_t)htons((uint16_t)data.AddPointMessage.mouseX);
        data.AddPointMessage.mouseY = (int16_t)htons((uint16_t)data.AddPointMessage.mouseY);

        send(sockfd, &add_points_header, sizeof(add_points_header), 0);
        send(sockfd, &data.AddPointMessage, sizeof(data.AddPointMessage), 0);
        continue;
      }
    }
  }

  //    pthread_mutex_lock(&actions_queue.mutex);
  //    while (QU_is_empty(&actions_queue)) {
  //      pthread_cond_wait(&actions_queue.cond, &actions_queue.mutex);
  //    }
  //
  //    printf("Dequeueing\n");
  //
  //    MoveAction data = QU_dequeue(&actions_queue).MoveAction;
  //
  //    pthread_mutex_unlock(&actions_queue.mutex);
  //
  //    data.x = (int16_t)htons((uint16_t)data.x);
  //    data.y = (int16_t)htons((uint16_t)data.y);
  //
  //    send(sockfd, &send_header, sizeof(send_header), 0);
  //    send(sockfd, &data, sizeof(data), 0);
  //  }

  is_network_thread_running = false;
  close(sockfd);

  pthread_join(updates_listener_thread, NULL);

  return NULL;
}

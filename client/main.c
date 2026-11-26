#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// all header files
#include "../core/history_manager.h"
#include "../core/types.h"
#include "queue.h"

// global variable definitions
#include "globals.c"

HistoryManager history_manager;
Queue actions_queue;
Queue strokes_queue;
bool connected = false;
char host[500] = "";
uint16_t my_player_index = UINT16_MAX;
char** global_argv;
UncommittedStroke* player_current_strokes[MAX_PLAYERS];

Player players[MAX_PLAYERS];
pthread_mutex_t players_mutex = PTHREAD_MUTEX_INITIALIZER;

// data structures/utils implementations
#include "../core/history_manager.c"
#include "../core/network_utils.c"
#include "../core/stroke_manager.c"
#include "../core/uncommitted_strokes_queue.c"
#include "player.c"
#include "queue.c"

// program components
#include "network.c"

void sleep_ms(int milliseconds) {
  struct timespec ts;
  ts.tv_sec = milliseconds / 1000;
  ts.tv_nsec = (milliseconds % 1000) * 1000000;
  nanosleep(&ts, NULL);
}

// the main program starting point: window initialization and event polling
int main(int argc, char* argv[]) {
  // if (argc >= 2) { strncpy(host, argv[1], 499); }
  // TODO: Find a nicer way to do this. perhaps load a window first and ask user to type it in
  // Even better would be to cache in the username and all the hosts the user connects to
  if (argc < 3) {
    printf("Usage: ./build/client localhost username\n");
    return 0;
  }
  strncpy(host, argv[1], 499);

  global_argv = argv;

  HM_init(&history_manager);
  QU_initalize(&actions_queue, 100);
  QU_initalize(&strokes_queue, 100);

  // initalize all players to inactive
  // shouldn't need a lock here since this happens
  // before accepting any connections or creating threads
  for (size_t i = 0; i < MAX_PLAYERS; i++) {
    players[i].active = false;
    players[i].x = 0;
    players[i].y = 0;
  }

  pthread_t network_thread;
  pthread_create(&network_thread, NULL, network_worker_handler, NULL);
  pthread_detach(network_thread);

  // Wait for my_player_index to be assigned
  // (Meaning the other state data, if applicable,
  // have been recieved and restored to history_manager).
  // This allows us to safely start the window and other
  // Main Thread functionality.
  while (my_player_index == UINT16_MAX) { sleep_ms(100); }

  // Pointers for the window and renderer
  SDL_Window* window = NULL;
  SDL_Renderer* renderer = NULL;
  // Flag to control the main loop
  bool gameIsRunning = true;
  SDL_Event event;

  // 1. Initialize SDL's video subsystem
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    fprintf(stderr, "SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
    return 1;
  }

  // 2. Create the window
  window = SDL_CreateWindow("SDL2 Window", 800, 600, 0);
  if (window == NULL) {
    fprintf(stderr, "Window could not be created! SDL_Error: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
  }

  // 3. Create a renderer
  renderer = SDL_CreateRenderer(window, NULL);
  if (renderer == NULL) {
    fprintf(stderr, "Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 1;
  }

  // Try adaptive vsync first, fall back to standard
  if (!SDL_SetRenderVSync(renderer, SDL_RENDERER_VSYNC_ADAPTIVE)) {
    SDL_SetRenderVSync(renderer, 1);
  }

  // ---- Font Rendering ----
  if (!TTF_Init()) {
    SDL_Log("Couldn't initialize SDL_ttf: %s\n", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  TTF_Font* Sans = TTF_OpenFont("assets/OpenSans-Regular.ttf", 20);
  if (Sans == NULL) {
    printf("Couldn't load the font!!\n");
    exit(1);
  }

  uint32_t max_text_size = 100;
  char player_index_text[max_text_size];
  char entry_index_text[max_text_size];

  sprintf(player_index_text, "Player Index: %d\n", my_player_index);
  SEntry* curr_entry = SList_find_entry(&history_manager.stroke_manager.active_strokes_list, my_player_index);
  uint32_t entry_index = curr_entry == NULL ? -1 : curr_entry->data;
  sprintf(entry_index_text, "Entry Index: %d\n", entry_index);

  SDL_Color White = {255, 255, 255, 255};
  SDL_Surface* surfaceMessage = TTF_RenderText_Solid(
      Sans, player_index_text, strnlen(player_index_text, max_text_size), White
  );
  SDL_Surface* surfaceMessage2 = TTF_RenderText_Solid(
      Sans, entry_index_text, strnlen(entry_index_text, max_text_size), White
  );

  // now you can convert it into a texture
  SDL_Texture* Message = SDL_CreateTextureFromSurface(renderer, surfaceMessage);
  SDL_Texture* Message2 = SDL_CreateTextureFromSurface(renderer, surfaceMessage2);

  SDL_FRect Message_rect;
  Message_rect.x = 0;    // controls the rect's x coordinate
  Message_rect.y = 0;    // controls the rect's y coordinte
  Message_rect.w = 200;  // controls the width of the rect
  Message_rect.h = 25;   // controls the height of the rect

  SDL_FRect Message_rect2;
  Message_rect2.x = 0;    // controls the rect's x coordinate
  Message_rect2.y = 25;    // controls the rect's y coordinte
  Message_rect2.w = 200;  // controls the width of the rect
  Message_rect2.h = 25;   // controls the height of the rect

  //  Load an image into RAM (Surface)
  // Note: SDL_LoadBMP is built-in. For PNG, you'd use IMG_Load from SDL_image.
  SDL_Surface* tempSurface = SDL_LoadBMP("assets/blackbuck.bmp");

  if (!tempSurface) { printf("Unable to load image! SDL_Error: %s\n", SDL_GetError()); }

  // 2. "Upload" that image to the GPU (Texture)
  SDL_Texture* playerTexture = SDL_CreateTextureFromSurface(renderer, tempSurface);

  // 3. Free the RAM immediately; we don't need the Surface anymore
  SDL_DestroySurface(tempSurface);

  // Define position and size
  // for the main player
  SDL_FRect dstRect = {0, 0, 0, 0};
  dstRect.x = 100;  // Position X
  dstRect.y = 100;  // Position Y
  dstRect.w = 64;   // Width
  dstRect.h = 64;   // Height

  // define the position and size for all other players
  SDL_FRect dstRects[MAX_PLAYERS];

  for (size_t i = 0; i < MAX_PLAYERS; i++) {
    dstRects[i].w = 64;  // Width
    dstRects[i].h = 64;  // Height
  }

  SDL_FRect player_mouse;
  player_mouse.w = 10;
  player_mouse.h = 10;

  Uint64 last_time = SDL_GetTicks();  // Use 64-bit for modern SDL2
  float posX = 100.0f;                // Use floats for smooth movement
  float posY = 100.0f;                // Use floats for smooth movement
  float speed = 300.0f;               // 300 pixels per second

  MoveAction move_action = {.x = 0, .y = 0};

  float mouseX = -3000;
  float mouseY = -3000;

  bool is_mouse_left_button_down = false;

  // 4. Main game loop
  while (gameIsRunning) {
    Uint64 current_time = SDL_GetTicks();
    float deltaTime = (float)(current_time - last_time) / 1000.0f;  // Convert ms to seconds
    last_time = current_time;

    // 2. Apply Movement using Delta Time
    const bool* keyboard_state = SDL_GetKeyboardState(NULL);
    SDL_GetMouseState(&mouseX, &mouseY);

    // Handle events
    while (SDL_PollEvent(&event) != 0) {
      // User requests quit
      if (event.type == SDL_EVENT_QUIT) gameIsRunning = false;

      // Example: Move with Keyboard
      if (event.type == SDL_EVENT_KEY_DOWN) {
        switch (event.key.key) {
          case SDLK_Z: {
            if (keyboard_state[SDL_SCANCODE_LCTRL]) {
              if (keyboard_state[SDL_SCANCODE_LSHIFT]) {
                printf("Attempting redo\n");
                HM_redo(&history_manager, my_player_index);

                pthread_mutex_lock(&strokes_queue.mutex);
                QU_enqueue(&strokes_queue, (union PlayerAction){.QueueItem = {.type = RedoStroke}});
                pthread_cond_signal(&strokes_queue.cond);
                pthread_mutex_unlock(&strokes_queue.mutex);
              } else {
                printf("Attempting undo\n");
                HM_undo(&history_manager, my_player_index);

                pthread_mutex_lock(&strokes_queue.mutex);
                QU_enqueue(&strokes_queue, (union PlayerAction){.QueueItem = {.type = UndoStroke}});
                pthread_cond_signal(&strokes_queue.cond);
                pthread_mutex_unlock(&strokes_queue.mutex);
              }
            }
            break;
          }
          case SDLK_W: {
            if (keyboard_state[SDL_SCANCODE_LCTRL]) { gameIsRunning = false; }
            break;
          }
        }
      }

      // Example: Move with Keyboard
      if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (event.button.button == SDL_BUTTON_LEFT) {
          is_mouse_left_button_down = true;
          print_players();
          player_current_strokes[my_player_index] =
              HM_start_stroke(&history_manager, my_player_index);

          pthread_mutex_lock(&strokes_queue.mutex);
          QU_enqueue(&strokes_queue, (union PlayerAction){.QueueItem = {.type = StartStroke}});
          pthread_cond_signal(&strokes_queue.cond);
          pthread_mutex_unlock(&strokes_queue.mutex);
        }

        if (event.button.button == SDL_BUTTON_RIGHT) {}
      }

      if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        printf("Am i running?\n");
        if (event.button.button == SDL_BUTTON_LEFT) {
          is_mouse_left_button_down = false;
          HM_end_stroke(&history_manager, &player_current_strokes[my_player_index]);

          pthread_mutex_lock(&strokes_queue.mutex);
          QU_enqueue(&strokes_queue, (union PlayerAction){.QueueItem = {.type = EndStroke}});
          pthread_cond_signal(&strokes_queue.cond);
          pthread_mutex_unlock(&strokes_queue.mutex);
        }
      }
    }

    if (keyboard_state[SDL_SCANCODE_RIGHT]) posX += speed * deltaTime;
    if (keyboard_state[SDL_SCANCODE_LEFT]) posX -= speed * deltaTime;
    if (keyboard_state[SDL_SCANCODE_DOWN]) posY += speed * deltaTime;
    if (keyboard_state[SDL_SCANCODE_UP]) posY -= speed * deltaTime;

    if (is_mouse_left_button_down) {
      printf(
          "x: %d, y: %d. index=%u\n", (int)mouseX, (int)mouseY,
          history_manager.stroke_manager.strokes_len - (uint32_t)1
      );
      HM_add_points(
          player_current_strokes[my_player_index],
          &(StrokePoint){.opacity = 1, .x = (int16_t)mouseX, .y = (int16_t)mouseY}, 1
      );
      pthread_mutex_lock(&strokes_queue.mutex);
      QU_enqueue(
          &strokes_queue,
          (union PlayerAction){
              .QueueItem = {
                  .type = AddPoint,
                  .AddPointMessage = {
                      .player_index = my_player_index, .mouseX = mouseX, .mouseY = mouseY
                  }
              }
          }
      );
      pthread_cond_signal(&strokes_queue.cond);
      pthread_mutex_unlock(&strokes_queue.mutex);
    }

    // check if the player ended up moving at all
    if (move_action.x != (int16_t)posX || move_action.y != (int16_t)posY) {
      move_action.x = (int16_t)posX;
      move_action.y = (int16_t)posY;
      printf("I am moving to %hd and %hd\n", move_action.x, move_action.y);

      // Moved! Add that movement to the queue
      pthread_mutex_lock(&actions_queue.mutex);
      if (QU_is_full(&actions_queue)) printf("Queue full\n");
      else
        QU_enqueue(
            &actions_queue,
            (union PlayerAction){.MoveAction = {.x = move_action.x, .y = move_action.y}}
        );

      pthread_cond_signal(&actions_queue.cond);
      pthread_mutex_unlock(&actions_queue.mutex);
    }

    // 3. Update the Rect (casting float back to int for the GPU)
    dstRect.x = (int)posX;
    dstRect.y = (int)posY;

    // ----- Update Mouse Position -------
    player_mouse.x = mouseX;
    player_mouse.y = mouseY;

    // Rendering
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);  // Set draw color to black
    SDL_RenderClear(renderer);                       // Clear the screen with the draw color

    // ... Add your drawing code here ...

    // Render the texture to the screen at the location of dstRect
    // Passing NULL for the source rect means "use the whole image"
    SDL_RenderTexture(renderer, playerTexture, NULL, &dstRect);

    SDL_RenderTexture(renderer, Message, NULL, &Message_rect);
    SDL_RenderTexture(renderer, Message2, NULL, &Message_rect2);

    pthread_mutex_lock(&players_mutex);
    for (size_t i = 0; i < MAX_PLAYERS; i++) {
      if (players[i].active) {
        dstRects[i].x = players[i].x;
        dstRects[i].y = players[i].y;
        SDL_RenderTexture(renderer, playerTexture, NULL, &dstRects[i]);
      }
    }
    pthread_mutex_unlock(&players_mutex);

    // Render a custom mouse
    SDL_RenderTexture(renderer, playerTexture, NULL, &player_mouse);

    // Permenant history
    size_t point_cursor = 0;
    for (size_t s = 0; s < history_manager.stroke_manager.strokes_len; s++) {
      Stroke* stroke = &history_manager.stroke_manager.strokes[s];
      size_t stroke_end = point_cursor + stroke->points_len;

      if (stroke->undo) {
        point_cursor = stroke_end;
        continue;
      }

      SDL_SetRenderDrawColor(renderer, stroke->color_r, stroke->color_b, stroke->color_g, 255);
      for (size_t i = point_cursor + 1; i < stroke_end; i++) {
        SDL_SetRenderDrawColor(
            renderer, stroke->color_r, stroke->color_b, stroke->color_g,
            history_manager.stroke_manager.points[i].opacity
        );
        SDL_RenderLine(
            renderer, history_manager.stroke_manager.points[i].x,
            history_manager.stroke_manager.points[i].y,
            history_manager.stroke_manager.points[i - 1].x,
            history_manager.stroke_manager.points[i - 1].y
        );
      }
      point_cursor = stroke_end;
    }

    // Active strokes
    for (int i = 0; i < history_manager.ucs_queue.len; i++) {
      UncommittedStroke* current_ptr =
          history_manager.ucs_queue
              .array[(history_manager.ucs_queue.begin + i) % history_manager.ucs_queue.capacity];

      Stroke* current_stroke = &current_ptr->stroke;
      if (current_stroke->undo) continue;

      for (uint32_t j = 1; j < current_stroke->points_len; j++) {
        SDL_SetRenderDrawColor(
            renderer, (unsigned char)current_stroke->color_r,
            (unsigned char)current_stroke->color_b, (unsigned char)current_stroke->color_g,
            (unsigned char)current_ptr->points[j].opacity
        );

        SDL_RenderLine(
            renderer, current_ptr->points[j].x, current_ptr->points[j].y,
            current_ptr->points[j - 1].x, current_ptr->points[j - 1].y
        );
      }
    }

    SDL_RenderPresent(renderer);  // Update the screen
  }

  // 5. Cleanup and exit
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();

  // Text cleanup
  SDL_DestroySurface(surfaceMessage);
  SDL_DestroyTexture(Message);
  SDL_DestroySurface(surfaceMessage2);
  SDL_DestroyTexture(Message2);

  return 0;
}

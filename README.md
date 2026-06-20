# Setting up
For linux, You need SDL3 dependencies. Listed here depending on your distro
* https://wiki.libsdl.org/SDL3/README-linux

### NOT REQUIRED
The project is not yet complex enough to need these extensions:
```
libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
```
However, when the base networking model is complete the focus will shift on the art/drawing features and they will likely be needed.

# Compilation and Running

Using CMake:
```bash
cmake -B build -DCMAKE_C_COMPILER=clang -DSANITIZE=ON
cmake --build build
# ./build/server default.conf
# ./build/client localhost username
```
This will make both the client and server executables.

# Testing
```bash
# Runs all tests
cmake --build build && ./build/test

# Runs specific test modules
cmake --build build && ./build/test startingpoints history
```

# Security notice
This is just a practice project.
Due to the low-level nature of C, I advice you not to trust this code in a production environment, or run it at your own risk.

# Roadmap
- [x] Basic Client-Server Communication
- [x] Event Based Server Architecture with Thread-Per-Client approach
- [x] Simultaneous bi-directional communication on client side
- [x] Joining the server and keeping track of connected players on Client and Server
- [x] New player connections updates streamed to current players in the server
- [x] Real-time location updates
- [x] Migration to SDL3
- [x] Player disconnection updates streamed to other players
- [x] Client drawing functionality (basic)
- [ ] Local Undo/redo actions
- [ ] Server-side Undo/redo actions
- [ ] Canvas zoom/pan features (grid approach)
- [ ] Drawing actions streamed to other players
- [ ] Storing art files in an efficient format on the server and client
- [ ] More complex UI layouts 
  - [ ] accepting text input
  - [ ] buttons
  - [ ] modes
  - [ ] layers?
- [ ] UI Chatting functionality
- [ ] Cross-platform releases

# Folder structure
```
├── CMakeLists.txt
├── README.md
├── UNDO-REDO.md
├── WORKLOG.md
├── assets
│   └── blackbuck.bmp
├── client
│   ├── globals.c
│   ├── main.c
│   ├── network.c
│   ├── player.c
│   ├── player.h
│   ├── queue.c
│   └── queue.h
├── core
│   ├── dynamic_entry_list.h
│   ├── history_manager.c
│   ├── history_manager.h
│   ├── network_utils.c
│   ├── network_utils.h
│   ├── player_manager.h
│   ├── startstrokemap.h
│   ├── stroke_manager.c
│   ├── stroke_manager.h
│   ├── types.h
│   ├── uncommitted_strokes_queue.c
│   └── uncommitted_strokes_queue.h
├── server
│   ├── app.c
│   ├── handle_client.c
│   ├── player.c
│   ├── player.h
│   ├── server_data.c
│   ├── server_data.h
│   └── state.c
└── tests
    ├── history.c
    ├── startingpoints.c
    ├── test.c
    └── utils.c
```

# Inspiring projects
- https://github.com/drawpile/Drawpile
- https://wbo.ophir.dev/
- https://magma.com/
- https://tldraw.dev/
- And of course can't forget https://flockmod.com/

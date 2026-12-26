#ifndef BACKEND_SERVER_H
#define BACKEND_SERVER_H

#include "evaluation/metrics.h"
#include "evaluation/recorder.h"
#include "game_state.h"
#include "ipc/pipe_communication.h"
#include "threads/thread_manager.h"

// holding complete backend runtime context
typedef struct {
    GameState state;
    ThreadManager threads;
    PipeChannel ipc;
    MetricsAccumulator metrics;
    WorkloadRecorder recorder;
    bool running;
} BackendServer;

// initializing backend server with attached input/output pipe descriptors
bool backend_server_init(BackendServer *server, int read_fd, int write_fd);

// processing a single text command received over the ipc pipe
bool backend_server_handle_command(BackendServer *server, const char *line, char *out_msg, size_t out_max);

// running the main blocking pipe request loop until quit or eof
int backend_server_run(BackendServer *server);

// shutting down threads, recorder, and pipe descriptors safely
void backend_server_shutdown(BackendServer *server);

#endif

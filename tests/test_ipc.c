#include "../backend/backend_server.h"
#include "../backend/ipc/pipe_communication.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// testing bidirectional posix pipe messaging and invalid input validation
int main(void) {
    PipeChannel chan;
    assert(pipe_channel_create(&chan) == true);

    const char *msg = "STATE 1 12 16 1 1 10 100.0";
    assert(pipe_channel_write_line(&chan, msg) == true);

    char recv_buf[256];
    int len = pipe_channel_read_line(&chan, recv_buf, sizeof(recv_buf));
    assert(len > 0);
    assert(strcmp(recv_buf, msg) == 0);
    pipe_channel_close(&chan);

    // testing backend server command parsing and boundary error handling
    BackendServer server;
    assert(backend_server_init(&server, STDIN_FILENO, STDOUT_FILENO) == true);

    char out[4096];
    assert(backend_server_handle_command(&server, "PING", out, sizeof(out)) == true);
    assert(strcmp(out, "PONG") == 0);

    assert(backend_server_handle_command(&server, "SET_SCHEDULER INVALID_ALGO", out, sizeof(out)) == true);
    assert(strncmp(out, "ERROR|", 6) == 0);

    assert(backend_server_handle_command(&server, "LOAD_MAZE /nonexistent/maze.txt", out, sizeof(out)) == true);
    assert(strncmp(out, "ERROR|", 6) == 0);

    assert(backend_server_handle_command(&server, "POWERUP BONUS", out, sizeof(out)) == true);
    assert(strstr(out, "score=20") != NULL);

    backend_server_shutdown(&server);
    printf("test_ipc: pipe boundaries and backend error validation passed\n");
    return 0;
}

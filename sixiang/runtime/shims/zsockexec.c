#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>

static int mk(const char* name) {
    char p[256];
    snprintf(p, sizeof p, "/tmp/a17/s1/%s", name);
    unlink(p);
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un a;
    memset(&a, 0, sizeof a);
    a.sun_family = AF_UNIX;
    strncpy(a.sun_path, p, sizeof(a.sun_path) - 1);
    if (bind(s, (void*)&a, sizeof a)) { perror("bind"); exit(1); }
    if (listen(s, 8)) { perror("listen"); exit(1); }
    fcntl(s, F_SETFD, 0);
    return s;
}

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    mkdir("/tmp/a17/s1", 0755);
    for (int fd = 3; fd < 1024; fd++) close(fd);
    int s1 = mk("zygote");
    int s2 = mk("usap_pool_primary");
    char b[32];
    snprintf(b, sizeof b, "%d", s1); setenv("ANDROID_SOCKET_zygote", b, 1);
    snprintf(b, sizeof b, "%d", s2); setenv("ANDROID_SOCKET_usap_pool_primary", b, 1);
    fprintf(stderr, "SOCKSHIM zygote=%d usap=%d\n", s1, s2);
    DIR* d = opendir("/proc/self/fd");
    if (d) {
        struct dirent* e;
        fprintf(stderr, "FDS:");
        while ((e = readdir(d))) fprintf(stderr, " %s", e->d_name);
        closedir(d);
        fprintf(stderr, "\n");
    }
    execvp(argv[1], argv + 1);
    perror("execvp");
    return 1;
}

#include <iostream>
#include <cstring>
#include <csignal>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <cerrno>

volatile sig_atomic_t got_sighup = 0;

void sighup_handler(int) {
    got_sighup = 1;
}

int main() {
    int port = 8080;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "Слушаю порт " << port << std::endl;

    struct sigaction sa{};
    sa.sa_handler = sighup_handler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGHUP, &sa, nullptr);

    sigset_t block_mask, old_mask;
    sigemptyset(&block_mask);
    sigaddset(&block_mask, SIGHUP);
    sigprocmask(SIG_BLOCK, &block_mask, &old_mask);

    int client_fd = -1;
    char buf[1024];

    while (true) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(server_fd, &fds);
        if (client_fd != -1) {
            FD_SET(client_fd, &fds);
        }

        int maxfd = server_fd;
        if (client_fd > maxfd) maxfd = client_fd;

        int res = pselect(maxfd + 1, &fds, nullptr, nullptr, nullptr, &old_mask);

        if (res < 0) {
            if (errno == EINTR) {
                if (got_sighup) {
                    got_sighup = 0;
                    std::cout << "Получен SIGHUP" << std::endl;
                }
                continue;
            } else {
                perror("pselect");
                break;
            }
        }

        if (got_sighup) {
            got_sighup = 0;
            std::cout << "Получен SIGHUP" << std::endl;
        }

        if (FD_ISSET(server_fd, &fds)) {
            int new_fd = accept(server_fd, nullptr, nullptr);
            if (new_fd >= 0) {
                std::cout << "Новое подключение" << std::endl;
                if (client_fd != -1) {
                    close(new_fd);
                    std::cout << "Закрыл лишнее соединение" << std::endl;
                } else {
                    client_fd = new_fd;
                }
            }
        }

        if (client_fd != -1 && FD_ISSET(client_fd, &fds)) {
            int n = recv(client_fd, buf, sizeof(buf), 0);
            if (n > 0) {
                std::cout << "Получено " << n << " байт" << std::endl;
            } else {
                std::cout << "Клиент отключился" << std::endl;
                close(client_fd);
                client_fd = -1;
            }
        }
    }

    sigprocmask(SIG_SETMASK, &old_mask, nullptr);

    if (client_fd != -1) close(client_fd);
    close(server_fd);
    return 0;
}
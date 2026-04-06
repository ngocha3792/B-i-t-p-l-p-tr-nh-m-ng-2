#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <fcntl.h>
#include <ctype.h>

#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024
#define PORT 9000

void trim_newline(char *str) {
    int len = strlen(str);
    while (len > 0 && (str[len-1] == '\n' || str[len-1] == '\r')) {
        str[len-1] = '\0';
        len--;
    }
}

void to_lowercase(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

void generate_email(const char *full_name, const char *mssv, char *email) {
    char name_copy[BUFFER_SIZE];
    strncpy(name_copy, full_name, BUFFER_SIZE);
    to_lowercase(name_copy);

    char *words[50];
    int count = 0;
    char *token = strtok(name_copy, " ");
    while (token != NULL) {
        words[count++] = token;
        token = strtok(NULL, " ");
    }

    if (count == 0) {
        sprintf(email, "unknown.%s@sis.hust.edu.vn", mssv);
        return;
    }

    char initials[50] = "";
    for (int i = 0; i < count - 1; i++) {
        int len = strlen(initials);
        initials[len] = words[i][0];
        initials[len+1] = '\0';
    }

    sprintf(email, "%s.%s%s@sis.hust.edu.vn", words[count-1], initials, mssv);
}

void set_nonblocking(int sockfd) {
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);
}

int main() {
    int server_fd, new_socket, max_sd, sd, activity, i, valread;
    int client_socket[MAX_CLIENTS];
    int client_state[MAX_CLIENTS];
    char client_name[MAX_CLIENTS][BUFFER_SIZE];
    char client_mssv[MAX_CLIENTS][BUFFER_SIZE];
    struct sockaddr_in address;
    fd_set readfds;
    char buffer[BUFFER_SIZE];

    for (i = 0; i < MAX_CLIENTS; i++) {
        client_socket[i] = 0;
        client_state[i] = 0;
        memset(client_name[i], 0, BUFFER_SIZE);
        memset(client_mssv[i], 0, BUFFER_SIZE);
    }

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt));
    set_nonblocking(server_fd);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 5);

    printf("[*] Server non-blocking C dang chay tai port %d...\n", PORT);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);
        max_sd = server_fd;

        for (i = 0; i < MAX_CLIENTS; i++) {
            sd = client_socket[i];
            if (sd > 0) FD_SET(sd, &readfds);
            if (sd > max_sd) max_sd = sd;
        }

        activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);

        if (FD_ISSET(server_fd, &readfds)) {
            int addrlen = sizeof(address);
            new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
            set_nonblocking(new_socket);
            
            printf("[+] Client moi ket noi, socket fd: %d\n", new_socket);

            for (i = 0; i < MAX_CLIENTS; i++) {
                if (client_socket[i] == 0) {
                    client_socket[i] = new_socket;
                    client_state[i] = 0;
                    memset(client_name[i], 0, BUFFER_SIZE);
                    memset(client_mssv[i], 0, BUFFER_SIZE);
                    char *msg = "Nhap ho ten (Khong dau): ";
                    send(new_socket, msg, strlen(msg), 0);
                    break;
                }
            }
        }

        for (i = 0; i < MAX_CLIENTS; i++) {
            sd = client_socket[i];
            if (FD_ISSET(sd, &readfds)) {
                memset(buffer, 0, BUFFER_SIZE);
                valread = read(sd, buffer, BUFFER_SIZE - 1);

                if (valread == 0) {
                    printf("[-] Client fd %d ngat ket noi dot ngot.\n", sd);
                    close(sd);
                    client_socket[i] = 0;
                } else {
                    trim_newline(buffer);
                    if (strlen(buffer) == 0) continue;

                    if (client_state[i] == 0) {
                        strncpy(client_name[i], buffer, BUFFER_SIZE - 1);
                        printf("[*] Nhap ho ten tu fd %d: %s\n", sd, client_name[i]);
                        client_state[i] = 1;
                        char *msg = "Nhap MSSV: ";
                        send(sd, msg, strlen(msg), 0);
                    } else if (client_state[i] == 1) {
                        strncpy(client_mssv[i], buffer, BUFFER_SIZE - 1);
                        printf("[*] Nhap MSSV tu fd %d: %s\n", sd, client_mssv[i]);
                        
                        char email[BUFFER_SIZE];
                        generate_email(client_name[i], client_mssv[i], email);
                        printf("[+] Da tao email cho fd %d: %s\n", sd, email);
                        
                        char response[BUFFER_SIZE + 50];
                        sprintf(response, "Dia chi email cua ban la: %s\n", email);
                        send(sd, response, strlen(response), 0);
                        
                        printf("[-] Da phuc vu xong va dong ket noi fd: %d\n", sd);
                        close(sd);
                        client_socket[i] = 0;
                    }
                }
            }
        }
    }
    return 0;
}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define MAX_LEN 1024

int main(int argc, char *argv[]) {
   
    if (argc != 4) {
        printf("Cú pháp sử dụng: %s port_s ip_d port_d\n", argv[0]);
        return 1;
    }

   
    int port_s = atoi(argv[1]);
    char *ip_d = argv[2];
    int port_d = atoi(argv[3]);

    int sockfd;
    struct sockaddr_in server_addr, dest_addr;
    char buffer[MAX_LEN];

   
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Lỗi tạo socket");
        exit(EXIT_FAILURE);
    }

   
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port_s);

   
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Lỗi bind socket");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

   
    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port_d);
    if (inet_pton(AF_INET, ip_d, &dest_addr.sin_addr) <= 0) {
        perror("Địa chỉ IP không hợp lệ");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    fd_set readfds;
    int max_sd = sockfd > STDIN_FILENO ? sockfd : STDIN_FILENO;

    printf("--- BẮT ĐẦU UDP CHAT ---\n");
    printf("Đang lắng nghe trên cổng: %d\n", port_s);
    printf("Mục tiêu gửi đến: %s:%d\n", ip_d, port_d);
    printf("Bạn có thể bắt đầu gõ tin nhắn...\n\n");

  
    while (1) {
      
        FD_ZERO(&readfds);

       
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(sockfd, &readfds);

        
        int activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);

        if (activity < 0) {
            perror("Lỗi select");
            break;
        }

        
        if (FD_ISSET(sockfd, &readfds)) {
            struct sockaddr_in cli_addr;
            socklen_t len = sizeof(cli_addr);
            memset(buffer, 0, MAX_LEN);
            
            int n = recvfrom(sockfd, (char *)buffer, MAX_LEN - 1, 0, 
                             (struct sockaddr *)&cli_addr, &len);
            if (n > 0) {
                buffer[n] = '\0';
                printf("\r[Bạn bè (%s:%d)]: %s", inet_ntoa(cli_addr.sin_addr), ntohs(cli_addr.sin_port), buffer);
            }
        }

        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            memset(buffer, 0, MAX_LEN);
            if (fgets(buffer, MAX_LEN, stdin) != NULL) {
                // Gửi dữ liệu vừa nhập đến IP và Port đích
                sendto(sockfd, (const char *)buffer, strlen(buffer), 0, 
                       (const struct sockaddr *)&dest_addr, sizeof(dest_addr));
            }
        }
    }

    close(sockfd);
    return 0;
}
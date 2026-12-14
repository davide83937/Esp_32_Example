#ifndef CLIENT_H
#define CLIENT_H

#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>


static const char *TAG1 = "CLIENT_APP";

class socklass{
  public:
     int sock;
     struct sockaddr_in dest_addr;
  public: 
    socklass(int port, const char* ip_address){
     dest_addr.sin_family = AF_INET;
     dest_addr.sin_port = htons(port);
     dest_addr.sin_addr.s_addr = inet_addr(ip_address);
     sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
        if (sock < 0) {
            ESP_LOGE(TAG1, "Impossibile creare il socket UDP, errno: %d", errno);
        } else {
            ESP_LOGI(TAG1, "Socket UDP creato con successo (fd: %d)", sock);
        }
  }

    template <typename T>
    void send_data(const T& data){
        ssize_t err = sendto(sock, &data, sizeof(data), 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
        if(err<0){
            ESP_LOGE("UDP", "Errore invio dati, errno: %d", errno);
        }
    }

    void close_sock(){
        if (sock >= 0) {
            close(sock);
        }
    }
    
    ~socklass(){
        if (sock >= 0) {
            close(sock);
        }
    }
     
};

#endif
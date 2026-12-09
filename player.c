/******************************************************************************
 * File: player.c
 * Author: Jacob Newberry
 * Description: This program is for the player of the poker game. It connects
 * to the server/dealer and allows the player view their cards, raise, fold,
 * and check. players are also able to view the pot and the current bet.
 * Date: 12/8/2026
 *****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 1234

int sock;

int client_init();

int main() 
{
    int n;
    char input[MAX], output[MAX];
    client_init();
    strcpy(input, "Hello from player!\n");
    
    n = write(sock, input, MAX); //later add error check

    //wait for confirmation message from server
    n = read(sock, output, MAX); //later add error check

    printf("%s\n", output);

    //wait for server to send message that all players have connected
    n = read(sock, output, MAX); //later add error check

    printf("%s\n", output);

}

int client_init()
{
    int r;
    struct sockaddr_in server_addr;
    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0)
    {
    printf("socket call failed\n");
    }

    server_addr.sin_family = AF_INET;
    inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);

    server_addr.sin_port = htons(SERVER_PORT);

    r = connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (r<0)
    {
    printf("connect failed\n");
    }

    return 0;
}
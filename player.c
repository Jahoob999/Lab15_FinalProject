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

void get_message(char *message);

void error_check(int n)
{
    if (n <= 0)
    {
        printf("Connection failed, exiting\n");
        exit(1);
    }
}

int main() 
{
    int n;
    char input[MAX], output[MAX];
    client_init();

    //wait for confirmation message from server
    n = read(sock, output, MAX); 
    error_check(n);

    printf("%s\n", output);

    //wait for server to send message that all players have connected
    n = read(sock, output, MAX);
    error_check(n);

    printf("%s\n", output);

    while(1)
    {
        //This line will always be message saying either your turn or round over
        get_message(output);
        
        
        error_check(n);
        if(strncmp(output, "Hand over", 9) == 0)
        {
            //notify player who won and how much they won and ask to continue
            printf("%s", output);

            memset(input, 0, MAX);
            fgets(input, MAX, stdin);
            if(strcmp(input, "quit\n") == 0)
            {
                printf("Quitting game\n");
                n = write(sock, input, MAX);
                error_check(n);
                return 0;
            }
            else
            {
                n = write(sock, input, MAX);
                error_check(n);
            }

        }
        else
        {
            printf("%s\n", output);

            memset(output, 0, MAX);
            //line showing the players hand and the board
            get_message(output);
            printf("%s\n", output);

            memset(output, 0, MAX);
            //line prompting the player to enter their action
            get_message(output);
            printf("%s", output);

            //send the players action to the server
            memset(input, 0, MAX);
            fgets(input, MAX, stdin);
            n = write(sock, input, MAX); 
            error_check(n);

            //check if action is valid or invalid
            while(1)
            {
                memset(output, 0, MAX);
                get_message(output);
                if(strncmp(output, "Invalid", 7) == 0)
                {
                    printf("%s\n", output);
                    printf("Enter your action (fold, check, raise, call): ");
                    memset(input, 0, MAX);
                    fgets(input, MAX, stdin);
                    n = write(sock, input, MAX);
                    error_check(n);
                }
                else
                {
                    printf("%s\n", output);
                    break;
                }
            }
        }
    }

}

//initializes the client and connects to the server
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

//this function was added because I was having an issue where about
//10% of the time running the program the player would get out of sync with
//the dealer and would not be able to read correct message from the dealer
//before it was supposed to input from the player.
//This fixes that issue by making sure the player reads the entire message.
//The most important part of this function is that it makes sure that there
//is no leftover data in the buffer that could cause the player to get out
//of sync with the dealer. Both the player and the dealer send and read
//messages of size MAX, which is set to the same 256 bytes in both programs.
void get_message(char *message)
{
    int received = 0;

    while (received < MAX)
    {
        int n = read(sock, message + received, MAX - received);
        error_check(n);
        received += n;
    }
}
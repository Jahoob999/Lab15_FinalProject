/******************************************************************************
 * File: dealer.c
 * Author: Jacob Newberry
 * Description: This program is for the dealer of the poker game. Before the
 * game starts, 2-5 players can connect to the dealer. The dealer will then
 * shuffle the deck and deal 2 cards to each player and deal 5 community cards.
 * The dealer will also prompt a user to raise, fold, or check. The dealer
 * will track the pot and current bet. The dealer will also determine the 
 * winner of a hand and update the players' chip count. The dealer will also
 * give players the option to quit between hands.
 * Date: 12/8/2026
 *****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>

#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 1234
#define NUM_PLAYERS 3


int mysock;

//card values can be 2-14, where 11=J, 12=Q, 13=K, 14=A
//suits can be H, D, C, S for hearts, diamonds, clubs, spades
typedef struct card {
    char suit;
    int value;
} card;

//player struct to hold player information
typedef struct player {
    struct sockaddr_in addr;
    int sock;
    int chips;
    card hand[2];
    int has_folded;
} player;

int server_init();

void print_to_players(player *players, char *message);

void card_to_string(card c, char *str);

void create_deck(card *deck, int size);

void shuffle_deck(card *deck, int size);

int main() 
{    
    srand(time(NULL));
    char line[MAX];
    // allows for a max of 5 players to connect to the dealer
    player players[NUM_PLAYERS];
    card deck[52];
    card board[5];
    create_deck(deck, 52);
    //keeps track of current position in the deck when dealing cards
    int position = 0;
    server_init();
    
    for (int i = 0; i < NUM_PLAYERS; i++) {
        socklen_t len = sizeof(struct sockaddr_in);
        players[i].sock = accept(mysock, (struct sockaddr*)&players[i].addr, &len);
        if (players[i].sock < 0) {
            printf("accept failed\n");
            exit(1);
        }
        if (i < NUM_PLAYERS - 1) 
        {
            sprintf(line, "Welcome to poker! You are player %d, waiting for other players to connect...\n", i + 1);
        }
        else 
        {
            sprintf(line, "Welcome to poker! You are player %d, game starting soon...\n", i + 1);
        }
        sendto(players[i].sock, line, MAX, 0, (struct sockaddr*)&players[i].addr, len);
    }
    strcpy(line, "All players have connected. The game will start now.\n");
    sleep(1);
    print_to_players(players, line);

    while(1) 
    {
        shuffle_deck(deck, 52);
        position = 0;
        for (int i = 0; i < NUM_PLAYERS; i++) {
            players[i].hand[0] = deck[i];
            players[i].hand[1] = deck[i + NUM_PLAYERS];
        }
        position = NUM_PLAYERS * 2;
        for (int i = 0; i < 5; i++) {
            board[i] = deck[position];
            position++;
        }


    }
}

int server_init()
{
    int r;
    struct sockaddr_in server_addr;
    mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (mysock < 0)
    {
    printf("socket call failed\n");
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (r<0)
    {
    printf("bind failed\n");
    }

    listen(mysock, 5); 

    return 0;
}

void print_to_players(player *players, char *message)
{
    for (int i = 0; i < NUM_PLAYERS; i++) {
        sendto(players[i].sock, message, MAX, 0, (struct sockaddr*)&players[i].addr, sizeof(struct sockaddr_in));
    }
}

void card_to_string(card c, char *str)
{
    char *suit_str;
    switch (c.suit) {
        case 'H':
            suit_str = "Hearts";
            break;
        case 'D':
            suit_str = "Diamonds";
            break;
        case 'C':
            suit_str = "Clubs";
            break;
        case 'S':
            suit_str = "Spades";
            break;
        default:
            suit_str = "Unknown";
    }

    if (c.value < 2 || c.value > 14) {
        strcpy(str, "Invalid card");
        return;
    }
    else if (c.value == 11) {
        sprintf(str, "J of %s", suit_str);
    } else if (c.value == 12) {
        sprintf(str, "Q of %s", suit_str);
    } else if (c.value == 13) {
        sprintf(str, "K of %s", suit_str);
    } else if (c.value == 14) {
        sprintf(str, "A of %s", suit_str);
    } else {
        sprintf(str, "%d of %s", c.value, suit_str);
    }
}

void create_deck(card *deck, int size)
{
    char suits[] = {'H', 'D', 'C', 'S'};
    int index = 0;
    for (int i = 0; i < 4; i++) {
        for (int j = 2; j <= 14; j++) {
            deck[index].suit = suits[i];
            deck[index].value = j;
            index++;
        }
    }
}

void shuffle_deck(card *deck, int size)
{
    srand(time(NULL));
    for(int i = size - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        card temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
}
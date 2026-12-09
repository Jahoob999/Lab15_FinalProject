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
    int current_bet;
    int hand_weight;
} player;

int server_init();

void print_to_players(player *players, char *message);

void play_round(player *players, card *board, int board_showing, int firstplayer, int *current_bet);

void card_to_string(card c, char *str);

void show_hand_and_board(card *hand, card *board, int cards_showing, char *str);

void create_deck(card *deck);

void shuffle_deck(card *deck, int size);

int hand_weight(card *hand, card *board);

int main() 
{    
    srand(time(NULL));
    char line[MAX];
    player players[NUM_PLAYERS];
    //keeps track of current position in the deck when dealing cards
    int position = 0;
    int current_bet = 0;
    int round_over = 0;
    int first_player = 0;
    char token1[MAX] = "";
    char token2[MAX] = "";
    card deck[52];
    card board[5];
    create_deck(deck);
    server_init();
    
    for (int i = 0; i < NUM_PLAYERS; i++) {
        players[i].chips = 1000;
        players[i].has_folded = 0;
        players[i].current_bet = 0;
        socklen_t len = sizeof(struct sockaddr_in);
        players[i].sock = accept(mysock, (struct sockaddr*)&players[i].addr, &len);
        if (players[i].sock < 0) {
            printf("accept failed\n");
            exit(1);
        }
        if (i < NUM_PLAYERS - 1) 
        {
            memset(line, 0, MAX);
            sprintf(line, "Welcome to poker! You are player %d, waiting for other players to connect...\n", i + 1);
        }
        else 
        {
            memset(line, 0, MAX);
            sprintf(line, "Welcome to poker! You are player %d, game starting soon...\n", i + 1);
        }
        sendto(players[i].sock, line, MAX, 0, (struct sockaddr*)&players[i].addr, len);
    }
    strcpy(line, "All players have connected. The game will start now.\n");
    print_to_players(players, line);

    while(1) 
    {
        shuffle_deck(deck, 52);
        position = 0;
        //minimum bet is 10 chips
        current_bet = 10;
        for (int i = 0; i < NUM_PLAYERS; i++) {
            players[i].hand[0] = deck[i];
            players[i].hand[1] = deck[i + NUM_PLAYERS];
            players[i].has_folded = 0;
            players[i].current_bet = 0;
            players[i].hand_weight = -1;
        }
        position = NUM_PLAYERS * 2;
        for (int i = 0; i < 5; i++) {
            board[i] = deck[position];
            position++;
        }


        play_round(players, board, 0, first_player, &current_bet);

        play_round(players, board, 3, first_player, &current_bet);

        play_round(players, board, 4, first_player, &current_bet);

        play_round(players, board, 5, first_player, &current_bet);

        for (int i = 0; i < NUM_PLAYERS; i++) {
            if (!players[i].has_folded) {
                players[i].hand_weight = hand_weight(players[i].hand, board);
            }
        }

        player *winner = NULL;
        for (int i = 0; i < NUM_PLAYERS; i++) {
            if (!players[i].has_folded) {
                if (winner == NULL) 
                {
                    winner = &players[i];
                }
                else if (players[i].hand_weight > winner->hand_weight) 
                {
                    winner = &players[i];
                }
                else if (players[i].hand_weight == winner->hand_weight) 
                {
                    // Handle tie situation
                }
            }
        }

        first_player = (first_player + 1) % NUM_PLAYERS;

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

void play_round(player *players, card *board, int board_showing, int first_player, int *current_bet)
{
    int round_over = 0;
    char line[MAX];
    char *token1, *token2;
    do
        {
            for(int i = 0; i < NUM_PLAYERS; i++)
            {
                int player = (first_player + i) % NUM_PLAYERS;
                if(players[player].has_folded)
                {
                    continue;
                }

                sprintf(line, "Your turn. Current bet is %d, You have %d chips and your current bet is %d.\n", 
                    *current_bet, players[player].chips, players[player].current_bet);
                sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));

                //send the players hand and the board
                show_hand_and_board(players[player].hand, board, board_showing, line);
                sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                
                //prompt the player to enter their action
                sprintf(line, "Enter your action (fold, check, raise, call): ");
                sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));

                int valid_action = 0;
                while(!valid_action)
                {
                    printf("Waiting for player %d action...\n", player + 1);
                    memset(line, 0, MAX);
                    recvfrom(players[player].sock, line, MAX, 0, NULL, NULL);
                    token1 = strtok(line, " ");
                    token2 = strtok(NULL, " ");

                    if (strncmp(token1, "fold", 4) == 0)
                    {
                        valid_action = 1;
                        //client does nothing with this message it is just to fill the read used for invalid actions
                        strcpy(line, "valid action.\n");
                        sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        players[player].has_folded = 1;
                        printf("Player %d has folded.\n", player + 1);
                    }
                    else if (strncmp(token1, "raise", 5) == 0)
                    {
                        int raise_amount =atoi(token2);
                        if (raise_amount > players[player].chips)
                        {
                            strcpy(line, "Invalid raise amount. You do not have enough chips.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        if ((raise_amount + players[player].current_bet) < *current_bet)
                        {
                            strcpy(line, "Invalid raise amount. You must raise at least the current bet.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        else
                        {
                            players[player].chips -= raise_amount;
                            players[player].current_bet += raise_amount;
                            *current_bet = players[player].current_bet;
                            //client does nothing with this message it is just to fill the read used for invalid actions
                            strcpy(line, "valid action.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                            valid_action = 1;
                            printf("Player %d has raised to %d.\n", player + 1, *current_bet);
                        }
                    }
                    else if (strncmp(token1, "call", 4) == 0)
                    {
                        players[player].chips -= (*current_bet - players[player].current_bet);
                        players[player].current_bet = *current_bet;
                        valid_action = 1;
                        //client does nothing with this message it is just to fill the read used for invalid actions
                        strcpy(line, "valid action.\n");
                        sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        printf("Player %d has called.\n", player + 1);
                    }
                    else if (strncmp(token1, "check", 5) == 0)
                    {   
                        if (players[player].current_bet < *current_bet)
                        {
                            strcpy(line, "Invalid action. You must call or raise.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        else
                        {
                            //client does nothing with this message it is just to fill the read used for invalid actions
                            strcpy(line, "valid action.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                            printf("Player %d has checked.\n", player + 1);
                            valid_action = 1;
                        }
                    }
                    else
                    {
                        strcpy(line, "Invalid action. Please enter fold, check, raise, or call.\n");
                        sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                    }
                }
            }
            round_over = 1;
            for(int i = 0; i < NUM_PLAYERS; i++) 
            {
                if(!players[i].has_folded && players[i].current_bet != *current_bet) 
                {
                    round_over = 0;
                    break;
                }
            }
        } while(!round_over);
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

//cards showing will either be 0, 3, 4, or 5 depending on the round
void show_hand_and_board(card *hand, card *board, int cards_showing, char *str)
{
    char card1[20], card2[20];
    char board_str[100] = ""; 
    char hand_str[100] = "";
    card_to_string(hand[0], card1);
    card_to_string(hand[1], card2);
    sprintf(hand_str, "Your hand: %s, %s", card1, card2);

    for (int i = 0; i < cards_showing; i++) {
        card_to_string(board[i], card1);
        strcat(board_str, card1);
        if (i < cards_showing - 1) {
            strcat(board_str, ", ");
        }
    }
    sprintf(str, "%s\nBoard: %s", hand_str, board_str);
}

//creates standard 52 card deck
void create_deck(card *deck)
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

int hand_weight(card *hand, card *board)
{
    return 0;
}
/******************************************************************************
 * File: dealer.c
 * Author: Jacob Newberry
 * Description: This program is for the dealer of the poker game. Before the
 *  game starts, 2-5 players can connect to the dealer. The dealer will then
 *  shuffle the deck and deal 2 cards to each player and deal 5 community cards.
 *  The dealer will also prompt a user to raise, fold, or check. The dealer
 *  will track the pot and current bet. The dealer will also determine the 
 *  winner of a hand and update the players' chip count. The dealer will also
 *  give players the option to quit between hands.
 *  Date: 12/8/2026
 * Compile: Using make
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

//number of players in the game 2-10 for best experience but
//aslong as there are atleast 2 players and the cards needed for each player
//and the board are less than 52 the game will work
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
    int player_num;
    int chips;
    card hand[2];
    int has_folded;
    int current_bet;
    int hand_weight;
} player;

int server_init();

void print_to_players(player *players, char *message);

void play_round(player *players, card *board, int board_showing, int firstplayer, int *current_bet, int *pot);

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
    int pot = 0;
    int current_bet = 0;
    int first_player = 0;
    int n;
    card deck[52];
    card board[5];
    create_deck(deck);
    server_init();
    
    for (int i = 0; i < NUM_PLAYERS; i++) {
        players[i].player_num = i+1;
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
        printf("Starting new hand...\n");

        //round init shuffles the decks and deals cards
        //resets the needed variables for a new hand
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


        //play 4 rounds of betting, with the board showing 0, 3, 4, and 5 cards
        play_round(players, board, 0, first_player, &current_bet, &pot);

        play_round(players, board, 3, first_player, &current_bet, &pot);

        play_round(players, board, 4, first_player, &current_bet, &pot);

        play_round(players, board, 5, first_player, &current_bet, &pot);


        //calculate the hand weight for each player that has not folded
        for (int i = 0; i < NUM_PLAYERS; i++) {
            if (!players[i].has_folded) {
                players[i].hand_weight = hand_weight(players[i].hand, board);
            }
        }

        player *winner = NULL;
        //to decide winner the highest hand weight wins
        //if there is a tie, the player with the highest card in their hand wins
        //this doesn't exactly match texas hold'em but will provide an accurate tie breaker
        //majority of the time.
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
                    int player1_highest = players[i].hand[0].value;
                    int player2_highest = winner->hand[0].value;
                    if (players[i].hand[1].value > player1_highest)
                    {
                        player1_highest = players[i].hand[1].value;
                    }
                    if (winner->hand[1].value > player2_highest)
                    {
                        player2_highest = winner->hand[1].value;
                    }
                    if (player1_highest > player2_highest)
                    {
                        winner = &players[i];
                    }
                }
            }
        }

        //Ask player if they want to quit or continue
        //If one player quits, the game will end and all players will be notified
        //responses are processed in player order, but players responding in any order
        //will not cause any errors
        sprintf(line, "Hand over. Player %d wins the hand! they gain %d chips.\nContinue? (type 'quit' to exit or enter anything else to continue): ",
             winner->player_num, pot);
        print_to_players(players, line);
        winner->chips += pot;


        for(int i = 0; i < NUM_PLAYERS; i++) 
        {
            memset(line, 0, MAX);
            n = recvfrom(players[i].sock, line, MAX, 0, NULL, NULL);
            if (n < 0)
            {
                printf("connection failed, exiting\n");
                exit(1);
            }
        
            printf("Player %d response: %s\n", players[i].player_num, line);
            if (strncmp(line, "quit", 4) == 0) 
            {
                sprintf(line, "Player %d has quit the game. Exiting...\n", players[i].player_num);
                print_to_players(players, line);
                exit(0);
            }
        }

        //loop calculates after each round which player has the most chips
        //if no player has run out of chips this is not used
        player *over_all_winner = NULL;
        for (int i = 0; i < NUM_PLAYERS; i++)
        {
            if (over_all_winner == NULL)
            {
                over_all_winner = &players[i];
            }
            else if (players[i].chips > over_all_winner->chips)
            {
                over_all_winner = &players[i];
            }
        }

        //loop checks if any player has run out of chips, if so ends the
        //game and notifies all players who lost and whowon and
        //how much they won
        for (int i = 0; i < NUM_PLAYERS; i++) 
        {
            if(players[i].chips <= 0) 
            {
                printf("player with no chips\n");
                sprintf(line, "Game over: Player %d has run out of chips.\nThe winner is Player %d with %d chips.", 
                    players[i].player_num, over_all_winner->player_num, over_all_winner->chips);
                print_to_players(players, line);
                exit(0);
                
            }
        }

        //cycles between 0, 1, 2
        first_player = (first_player + 1) % NUM_PLAYERS;

    }
}

//initializes the server to accept connections from players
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

//sends a message to all players
void print_to_players(player *players, char *message)
{
    for (int i = 0; i < NUM_PLAYERS; i++) {
        sendto(players[i].sock, message, MAX, 0, (struct sockaddr*)&players[i].addr, sizeof(struct sockaddr_in));
    }
}

//plays 1 round in a hand of poker. A round ends when all players have either folded or their bet matches
//the current bet.
void play_round(player *players, card *board, int board_showing, int first_player, int *current_bet, int *pot)
{
    int round_over = 0;
    char line[MAX];
    char *token1, *token2;
    do
        {
            //for each player
            for(int i = 0; i < NUM_PLAYERS; i++)
            {
                //change the order of players so depending on the hand the player to
                //go first will be different.
                int player = (first_player + i) % NUM_PLAYERS;

                //only prompt players who have not folded
                if(players[player].has_folded)
                {
                    continue;
                }

                //notify the player that it is their turn and show
                //current bet, their chips, and their current bet
                sprintf(line, "\nYour turn. Current bet is %d, You have %d chips and your current bet is %d.\n", 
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

                    if (strncmp(token1, "fold", 4) == 0) //player folds
                    {
                        valid_action = 1;
                        //client does nothing with this message it is just to fill the read used for invalid actions
                        strcpy(line, "Folding.\n");
                        sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        players[player].has_folded = 1;
                        printf("Player %d has folded.\n", player + 1);
                    }
                    else if (strncmp(token1, "raise", 5) == 0)
                    {
                        token2[strlen(token2) - 1] = '\0';
                        char *endptr;
                        int raise_amount = (int)strtol(token2, &endptr, 10);
                        if (endptr == token2 || *endptr != '\0') //player raises with invalid number
                        {
                            strcpy(line, "Invalid raise amount. Please enter a valid number.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        //player raised more chips than they have
                        else if (raise_amount > players[player].chips) //player raised more chips than they have
                        {
                            strcpy(line, "Invalid raise amount. You do not have enough chips.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        //player raised less than the current bet
                        else if ((raise_amount + players[player].current_bet) < *current_bet)
                        {
                            strcpy(line, "Invalid raise amount. You must raise at least the current bet.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        else //player raises correctly
                        {
                            players[player].chips -= raise_amount;
                            *pot += raise_amount;
                            players[player].current_bet += raise_amount;
                            *current_bet = players[player].current_bet;
                            //client does nothing with this message it is just to fill the read used for invalid actions
                            sprintf(line, "You have raised %d.\n", raise_amount);
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                            valid_action = 1;
                            printf("Player %d has raised to %d.\n", player + 1, *current_bet);
                        }
                    }
                    else if (strncmp(token1, "call", 4) == 0)
                    {
                        //player calls to go all in
                        if(*current_bet - players[player].current_bet > players[player].chips) 
                        {
                            strcpy(line, "Not enough chips to call. Going all in.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                            *pot += players[player].chips;
                            players[player].current_bet += players[player].chips;
                            players[player].chips = 0;
                            printf("Player %d has called.\n", player + 1);
                            valid_action = 1;
                        }
                        else //player calls regularly
                        {
                            players[player].chips -= (*current_bet - players[player].current_bet);
                            *pot += (*current_bet - players[player].current_bet);
                            players[player].current_bet = *current_bet;
                            valid_action = 1;
                            //client does nothing with this message it is just to fill the read used for invalid actions
                            sprintf(line, "Calling bet of %d.\n", *current_bet);
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                            printf("Player %d has called.\n", player + 1);
                        }
                    }
                    else if (strncmp(token1, "check", 5) == 0)
                    {   
                        //player can only check if their current bet is equal to the current bet
                        //or if they have no chips left and are all in
                        if(players[player].chips == 0) //all in check
                        {
                            strcpy(line, "You are all in, checking through.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                            printf("Player %d has checked.\n", player + 1);
                            valid_action = 1;
                        }
                        else if (players[player].current_bet < *current_bet) //invalid check
                        {
                            strcpy(line, "Invalid action. You must call or raise.\n");
                            sendto(players[player].sock, line, MAX, 0, (struct sockaddr*)&players[player].addr, sizeof(struct sockaddr_in));
                        }
                        else //regular check
                        {
                            //client does nothing with this message it is just to fill the read used for invalid actions
                            strcpy(line, "Checking.\n");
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
            //round only ends when every player has either folded
            //or their current bet matches the current bet
            //or a player has no chips left and is all in
            for(int i = 0; i < NUM_PLAYERS; i++) 
            {
                if(!players[i].has_folded && players[i].current_bet != *current_bet && players[i].chips > 0) 
                {
                    round_over = 0;
                    break;
                }
            }
        } while(!round_over);
}

//takes card struct and converts it into a readable string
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

//shuffles the deck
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

//this function assigns a weight to the players hand based on the best 5 card 
//combination of their hand and the board.
// 0 - high card
// 1 - pair
// 2 - two pair
// 3 - three of a kind
// 4 - straight
// 5 - flush
// 6 - full house
// 7 - four of a kind
// 8 - straight flush
// 9 - royal flush
int hand_weight(card *hand, card *board)
{
    int value_count[15] = {0}; //index 1 - 14 for card values an A will add to index 1 and 14
    int suit_count[4] = {0}; //index 0 - 3 for suits 0-H, 1-D, 2-C, 3-S
    int four_of_a_kind = 0;
    int three_of_a_kind = 0;
    int pairs = 0;
    card all_cards[7];
    for (int i = 0; i < 2; i++) {
        all_cards[i] = hand[i];
    }
    for (int i = 0; i < 5; i++) {
        all_cards[i + 2] = board[i];
    }
    
    for (int i = 0; i < 7; i++)
    {
        value_count[all_cards[i].value]++;
        if (all_cards[i].value == 14) 
        {
            value_count[1]++;
        }
        if (all_cards[i].suit == 'H') 
        {
            suit_count[0]++;
        } 
        else if (all_cards[i].suit == 'D') 
        {
            suit_count[1]++;
        } 
        else if (all_cards[i].suit == 'C') 
        {
            suit_count[2]++;
        } 
        else if (all_cards[i].suit == 'S') 
        {
            suit_count[3]++;
        }
    }

    for (int i = 1; i < 15; i++) {
        if (value_count[i] == 4) {
            four_of_a_kind++;
        } else if (value_count[i] == 3) {
            three_of_a_kind++;
        } else if (value_count[i] == 2) {
            pairs++;
        }
    }

    if(four_of_a_kind > 0)
    {
        return 7; //four of a kind
    }
    else if(three_of_a_kind > 0 && pairs > 0)
    {
        return 6; //full house
    }
    else if(three_of_a_kind > 0)
    {
        return 3; //three of a kind
    }
    else if(pairs >= 2)
    {
        return 2; //two pair
    }
    else if(pairs == 1)
    {
        return 1; //pair
    }
    else
    {
        return 0; //high card
    }

    if(suit_count[0] >= 5 || suit_count[1] >= 5 || suit_count[2] >= 5 || suit_count[3] >= 5)
    {
        //check for straight flush or royal flush
        int consecutive = 0;
        for (int i = 1; i < 15; i++) {
            if (value_count[i] > 0) {
                consecutive++;
                if (consecutive == 5) {
                    if (i == 14) {
                        return 9; //royal flush
                    } else {
                        return 8; //straight flush
                    }
                }
            } else {
                consecutive = 0;
            }
        }
        return 5; //flush
    }

    int consecutive = 0;
        for (int i = 1; i < 15; i++) {
            if (value_count[i] > 0) 
            {
                consecutive++;
                if (consecutive == 5) 
                {    
                    return 4; //straight  
                }
            } else 
            {
                consecutive = 0;
            }
        }
        
    return -1;
}
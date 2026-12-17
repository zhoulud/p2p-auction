#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include "message.h"
#include "auction.h"

// Constantes du protocole
#define MAX_PEERS 4
#define JOIN_REQ_CODE 3
#define JOIN_RESP_CODE 4
#define JOIN_SPREAD_CODE 5
#define RESPONSE_TIMEOUT 1  // secondes
#define LINK_MCAST_PORT 12222

// Variables externes (déclarées dans network.c)
extern int sock_link, sock_auction;
extern AuctionSystem system_state;
extern char self_id[37];
extern int personal_port;
extern uint8_t personal_ip[16];
extern int auction_port;
extern char personal_key[113];
extern uint8_t auction_ip[16];
extern volatile sig_atomic_t stop_threads;

// Fonctions de gestion du réseau
void init_network(void);
void init_auction_network(void);

// Fonctions de gestion des pairs
void send_join_request(void);
int receive_join_response(void);
void connect_and_send_code5(void);
uint16_t get_new_id(void);

// Threads
void* received_join_thread(void* arg);
void* tcp_server_thread(void* arg);

// Fonctions utilitaires
void print_system_state_peers(Peer *peers);

#endif // PROTOCOL_H
/*
 * AuctionP2P - Version simple sans sécurité
 * Max peers: 4, pas de disparition, pas de perte UDP, une seule vente simultanée
 * Protocole : rejoinsystème d'enchères par multidiffusion IPv6 et réponses unicast
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "message.h"
#include "auction.h"
#include "protocol.h"


int main(int argc, char *argv[]) {
if (argc < 6) {
        fprintf(stderr, "Usage: %s <self_id> <personal_port> <personal_ip> <auction_port> <auction_ip>\\n", argv[0]);
        return 1;
    }
    strncpy(self_id, argv[1], sizeof(self_id));
    int id_val = atoi(self_id);
    if (id_val <= 0 || id_val > 65535) {
        fprintf(stderr, "[ERREUR] L'ID doit être un entier positif strictement supérieur à 0.\n");
        exit(1);
    }
    personal_port = atoi(argv[2]);
    if (inet_pton(AF_INET6, argv[3], personal_ip) != 1) {
        perror("inet_pton personal_ip");
        exit(1);
    }
    memset(&personal_key, 0, sizeof(personal_key));
    //strncpy(personal_key, argv[1], sizeof(personal_key));
    //personal_key[sizeof(personal_key) - 1] = '\0';

    init_network();
    // phase d'adhésion
    int retries=0;
    stop_threads = 0;
    while (retries<3) {
        send_join_request();
        if (receive_join_response()) {
            connect_and_send_code5();
            Peer *self=&system_state.peers[system_state.num_peers++];
            strncpy(self->id,self_id,sizeof(self->id));
            self->addr.sin6_family=AF_INET6;
            self->addr.sin6_port=htons(personal_port);
            memcpy(&self->addr.sin6_addr, personal_ip, 16);
            memcpy(&self->key, personal_key, sizeof(self->key));
            break;
        }
        retries++;
        printf("[WARN] No response, retry %d/3\n", retries);
    }
    if (retries>=3) {
        // devenir leader
        system_state.num_peers=0;
        Peer *self=&system_state.peers[system_state.num_peers++];
        strncpy(self->id,self_id,sizeof(self->id));
        self->addr.sin6_family=AF_INET6;
        self->addr.sin6_port=htons(personal_port);
        memcpy(&self->key, personal_key, sizeof(self->key));
        memcpy(&self->addr.sin6_addr, personal_ip, 16);
        
        auction_port = atoi(argv[4]);
        if (inet_pton(AF_INET6, argv[5], auction_ip) != 1) {
            perror("inet_pton auction_ip");
            exit(1);
        }
    }
    init_auction_network();
    printf("[INFO] Joined %s on port %d\n", argv[5], auction_port);
    

    pthread_t thread;
    pthread_create(&thread, NULL, received_join_thread, NULL);
    pthread_t tcp_thread;
    pthread_create(&tcp_thread, NULL, tcp_server_thread, NULL);
    pthread_t auction_thread;
    pthread_create(&auction_thread, NULL, auction_listener, NULL);

    // let the auction begin!!
    interactive_auction();
    stop_threads = 1;
    pthread_join(thread, NULL);
    pthread_join(tcp_thread, NULL);
    pthread_join(auction_thread, NULL);
    printf("Merci d'avoir utilisé AuctionP2P!\n");
    return 0;
}

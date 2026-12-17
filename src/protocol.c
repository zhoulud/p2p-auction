#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/select.h>
#include <sys/time.h>
#include <net/if.h>
#include "protocol.h"

// Définition des variables globales
int sock_link, sock_auction;
AuctionSystem system_state;
char self_id[37];
int personal_port;
uint8_t personal_ip[16];
int auction_port;
char personal_key[113];
uint8_t auction_ip[16];
volatile sig_atomic_t stop_threads;

void print_system_state_peers(Peer *peers) {
    printf("=== Peers in system_state ===\n");
    for (int i = 0; i < MAX_PEERS; i++) {
        if (peers[i].id[0] == '\0') continue;
        char ip_str[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &peers[i].addr.sin6_addr, ip_str, sizeof(ip_str));
        printf("Peer %d: id=%s, ip=%s, port=%d, cle=%s\n",
               i,
               peers[i].id,
               ip_str,
               ntohs(peers[i].addr.sin6_port), 
               system_state.peers[i].key);
    }
    printf("=============================\n");
}

// Initialisation des sockets multicast
void init_network() {
    struct sockaddr_in6 addr;
    int reuse = 1;

    // Socket liaison
    sock_link = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock_link < 0) { 
        perror("socket link"); 
        exit(1); 
    }
    setsockopt(sock_link, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    
    memset(&addr, 0, sizeof(addr));
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(LINK_MCAST_PORT);
    
    if (bind(sock_link, (struct sockaddr *)&addr, sizeof(addr)) < 0) { 
        perror("bind link"); 
        exit(1); 
    }
    
    struct ipv6_mreq mreq_link;
    inet_pton(AF_INET6, "ff02::7", &mreq_link.ipv6mr_multiaddr);
    mreq_link.ipv6mr_interface = if_nametoindex("eth0");
    setsockopt(sock_link, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq_link, sizeof(mreq_link));
    
    int loop = 1;
    setsockopt(sock_link, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, sizeof(loop));
}

void init_auction_network() {
    int reuse = 1;
    sock_auction = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock_auction < 0) { 
        perror("socket auction"); 
        exit(1); 
    }
    setsockopt(sock_auction, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    
    struct sockaddr_in6 auction_addr;
    memset(&auction_addr, 0, sizeof(auction_addr));
    auction_addr.sin6_family = AF_INET6;
    auction_addr.sin6_addr = in6addr_any;
    auction_addr.sin6_port = htons(auction_port);

    if (bind(sock_auction, (struct sockaddr *)&auction_addr, sizeof(auction_addr)) < 0) { 
        perror("bind auction"); 
        exit(1); 
    }
    
    struct ipv6_mreq mreq_auc;
    memcpy(&mreq_auc.ipv6mr_multiaddr, auction_ip, 16);
    mreq_auc.ipv6mr_interface = if_nametoindex("eth0");
    setsockopt(sock_auction, IPPROTO_IPV6, IPV6_JOIN_GROUP, &mreq_auc, sizeof(mreq_auc));
    
    int loop = 1;
    setsockopt(sock_auction, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, sizeof(loop));
}

// Envoi d'une requête de jointure (code 3)
void send_join_request() {
    char buffer[1];
    struct message msg = {code: JOIN_REQ_CODE};
    struct2code3(&msg, buffer, sizeof(buffer));
    
    struct sockaddr_in6 dst = {0};
    dst.sin6_family = AF_INET6;
    inet_pton(AF_INET6, "ff02::7", &dst.sin6_addr);
    dst.sin6_port = htons(LINK_MCAST_PORT);
    
    sendto(sock_link, buffer, sizeof(buffer), 0, (struct sockaddr *)&dst, sizeof(dst));
    printf("[INFO] Join request sent\n");
}

// Réception de la réponse de jointure (code 4)
int receive_join_response() {
    fd_set rfds;
    struct timeval tv_start, tv_now, tv;
    gettimeofday(&tv_start, NULL);

    int got_response = 0;
    while (1) {
        gettimeofday(&tv_now, NULL);
        long elapsed = (tv_now.tv_sec - tv_start.tv_sec)*1000000L +
                       (tv_now.tv_usec - tv_start.tv_usec);
        long remaining = RESPONSE_TIMEOUT*1000000L - elapsed;
        if (remaining <= 0) break;
        
        tv.tv_sec = remaining/1000000L;
        tv.tv_usec = remaining%1000000L;

        FD_ZERO(&rfds);
        FD_SET(sock_link, &rfds);
        int ret = select(sock_link+1, &rfds, NULL, NULL, &tv);
        if (ret < 0) { 
            perror("select"); 
            break; 
        }
        if (ret == 0) break; // timeout

        if (FD_ISSET(sock_link, &rfds)) {
            char buf[21];
            struct sockaddr_in6 src;
            socklen_t len = sizeof(src);
            int n = recvfrom(sock_link, buf, sizeof(buf), 0, (struct sockaddr *)&src, &len);
            if (n <= 0) continue;
            if (n != 21) continue; 
            
            struct message msg = {0};
            decode_message(buf, sizeof(buf), &msg);
            if (msg.code == JOIN_RESP_CODE) {
                Peer *p = &system_state.peers[system_state.num_peers++];
                snprintf(p->id, sizeof(p->id), "%u", msg.id);
                p->addr = src;
                p->addr.sin6_port = htons(msg.port);
                memcpy(&p->addr.sin6_addr, msg.ip, 16);
                got_response = 1;
            }
        }
    }
    return got_response;
}

void* received_join_thread(void* arg) {   
    while (!stop_threads) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sock_link, &rfds);
        struct timeval tv;
        tv.tv_sec = 1; 
        tv.tv_usec = 0;
        
        int ret = select(sock_link+1, &rfds, NULL, NULL, &tv);
        if (ret < 0) { 
            perror("select"); 
            break; 
        }
        
        if (FD_ISSET(sock_link, &rfds)) {
            char buf[1];
            struct sockaddr_in6 src;
            socklen_t len = sizeof(src);
            int n = recvfrom(sock_link, buf, sizeof(buf), 0, (struct sockaddr *)&src, &len);
            
            if (n == 1 && buf[0] == JOIN_REQ_CODE) {
                if (system_state.num_peers < MAX_PEERS) {
                    char resp[21];
                    struct message msg = { 0 };
                    msg.code = JOIN_RESP_CODE;
                    msg.id = (uint16_t)atoi(self_id);
                    memcpy(msg.ip, personal_ip, sizeof(personal_ip));
                    msg.port = personal_port;
                    struct2code4(&msg, resp, sizeof(resp));
                    sendto(sock_link, resp, sizeof(resp), 0, (struct sockaddr *)&src, len);
                    system_state.num_peers++;
                } else {
                    printf("[WARN] Max peers reached, cannot accept new peer.\n");
                }
            }
        }
    }
    pthread_exit(NULL);
}

void connect_and_send_code5() {
    if (system_state.num_peers > 0) {
        Peer *q = &system_state.peers[0];
        int sock_tcp = socket(AF_INET6, SOCK_STREAM, 0);
        if (sock_tcp < 0) { 
            perror("socket TCP"); 
            return; 
        }
        
        if (connect(sock_tcp, (struct sockaddr *)&q->addr, sizeof(q->addr)) < 0) {
            perror("connect TCP");
            close(sock_tcp);
            return;
        }
        
        struct message msg = {0};
        msg.code = 5;
        msg.id = (uint16_t)atoi(self_id);
        memcpy(msg.ip, personal_ip, 16);
        msg.port = personal_port;
        memcpy(msg.cle, personal_key, sizeof(msg.cle));
        
        char buf[134];
        struct2code5(&msg, buf, sizeof(buf));
        send(sock_tcp, buf, sizeof(buf), 0);

        char resp[3];
        int n = recv(sock_tcp, resp, sizeof(resp), 0);
        if (n > 0) {
            struct message reply = {0};
            decode_message(resp, sizeof(resp), &reply);
            if (reply.code == 50) {
                printf("[INFO] Id confirmed: %s\n", self_id);
            } else if (reply.code == 51) {
                printf("[INFO] New peer ID: %u\n", reply.id);
                snprintf(self_id, sizeof(self_id), "%u", reply.id);
            }
        }
        
        char rec[23];
        n = recv(sock_tcp, rec, sizeof(rec), 0);
        if (n != 23) {
            perror("recv prefix");
            close(sock_tcp);
            return;
        }

        struct message rep = {0};
        code2struct7_prefix(rec, sizeof(rec), &rep);
        auction_port = rep.port;
        memcpy(auction_ip, rep.ip, sizeof(rep.ip));
        
        size_t expected = rep.nb * 133;
        char *all = malloc(expected);
        size_t total_received = 0;

        while (total_received < expected) {
            n = recv(sock_tcp, all + total_received, expected - total_received, 0);
            if (n <= 0) {
                perror("recv suffix");
                free(all);
                close(sock_tcp);
                return;
            }
            total_received += n;
        }
        
        for (int i = 0; i < rep.nb; i++) {
            int n = code2struct7_suffix(all + i * 133, expected - i * 133, &rep, i);
            if (n < 0) {
                perror("code2struct7_suffix");
                free(all);
                close(sock_tcp);
                return;
            }
            strncpy(system_state.peers[i].id, rep.pairs[i].id, sizeof(system_state.peers[i].id));
            memcpy(&system_state.peers[i].addr.sin6_addr, &rep.pairs[i].addr.sin6_addr, sizeof(struct in6_addr));
            system_state.peers[i].addr.sin6_port = rep.pairs[i].addr.sin6_port;
            memcpy(system_state.peers[i].key, rep.pairs[i].key, sizeof(rep.pairs[i].key));
        }
        
        free(all);
        close(sock_tcp);
    }
}

uint16_t get_new_id() {
    uint16_t new_id = 0;
    for (int i = 0; i < system_state.num_peers; i++) {
        uint16_t id_val = (uint16_t)atoi(system_state.peers[i].id);
        if (id_val > new_id) {
            new_id = id_val;
        }
    }
    return new_id + 1;
}

void* tcp_server_thread(void* arg) {
    int sock_tcp_server = socket(AF_INET6, SOCK_STREAM, 0);
    int reuse = 1;
    setsockopt(sock_tcp_server, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    if (sock_tcp_server < 0) { 
        perror("socket TCP server"); 
        pthread_exit(NULL); 
    }
    
    struct sockaddr_in6 addr = {0};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(personal_port);
    
    if (bind(sock_tcp_server, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind TCP server"); 
        close(sock_tcp_server); 
        pthread_exit(NULL);
    }
    
    listen(sock_tcp_server, MAX_PEERS);
    print_system_state_peers(system_state.peers);
    
    while (!stop_threads) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sock_tcp_server, &rfds);
        struct timeval tv = {1, 0};
        int ret = select(sock_tcp_server + 1, &rfds, NULL, NULL, &tv);
        if (ret < 0) { 
            perror("select tcp_server"); 
            break; 
        }
        if (ret == 0) continue;

        if (FD_ISSET(sock_tcp_server, &rfds)) {
            struct sockaddr_in6 cli_addr;
            socklen_t cli_len = sizeof(cli_addr);
            int sock_client = accept(sock_tcp_server, (struct sockaddr*)&cli_addr, &cli_len);
            if (sock_client < 0) { 
                perror("accept"); 
                continue; 
            }
            
            char buf[134];
            int n = recv(sock_client, buf, sizeof(buf), 0);
            if (n == 134) {
                struct message msg = {0};
                decode_message(buf, n, &msg);
                
                if (msg.code == JOIN_SPREAD_CODE) {
                    int id_taken = 0;
                    int found = 0;
                    
                    for (int i = 0; i < system_state.num_peers; i++) {
                        if ((uint16_t)atoi(system_state.peers[i].id) == msg.id &&
                            (system_state.peers[i].addr.sin6_port != htons(msg.port) ||
                            memcmp(&system_state.peers[i].addr.sin6_addr, &cli_addr.sin6_addr, sizeof(struct in6_addr)) != 0)) {
                            id_taken = 1;
                        }
                        if (system_state.peers[i].addr.sin6_port == htons(msg.port) &&
                            memcmp(&system_state.peers[i].addr.sin6_addr, &cli_addr.sin6_addr, sizeof(struct in6_addr)) == 0) {
                            found = 1;
                        }
                    }
                    
                    struct message reply = {0};
                    if (!id_taken) {
                        reply.code = 50;
                        reply.id = msg.id;
                        char buf_reply[1];
                        struct2code50(&reply, buf_reply, sizeof(buf));
                        send(sock_client, buf_reply, sizeof(buf_reply), 0);
                    } else {
                        reply.code = 51;
                        reply.id = get_new_id();

                        for (int i = 0; i < system_state.num_peers; i++) {
                            if (system_state.peers[i].addr.sin6_port == htons(msg.port) &&
                                memcmp(&system_state.peers[i].addr.sin6_addr, &cli_addr.sin6_addr, sizeof(struct in6_addr)) == 0) {
                                snprintf(system_state.peers[i].id, sizeof(system_state.peers[i].id), "%u", reply.id);
                                break;
                            }
                        }
                        char buf_reply[3];
                        struct2code51(&reply, buf_reply, sizeof(buf_reply));
                        send(sock_client, buf_reply, sizeof(buf_reply), 0);
                    }
                    
                    // Propager aux autres pairs
                    for (int i = 0; i < system_state.num_peers; i++) {
                        if (system_state.peers[i].addr.sin6_port == htons(personal_port) || 
                            system_state.peers[i].id[0] == '\0')
                            continue;

                        int sock_test = socket(AF_INET6, SOCK_STREAM, 0);
                        if (sock_test < 0) continue;
                        
                        if (connect(sock_test, (struct sockaddr*)&system_state.peers[i].addr, 
                                   sizeof(system_state.peers[i].addr)) < 0) {
                            close(sock_test);
                            continue;
                        }
                        
                        struct message resp = {0};
                        resp.code = 6;
                        resp.id = reply.id;
                        memcpy(resp.ip, &msg.ip, sizeof(msg.ip));
                        resp.port = msg.port;
                        memcpy(resp.cle, &msg.cle, sizeof(resp.cle));
                        
                        char buf_resp[134];
                        struct2code6(&resp, buf_resp, sizeof(buf_resp));
                        send(sock_test, buf_resp, sizeof(buf_resp), 0);
                        close(sock_test);
                    }
                    
                    // Envoyer code 7
                    struct message resp = {0};
                    resp.code = 7;
                    resp.id = (uint16_t)atoi(self_id);
                    memcpy(resp.ip, auction_ip, sizeof(resp.ip));
                    resp.port = auction_port;
                    for (int i = 0; i < MAX_PEERS; i++) {
                        resp.pairs[i] = system_state.peers[i];
                    }
                    resp.nb = system_state.num_peers - 1;
                    
                    char buf_code7[23 + resp.nb * 133];
                    struct2code7(&resp, buf_code7, sizeof(buf_code7));
                    send(sock_client, buf_code7, sizeof(buf_code7), 0);

                    if (!found && system_state.num_peers <= MAX_PEERS) {
                        int inserted = 0;
                        for (int i = 0; i < MAX_PEERS; i++) {
                            if (system_state.peers[i].id[0] == '\0') {
                                snprintf(system_state.peers[i].id, sizeof(system_state.peers[i].id), "%u", reply.id);
                                system_state.peers[i].addr = cli_addr;
                                system_state.peers[i].addr.sin6_port = htons(msg.port);
                                memcpy(system_state.peers[i].key, msg.cle, sizeof(system_state.peers[i].key));
                                inserted = 1;
                                print_system_state_peers(system_state.peers);
                                break;
                            }
                        }
                        if (!inserted) {
                            printf("[WARN] No empty slot for new peer!\n");
                        }
                    }
                }
                else if (msg.code == 6) {
                    for (int i = 0; i < MAX_PEERS; i++) {
                        if (system_state.peers[i].id[0] == '\0') {
                            snprintf(system_state.peers[i].id, sizeof(system_state.peers[i].id), "%u", msg.id);
                            system_state.peers[i].addr = cli_addr;
                            system_state.peers[i].addr.sin6_port = htons(msg.port);
                            memcpy(system_state.peers[i].key, msg.cle, sizeof(system_state.peers[i].key));
                            print_system_state_peers(system_state.peers);
                            break;
                        }
                    }
                }
            }
            close(sock_client);
        }
    }
    close(sock_tcp_server);
    pthread_exit(NULL);
}
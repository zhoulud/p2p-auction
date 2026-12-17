#include "auction.h"
#include "message.h"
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
#include <pthread.h>
#include <poll.h>

uint32_t vente_count = 0;
const int TIMEOUT_SEC = 120;  // délai sans offre pour clôture
Vente ventes[MAX_PEERS];

Vente* trouver_vente(uint32_t num_vente) {
    for (int i = 0; i < MAX_PEERS; i++) {
        if (ventes[i].id_vente == num_vente && ventes[i].etat == 1) {
            return &ventes[i];
        }
    }
    return NULL;
}

int already_selling()
{
    for (int i = 0; i < MAX_PEERS; i++)
    {
        if (ventes[i].etat == 1 && !strncmp(ventes[i].vendeur_id, self_id, 37))
        {
            return 1;
        }
    }
    return 0;
}

int get_void_indice() {
    for (int i = 0; i < MAX_PEERS; i++) {
        if (ventes[i].etat == 0) {
            return i;
        }
    }
    return -1;
}

void clean_system_state(int i)
{
    if (i < 0 || i >= MAX_PEERS) {
        printf("[ERROR] Index out of bounds in clean_system_state\n");
        return;
    }
    uint16_t id = (uint16_t)atoi(system_state.peers[i].id);
    system_state.peers[i].id[0] = '\0';
    system_state.peers[i].addr.sin6_family = AF_INET6; 
    system_state.peers[i].addr.sin6_port = 0;
    memset(&system_state.peers[i].addr.sin6_addr, 0, sizeof(system_state.peers[i].addr.sin6_addr));
    memset(system_state.peers[i].key, 0, sizeof(system_state.peers[i].key));
    system_state.num_peers--;
    printf("[INFO] Pair %u nettoyé du système\n", id);
}

void print_ventes() {
    printf("=== Ventes en cours ===\n");
    for (int i = 0; i < MAX_PEERS; i++) {
        if (ventes[i].etat) {
            printf(" i %d | Vente %u | Vendeur: %s | Prix initial: %u | Prix courant: %u | Acheteur: %s | Etat: %d\n",
                i,
                ventes[i].id_vente,
                ventes[i].vendeur_id,
                ventes[i].prix_initial,
                ventes[i].prix_courant,
                ventes[i].acheteur_id[0] ? ventes[i].acheteur_id : "(aucun)",
                ventes[i].etat);
        }
    }
    printf("=======================\n");
}
void reset_vente(int i) {
    ventes[i].id_vente = 0;
    ventes[i].vendeur_id[0] = '\0';
    ventes[i].prix_initial = 0;
    ventes[i].prix_courant = 0;
    ventes[i].acheteur_id[0] = '\0';
    ventes[i].etat = 0;
    ventes[i].last_bid_time = 0;
    ventes[i].code11_sent = 0;
    ventes[i].code11_time = 0;
}

// 1) Initialiser et démarrer la vente (code 8)
void demarrer_vente(uint32_t prix_initial) {
    if (already_selling()) {
        //print_ventes();
        printf("[WARN] Vous avez déjà une vente en cours\n");
        return;
    }
    int i;
    if ((i = get_void_indice()) < 0) {
        printf("[WARN] Pas de place pour une nouvelle vente (On a mal vidé/Impossible si on a bien codé)\n");
        return;
    }
    reset_vente(i);
    // Générer ID unique: pack ID<<16 | count+1
    vente_count++;
    uint32_t id_num = (uint32_t)atoi(self_id);
    // id vente = concaténation de id et vente_count+1
    ventes[i].id_vente = id_num *10 + vente_count;
    
    strncpy(ventes[i].vendeur_id, self_id, sizeof(ventes[i].vendeur_id)-1);
    ventes[i].prix_initial = prix_initial;
    ventes[i].prix_courant = prix_initial;
    ventes[i].etat = 1;
    ventes[i].acheteur_id[0] = '\0';
    ventes[i].last_bid_time = time(NULL);

    // Construire message code 8
    struct message msg = {0};
    msg.code = 8;
    msg.id   = htons((uint16_t)id_num);
    msg.numv = htonl(ventes[i].id_vente);
    msg.prix = htonl(prix_initial);

    char buf[11];
    int len = struct2code8(&msg, buf, sizeof(buf));
    struct sockaddr_in6 dst = {0};
    dst.sin6_family = AF_INET6;
    memcpy(&dst.sin6_addr, auction_ip, sizeof(auction_ip));
    dst.sin6_port = htons(auction_port);
    sendto(sock_auction, buf, len, 0, (struct sockaddr*)&dst, sizeof(dst));
    //print_ventes();
    printf("[INFO] Vente %u démarrée à %u\n", ventes[i].id_vente, prix_initial);
}

// 2) Proposer une enchère (code 9)
void encherir(uint32_t num_vente, uint32_t new_price) {
    struct message msg = {0};
    msg.code = 9;
    msg.id   = htons((uint16_t)atoi(self_id));
    msg.numv = htonl(num_vente);
    msg.prix = htonl(new_price);

    char buf[11];
    int len = struct2code9(&msg, buf, sizeof(buf));
    struct sockaddr_in6 dst = {0};
    dst.sin6_family = AF_INET6;
    memcpy(&dst.sin6_addr, auction_ip, sizeof(auction_ip));
    dst.sin6_port = htons(auction_port);
    sendto(sock_auction, buf, len, 0, (struct sockaddr*)&dst, sizeof(dst));

    printf("[INFO] Offre %u sur vente %u envoyée\n", new_price, num_vente);
}

void interactive_auction(){
    // Boucle interactive
    char line[128];
    while (fgets(line, sizeof(line), stdin)) {
        // Lancer une nouvelle vente, quel que soit le rôle
        if (strncmp(line, "start ", 6) == 0) {
            uint32_t prix = atoi(line + 6);
            // 1) Init et envoi code 8
            demarrer_vente(prix);
        }
        else if (strncmp(line, "bid ", 4) == 0) {
            uint32_t num_vente = 0, prix = 0;
            if (sscanf(line + 4, "%u %u", &num_vente, &prix) == 2) {
                encherir(num_vente, prix);
            } else {
                printf("[ERREUR] Usage : bid <numero vente> <prix>\n");
            }
        }
        else if (strncmp(line, "exit", 4) == 0) {
            struct message msg = {0};
            msg.code = 13;
            msg.id   = htons((uint16_t)atoi(self_id));
            char buf[3];
            struct2code13(&msg, buf, sizeof(buf));
            struct sockaddr_in6 dst = {0};
            dst.sin6_family = AF_INET6;
            memcpy(&dst.sin6_addr, auction_ip, sizeof(auction_ip));
            dst.sin6_port = htons(auction_port);
            sendto(sock_auction, buf, sizeof(buf), 0, (struct sockaddr*)&dst, sizeof(dst));
            // Nettoyer les ventes en cours
            printf("[INFO] Fin de la session d'enchères\n");
            printf("[INFO] Déconnexion et nettoyage des pairs...\n");
            for (int i = 0; i < MAX_PEERS; i++) {
                if (ventes[i].etat) {
                    printf("[INFO] Vente %u terminée par l'utilisateur\n", ventes[i].id_vente);
                    reset_vente(i);
                }
            }
            // Nettoyer les pairs dans system_state
            for (int i = 0; i < MAX_PEERS; i++) {
                if (strncmp(system_state.peers[i].id, self_id, 37) == 0) {
                    clean_system_state(i);
                }
            }
            close(sock_auction);
            printf("[INFO] Socket d'enchères fermé\n");

            break;
        }
        else if (strncmp(line, "print", 5) == 0) {
            print_ventes();
        }
        else {
            printf(
              "Commandes disponibles:\n"
              "  start <prix>   → démarrer ET superviser une vente\n"
              "  bid <numero vente> <prix>     → proposer une enchère\n"
              "  print          → afficher les ventes en cours\n"
              "  exit           → quitter\n"
            );
        }
    }
}



void *auction_listener(void *arg) {
    (void)arg;
    char buf[SIZEMSG_MAX];
    struct sockaddr_in6 src;
    socklen_t slen = sizeof(src);
    Vente *vente = NULL;

    // Timers pour chaque vente
    const int TIMEOUT11 = 20;  // délai avant code 11
    const int TIMEOUT12 = 20;  // délai après code 11 avant code 12

    struct pollfd pfd = {.fd=sock_auction, .events=POLLIN};
    while (!stop_threads) {
        int timeout_ms = 1000;  // vérifier les timeout toutes les secondes
        int ret = poll(&pfd, 1, timeout_ms);
        if (ret < 0) { perror("poll"); continue; }
        if (pfd.revents & POLLIN) {
            int n = recvfrom(sock_auction, buf, sizeof(buf), 0,
                             (struct sockaddr*)&src, &slen);
            if (n <= 0) continue;

            struct message m;
            uint8_t code = (uint8_t)buf[0];
            // 1) Démarrage de vente (code 8)
            if (code == 8 && code2struct8(buf, n, &m) > 0) {
                int i = get_void_indice();
                if (i < 0) {
                    continue;
                }
                uint32_t id_vente = ntohl(m.numv);
                if ((vente = trouver_vente(id_vente)) != NULL) {
                    if (strncmp(vente->vendeur_id, self_id, 37) == 0) {
                        continue;
                    }
                    printf("[WARN] Vente %u déjà existante (Pas censé arrivé)\n", id_vente);
                    continue;
                }

                if (strncmp(ventes[i].vendeur_id, self_id, 37) == 0) continue;
                ventes[i].id_vente = id_vente;
                ventes[i].prix_initial = ntohl(m.prix);
                ventes[i].prix_courant = ventes[i].prix_initial;
                snprintf(ventes[i].vendeur_id, sizeof(ventes[i].vendeur_id),
                         "%u", ntohs(m.id));
                ventes[i].etat = 1;
                ventes[i].acheteur_id[0] = '\0';
                ventes[i].last_bid_time = time(NULL);
                ventes[i].code11_sent = 0;
                ventes[i].code11_time = 0;
                printf("[INFO] Vente %u démarrée par %s à %u\n",
                    ventes[i].id_vente,
                    ventes[i].vendeur_id,
                    ventes[i].prix_initial);
                //print_ventes();
            }
            // 2) Proposition d'enchère (code 9)
            else if (code == 9 && code2struct9(buf, n, &m) > 0) {
                uint32_t numv = ntohl(m.numv);
                if ((vente = trouver_vente(numv)) == NULL) continue;
                if (atoi(self_id) != atoi(vente->vendeur_id)) continue;
                uint32_t prix = ntohl(m.prix);
                uint16_t bidder = ntohs(m.id);
                printf("[INFO] Proposition reçue : %u par %u\n", prix, bidder);
                if (bidder == (uint16_t )atoi(self_id) || prix <= vente->prix_courant) {
                    if (bidder == (uint16_t)atoi(self_id)) {
                        printf("[WARN] Vous ne pouvez pas enchérir sur votre propre vente\n");
                    }
                    // Code 15 à implémenter
                    struct message msg = {0};
                    msg.code = 15;
                    msg.id   = htons(bidder);
                    msg.numv = htonl(numv);
                    msg.prix = htonl(prix);
                    char out[11];
                    struct2code15(&msg, out, sizeof(out));
                    struct sockaddr_in6 dst = {0};
                    dst.sin6_family = AF_INET6;
                    memcpy(&dst.sin6_addr, auction_ip, sizeof(auction_ip));
                    dst.sin6_port   = htons(auction_port);
                    if (sendto(sock_auction, out, sizeof(out), 0,
                               (struct sockaddr*)&dst, sizeof(dst)) < 0) {
                        perror("sendto code15");
                    }
                    printf("[INFO] Proposition rejetée : %u par %u\n", prix, bidder);
                    continue;
                }
                if (!vente->etat) {
                    printf("[WARN] Vente %u déjà terminée (Pas censé arrivé car on clean ceux qu'on a créé)\n", numv);
                    continue;
                }

                vente->prix_courant = prix;
                snprintf(vente->acheteur_id, sizeof(vente->acheteur_id), "%u", bidder);
                vente->last_bid_time = time(NULL);
                vente->code11_sent = 0; // reset timer on new bid

                struct message msg = {0};
                msg.code = 10;
                msg.id   = htons(bidder);
                msg.numv = htonl(vente->id_vente);
                msg.prix = htonl(prix);
                char out[11];
                int len = struct2code10(&msg, out, sizeof(out));
                struct sockaddr_in6 dst = {0};
                dst.sin6_family = AF_INET6;
                memcpy(&dst.sin6_addr, auction_ip, sizeof(auction_ip));
                dst.sin6_port   = htons(auction_port);

                if (sendto(sock_auction, out, len, 0,
                        (struct sockaddr*)&dst, sizeof(dst)) < 0) {
                    perror("sendto code10");
                }
                printf("[INFO] Enchère validée Prix: %u par %u pour la VENTE %u\n", prix, bidder, numv);
            }
            // 3) Enchère validée (code 10)
            else if (code == 10 && code2struct10(buf, n, &m) > 0) {
                uint32_t numv = ntohl(m.numv);
                uint32_t prix = ntohl(m.prix);
                uint16_t bidder = ntohs(m.id);
                if ((vente = trouver_vente(numv)) == NULL) 
                {   
                    int i;
                    if ((i = get_void_indice()) >= 0) {
                        ventes[i].id_vente = numv;
                        ventes[i].etat = 1;
                        ventes[i].vendeur_id[0] = '\0';
                        ventes[i].prix_initial = ntohl(m.prix);
                        ventes[i].prix_courant = ventes[i].prix_initial;
                        snprintf(ventes[i].acheteur_id, sizeof(ventes[i].acheteur_id),
                             "%u", bidder);
                        ventes[i].last_bid_time = time(NULL);
                        ventes[i].code11_sent = 0;
                        printf("[INFO] Vente %u rejoins en cours de route créé par %s à %u\n",
                               numv, ventes[i].vendeur_id, ventes[i].prix_initial);
                        continue;
                    } else {
                        printf("[WARN] Vente %u non trouvée et pas de place pour en créer une (Impossible normalement)\n", numv);
                        continue;
                    }
                }
                if (strncmp(vente->vendeur_id, self_id, 37) == 0) continue;
                vente->code11_sent = 0; // reset timer on new bid
                if (vente->etat) {
                    
                    vente->prix_courant = prix;
                    snprintf(vente->acheteur_id, sizeof(vente->acheteur_id),
                             "%u", bidder);
                    vente->last_bid_time = time(NULL);
                    printf("[INFO] Bid validée : Prix: %u par %u pour la VENTE %u\n", prix, bidder, numv);
                }
            }
            // 4) Rappel avant clôture (code 11)
            else if (code == 11 && code2struct11(buf, n, &m) > 0) {
                uint32_t numv = ntohl(m.numv);
                uint32_t prix = ntohl(m.prix);
                uint16_t bidder = ntohs(m.id);
                if ((vente = trouver_vente(numv)) == NULL) 
                {   
                    int i;
                    if ((i = get_void_indice()) >= 0) {
                        ventes[i].id_vente = numv;
                        ventes[i].etat = 1;
                        ventes[i].vendeur_id[0] = '\0';
                        ventes[i].prix_initial = ntohl(m.prix);
                        ventes[i].prix_courant = ventes[i].prix_initial;
                        snprintf(ventes[i].acheteur_id, sizeof(ventes[i].acheteur_id),
                             "%u", bidder);
                        ventes[i].last_bid_time = time(NULL);
                        ventes[i].code11_sent = 0;
                        printf("[INFO] Vente %u rejoins en cours de route créé par %s à %u\n",
                               numv, ventes[i].vendeur_id, ventes[i].prix_initial);
                        printf("[INFO] Code 11 recu: %u par %u. Vente %u terminee dans 5s\n", prix, bidder, numv);
                        printf("[INFO] Dernier bid validée : Prix: %u par %u pour la VENTE %u\n", prix, bidder, numv);
                        continue;
                    } else {
                        printf("[WARN] Vente %u non trouvée et pas de place pour en créer une (Impossible normalement)\n", numv);
                        continue;
                    }
                }
                if (strncmp(vente->vendeur_id, self_id, 37) == 0) continue;
                printf("[INFO] Code 11 recu: %u par %u. Vente %u terminee dans 5s\n", prix, bidder, numv);
                if (vente->etat) {
                    snprintf(vente->acheteur_id, sizeof(vente->acheteur_id),
                             "%u", bidder);
                    vente->last_bid_time = time(NULL);
                    printf("[INFO] Dernier bid validée : Prix: %u par %u pour la VENTE %u\n", prix, bidder, numv);
                }
            }
            // 5) Clôture de vente (code 12)
            else if (code == 12 && code2struct12(buf, n, &m) > 0) {
                uint32_t numv = ntohl(m.numv);
                if ((vente = trouver_vente(numv)) == NULL) continue;
                if (strncmp(vente->vendeur_id, self_id, 37) == 0) continue;
                uint32_t prix = ntohl(m.prix);
                uint16_t winner = ntohs(m.id);
                if (vente->etat) {
                    vente->etat = 0;
                    printf("[INFO] Vente %u terminée, gagnant %u à %u\n",
                           numv, winner, prix);
                }
                //print_ventes();
            }
            else if (code == 13 && decode_message(buf, n, &m) > 0) {
                uint16_t id = ntohs(m.id);
                if (atoi(self_id) == id) return NULL;
                printf("[INFO] Peer %u a quitté l'enchère\n", id);
                // Nettoyer les ventes de ce pair
                for (int i = 0; i < MAX_PEERS; i++) {
                    if (ventes[i].etat && atoi(ventes[i].vendeur_id) == id) {
                        printf("[INFO] Vente %u nettoyée pour le pair %u\n", ventes[i].id_vente, id);
                        reset_vente(i);
                    }
                }
                // Nettoyer le pair du système
                for (int i = 0; i < MAX_PEERS; i++) {
                    if ((uint16_t)atoi(system_state.peers[i].id) == id) {
                        clean_system_state(i);
                        break;
                    }
                }
            }
            else if (code == 15 && decode_message(buf, n, &m) > 0) {
                // Code 15: Proposition rejetée
                uint16_t bidder = ntohs(m.id);
                if (bidder != (uint16_t)atoi(self_id)) continue;
                uint32_t numv = ntohl(m.numv);
                uint32_t prix = ntohl(m.prix);
                printf("[INFO] Proposition rejetée : %u par %u sur vente %u\n", prix, bidder, numv);
            }
            // Autres codes ignorés…
        }

        // --- Gestion des timers pour chaque vente ---
        time_t now = time(NULL);
        for (int i = 0; i < MAX_PEERS; i++) {
            if (ventes[i].etat) {
                // 1) envoyer code 11 si TIMEOUT11 s'est écoulé sans nouvelle enchère
                if (!ventes[i].code11_sent && now - ventes[i].last_bid_time >= TIMEOUT11) {
                    if (atoi(self_id) != atoi(ventes[i].vendeur_id)) continue;
                    struct message m11 = {0};
                    m11.code  = 11;
                    m11.id    = htons((uint16_t)atoi(ventes[i].acheteur_id));
                    m11.numv  = htonl(ventes[i].id_vente);
                    m11.prix  = htonl(ventes[i].prix_courant);
                    char b11[SIZEMSG_MAX];
                    int l11 = struct2code11(&m11, b11, sizeof(b11));
                    struct sockaddr_in6 dst = { .sin6_family = AF_INET6,
                                            .sin6_port   = htons(auction_port) };
                    memcpy(&dst.sin6_addr, auction_ip, sizeof(auction_ip));
                    sendto(sock_auction, b11, l11, 0, (struct sockaddr*)&dst, sizeof(dst));
                    ventes[i].code11_sent = 1;
                    ventes[i].code11_time = now;
                    printf("[INFO] Code 11 envoyé pour la vente %u, dernier prix: %u\n",
                           ventes[i].id_vente, ventes[i].prix_courant);
                }
                // 2) envoyer code 12 si on a déjà envoyé le 11 et TIMEOUT12 s'est écoulé
                if (ventes[i].code11_sent && now - ventes[i].code11_time >= TIMEOUT12) {
                    if (atoi(self_id) != atoi(ventes[i].vendeur_id)) continue;
                    uint16_t win = (uint16_t)atoi(ventes[i].acheteur_id);
                    struct message m12 = {0};
                    m12.code  = 12;
                    m12.id    = htons(win);
                    m12.numv  = htonl(ventes[i].id_vente);
                    m12.prix  = htonl(ventes[i].prix_courant);
                    char b12[SIZEMSG_MAX];
                    int l12 = struct2code12(&m12, b12, sizeof(b12));
                    struct sockaddr_in6 dst12 = { .sin6_family = AF_INET6,
                                                .sin6_port   = htons(auction_port) };
                    memcpy(&dst12.sin6_addr, auction_ip, sizeof(auction_ip));
                    sendto(sock_auction, b12, l12, 0, (struct sockaddr*)&dst12, sizeof(dst12));
                    ventes[i].etat = 0;
                    //print_ventes();
                    printf("[INFO] Vente %u terminée! Gagnant: %u à %u\n",
                           ventes[i].id_vente, win, ventes[i].prix_courant);
                    reset_vente(i);
                }
            }
        }
    }
    return NULL;
}

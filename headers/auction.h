#ifndef AUCTION_H
#define AUCTION_H

#include <stdint.h>
#include "message.h"  // pour les définitions de struct message

#define MAX_VENTES 4

// Externs réseau (déjà définis ailleurs)
extern int sock_link;
extern int sock_auction;
extern AuctionSystem system_state;
extern char self_id[37];
extern int personal_port;
extern uint8_t personal_ip[16];
extern int auction_port;
extern char personal_key[113];
extern uint8_t auction_ip[16];
extern volatile sig_atomic_t stop_threads;
// Structure de vente
typedef struct {
    uint32_t id_vente;          // Numéro unique de la vente
    char     vendeur_id[50];    // ID du superviseur
    uint32_t prix_initial;
    uint32_t prix_courant;
    char     acheteur_id[50];   // ID du meilleur enchérisseur
    int      etat;              // 1 = en cours, 0 = terminé
    int code11_sent;
    time_t   last_bid_time;
    time_t   code11_time;
} Vente;

// Fonctions de gestion de l'enchère

/**
 * Initialise et diffuse le message de démarrage (code 8) avec prix_initial.
 */
void demarrer_vente(uint32_t prix_initial);

/**
 * Propose une nouvelle offre (code 9) avec le prix new_price.
 */
void encherir(uint32_t numv, uint32_t new_price);

/**
 * Boucle de supervision du superviseur: reçoit les offres (code 9), valide et rediffuse (code 10).
 */
void supervise_vente(void);

/**
 * Clôture la vente en cours et diffuse le message final (code 12).
 */
void fin_vente(void);

/**
 * Thread de timeout qui clôture automatiquement après TIMEOUT_SEC sans offre.
 */
void *vente_timeout_thread(void *arg);

/**
 * Boucle interactive utilisateur: commande "start" et "bid".
 */
void interactive_auction(void);

void *auction_listener(void *arg);

Vente* trouver_vente(uint32_t num_vente);

int already_selling();

#endif // AUCTION_H

#ifndef MESSAGE_H
#define MESSAGE_H


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <net/if.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/time.h>

#define SIZEMSG_MAX 512
#define SIZESIG_MAX 128

#define MAX_PEERS 4
#define JOIN_REQ_CODE 3
#define JOIN_RESP_CODE 4
#define JOIN_SPREAD_CODE 5
#define RESPONSE_TIMEOUT 1  // secondes

// Structure représentant un pair
typedef struct {
    char id[37];               // identifiant unique
    struct sockaddr_in6 addr;  // adresse IPv6 personnelle
    char key[113];
} Peer;

// État du système d'enchères
typedef struct {
    int num_peers;
    Peer peers[MAX_PEERS];
} AuctionSystem;

// Structure pour signer pour chaque pair
struct sig4pair {
    uint16_t id;
    uint8_t  lsig;
    char     sig[SIZESIG_MAX];
};

// Structure principale de message
struct message {
    uint8_t  code;                    // code du message
    uint16_t id;                      // identifiant du pair
    uint8_t  lmess;                   // longueur du champ mess
    uint8_t  lsig;                    // longueur du champ sig
    char     mess[SIZEMSG_MAX];       // message (en dur)
    char     sig[SIZESIG_MAX];        // signature (dummy)
    uint8_t  ip[16];                  // adresse IPv6 (128 bits)
    uint16_t port;                    // port réseau
    char     cle[113];                // clé publique ED25519 (sans sécurité: remplie de \0)
    uint32_t numv;                    // numéro de vente
    uint32_t prix;                    // prix proposé
    uint16_t nb;                      // nombre de pairs
    struct sig4pair sigs[MAX_PEERS-1]; // signatures des autres pairs
    uint16_t ids[MAX_PEERS-1];
    Peer pairs[MAX_PEERS];   // identifiants des autres pairs
};

// Sérialisation de la structure en buffer
int struct2code1(struct message *msg, char *buf, size_t buflen);
int struct2code2(struct message *msg, char *buf, size_t buflen);
int struct2code3(struct message *msg, char *buf, size_t buflen);
int struct2code4(struct message *msg, char *buf, size_t buflen);
int struct2code5(struct message *msg, char *buf, size_t buflen);
int struct2code50(struct message *msg, char *buf, size_t buflen);
int struct2code51(struct message *msg, char *buf, size_t buflen);
int struct2code6(struct message *msg, char *buf, size_t buflen);
int struct2code7_prefix(struct message *msg, char *buf, size_t buflen);
int struct2code7_suffix(Peer *msg, char *buf, size_t buflen);
int struct2code7(struct message *msg, char *buf, size_t buflen);
int struct2code8(struct message *msg, char *buf, size_t buflen);
int struct2code9(struct message *msg, char *buf, size_t buflen);
int struct2code10(struct message *msg, char *buf, size_t buflen);
int struct2code11(struct message *msg, char *buf, size_t buflen);
int struct2code12(struct message *msg, char *buf, size_t buflen);
int struct2code13(struct message *msg, char *buf, size_t buflen);
int struct2code14(struct message *msg, char *buf, size_t buflen);
int struct2code15(struct message *msg, char *buf, size_t buflen);
int struct2code16(struct message *msg, char *buf, size_t buflen);
int struct2code17(struct message *msg, char *buf, size_t buflen);
int struct2code18(struct message *msg, char *buf, size_t buflen);
int decode_message(const char *buf, size_t buflen, struct message *msg);
int code2struct7_prefix(const char *buf, size_t buflen, struct message *msg);
int code2struct7_suffix(const char *buf, size_t buflen, struct message *msg, size_t i);
int code2struct9(const char *buf, size_t buflen, struct message *msg);
int code2struct8(const char *buf, size_t buflen, struct message *msg);
int code2struct10(const char *buf, size_t buflen, struct message *msg);
int code2struct11(const char *buf, size_t buflen, struct message *msg);
int code2struct12(const char *buf, size_t buflen, struct message *msg);

#endif // MESSAGE_H
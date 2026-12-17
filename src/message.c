#include "message.h"

/* Fonctions pour encoder la structure message vers un buffer */
int struct2code1(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf) return -1;
    if (buflen < 5 + msg->lmess + msg->lsig) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code; 
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n)); 
    pos += sizeof(id_n);
    buf[pos++] = msg->lmess;
    memcpy(buf + pos, msg->mess, msg->lmess);
    pos += msg->lmess;
    buf[pos++] = msg->lsig;
    memcpy(buf + pos, msg->sig, msg->lsig);
    pos += msg->lsig;
    return pos;
}
int struct2code2(struct message *msg, char *buf, size_t buflen)
{
    return 1;
}
int struct2code3(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 1) return -1;
    buf[0] = msg->code;
    return 1;
}
int struct2code4(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 21) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    memcpy(buf + pos, msg->ip, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    uint16_t port_n = htons(msg->port);
    memcpy(buf + pos, &port_n, sizeof(port_n));
    pos += sizeof(port_n);
    return pos;
}
int struct2code5(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 1 + 2 + 16 + 2 + 113) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    memcpy(buf + pos, msg->ip, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    uint16_t port_n = htons(msg->port);
    memcpy(buf + pos, &port_n, sizeof(port_n));
    pos += sizeof(port_n);
    memcpy(buf + pos, msg->cle, sizeof(msg->cle));
    pos += sizeof(msg->cle);
    return pos;
}
int struct2code50(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 1) return -1;
    buf[0] = msg->code;
    return 1;
}
int struct2code51(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 3) return -1;
    buf[0] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + 1, &id_n, sizeof(id_n));
    return 1 + sizeof(id_n);
}
int struct2code6(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 1 + 2 + 16 + 2 + 113) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    memcpy(buf + pos, msg->ip, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    uint16_t port_n = htons(msg->port);
    memcpy(buf + pos, &port_n, sizeof(port_n));
    pos += sizeof(port_n);
    memcpy(buf + pos, msg->cle, sizeof(msg->cle));
    pos += sizeof(msg->cle);
    return pos;
}
int struct2code7_prefix(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 23) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    memcpy(buf + pos, msg->ip, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    uint16_t port_n = htons(msg->port);
    memcpy(buf + pos, &port_n, sizeof(port_n));
    pos += sizeof(port_n);
    uint16_t nb_n = htons(msg->nb);
    memcpy(buf + pos, &nb_n, sizeof(nb_n));
    pos += sizeof(nb_n);
    return pos;
}
int struct2code7_suffix(Peer *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 133) return -1;
    size_t pos = 0;
    uint16_t id_val = (uint16_t)atoi(msg->id);
    uint16_t id_n = htons(id_val);
    memcpy(buf, &id_n, sizeof(id_n));
    pos += sizeof(id_n);

    memcpy(buf + pos, &msg->addr.sin6_addr, sizeof(msg->addr.sin6_addr));
    pos += sizeof(msg->addr.sin6_addr);

    memcpy(buf + pos, &msg->addr.sin6_port, sizeof(msg->addr.sin6_port));
    pos += sizeof(msg->addr.sin6_port);

    memcpy(buf + pos, msg->key, sizeof(msg->key));
    pos += sizeof(msg->key);

    return pos;
}
int struct2code7(struct message *msg, char *buf, size_t buflen)
{
    if (!msg|| !buf  || buflen < 23 + msg->nb * 133) return -1;
    int pos = struct2code7_prefix(msg, buf, buflen);
    if (pos < 0) return -1;
    for (size_t i = 0; i < MAX_PEERS; ++i) {
        if (msg->pairs[i].id[0] == '\0') continue;
        int n = struct2code7_suffix(&msg->pairs[i], buf + pos, 133);
        if (n < 0) return -1;
        pos += n;
    }
    return pos;
}

int struct2code8(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code9(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code10(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code11(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code12(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code13(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 3) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    return pos;
}
int struct2code14(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code15(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 11) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    uint32_t prix_n = htonl(msg->prix);
    memcpy(buf + pos, &prix_n, sizeof(prix_n));
    pos += sizeof(prix_n);
    return pos;
}
int struct2code16(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 7) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    return pos;
}
int struct2code17(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf || buflen < 7) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint32_t numv_n = htonl(msg->numv);
    memcpy(buf + pos, &numv_n, sizeof(numv_n));
    pos += sizeof(numv_n);
    return pos;
}
int struct2code18(struct message *msg, char *buf, size_t buflen)
{
    if (!msg || !buf) return -1;
    if (buflen < 5 + msg->nb * sizeof(msg->nb)) return -1;
    size_t pos = 0;
    buf[pos++] = msg->code;
    uint16_t id_n = htons(msg->id);
    memcpy(buf + pos, &id_n, sizeof(id_n));
    pos += sizeof(id_n);
    uint16_t nb_n = htons(msg->nb);
    memcpy(buf + pos, &nb_n, sizeof(nb_n));
    pos += sizeof(nb_n);
    for (int i = 0; i < msg->nb; ++i) {
        uint16_t id_disparu = htons(msg->ids[i]);
        memcpy(buf + pos, &id_disparu, sizeof(id_disparu)); pos += sizeof(id_disparu);
    }
    return pos;
}
/* Fonctions pour décoder un buffer vers la structure message */
int code2struct1(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 5) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    msg->lmess = buf[pos++];
    if (buflen < pos + msg->lmess + 1) return -1;
    memcpy(msg->mess, buf + pos, msg->lmess);
    msg->mess[msg->lmess] = '\0'; 
    pos += msg->lmess;
    
    msg->lsig = buf[pos++];
    if (buflen < pos + msg->lsig) return -1;
    memcpy(msg->sig, buf + pos, msg->lsig);
    msg->sig[msg->lsig] = '\0'; 
    pos += msg->lsig;
    
    return pos;
}
int code2struct2(const char *buf, size_t buflen, struct message *msg)
{
    return -1;
}
int code2struct3(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 1) return -1;
    msg->code = buf[0];
    return 1;
}
int code2struct4(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 21) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(msg->ip, buf + pos, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    
    memcpy(&msg->port, buf + pos, sizeof(msg->port));
    msg->port = ntohs(msg->port);
    pos += sizeof(msg->port);
    
    return pos;
}
int code2struct5(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 1 + 2 + 16 + 2 + 113) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(msg->ip, buf + pos, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    
    memcpy(&msg->port, buf + pos, sizeof(msg->port));
    msg->port = ntohs(msg->port);
    pos += sizeof(msg->port);
    
    memcpy(msg->cle, buf + pos, sizeof(msg->cle));
    pos += sizeof(msg->cle);
    
    return pos;
}
int code2struct50(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 1) return -1;
    msg->code = buf[0];
    return 1;
}
int code2struct51(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 3) return -1;
    
    msg->code = buf[0];
    
    memcpy(&msg->id, buf + 1, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    
    return 1 + sizeof(msg->id);
}
int code2struct6(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 1 + 2 + 16 + 2 + 113) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(msg->ip, buf + pos, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    
    memcpy(&msg->port, buf + pos, sizeof(msg->port));
    msg->port = ntohs(msg->port);
    pos += sizeof(msg->port);
    
    memcpy(msg->cle, buf + pos, sizeof(msg->cle));
    pos += sizeof(msg->cle);
    
    return pos;
}

int code2struct7_prefix(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 23) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(msg->ip, buf + pos, sizeof(msg->ip));
    pos += sizeof(msg->ip);
    
    memcpy(&msg->port, buf + pos, sizeof(msg->port));
    msg->port = ntohs(msg->port);
    pos += sizeof(msg->port);
    
    memcpy(&msg->nb, buf + pos, sizeof(msg->nb));
    msg->nb = ntohs(msg->nb);
    pos += sizeof(msg->nb);
    
    return pos;
}

int code2struct7_suffix(const char *buf, size_t buflen, struct message *msg, size_t i)
{
    if (!buf || !msg || i >= MAX_PEERS || buflen < (2 + 16 + 2 + 113)) return -1;

    memset(&msg->pairs[i], 0, sizeof(Peer));

    size_t pos = 0;

    // ID (2 octets, uint16_t)
    uint16_t net_id;
    memcpy(&net_id, buf + pos, sizeof(net_id));
    uint16_t id = ntohs(net_id);
    pos += sizeof(net_id);

    snprintf(msg->pairs[i].id, sizeof(msg->pairs[i].id), "%u", id);

    memcpy(&msg->pairs[i].addr.sin6_addr, buf + pos, 16);
    msg->pairs[i].addr.sin6_family = AF_INET6;
    pos += 16;

    uint16_t net_port;
    memcpy(&net_port, buf + pos, sizeof(net_port));
    msg->pairs[i].addr.sin6_port = net_port;
    pos += sizeof(net_port);

    memcpy(msg->pairs[i].key, buf + pos, 113);
    msg->pairs[i].key[112] = '\0';
    pos += 113;

    return (int)pos;
}


int code2struct7(const char *buf, size_t buflen, struct message *prefix)
{
    if (!buf || !prefix || buflen < 23) return -1;
    
    int pos = code2struct7_prefix(buf, buflen, prefix);
    if (pos < 0) return -1;
    
    size_t nb_pairs = prefix->nb;
    if (nb_pairs > MAX_PEERS) return -1;
    
    for (size_t i = 0; i < nb_pairs && i < MAX_PEERS - 1; ++i) {
        int n = code2struct6(buf + pos, buflen - pos, prefix);
        if (n < 0) return -1;
        pos += n;
    }
    
    return pos;
}
int code2struct8(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 11) return -1;
    
    size_t pos = 0;
    msg->code = (uint8_t)buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(&msg->numv, buf + pos, sizeof(msg->numv));
    msg->numv = ntohl(msg->numv);
    pos += sizeof(msg->numv);
    
    memcpy(&msg->prix, buf + pos, sizeof(msg->prix));
    msg->prix = ntohl(msg->prix);
    pos += sizeof(msg->prix);
    
    return (int)pos;
}
int code2struct9(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct8
    return code2struct8(buf, buflen, msg);
}
int code2struct10(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct8
    return code2struct8(buf, buflen, msg);
}
int code2struct11(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct8
    return code2struct8(buf, buflen, msg);
}
int code2struct12(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct8
    return code2struct8(buf, buflen, msg);
}
int code2struct13(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 3) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    return pos;
}
int code2struct14(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct8
    return code2struct8(buf, buflen, msg);
}
int code2struct15(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct8
    return code2struct8(buf, buflen, msg);
}
int code2struct16(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 7) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(&msg->numv, buf + pos, sizeof(msg->numv));
    msg->numv = ntohl(msg->numv);
    pos += sizeof(msg->numv);
    
    return pos;
}
int code2struct17(const char *buf, size_t buflen, struct message *msg)
{
    //identique à code2struct16
    return code2struct16(buf, buflen, msg);
}
int code2struct18(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 5) return -1;
    
    size_t pos = 0;
    msg->code = buf[pos++];
    
    memcpy(&msg->id, buf + pos, sizeof(msg->id));
    msg->id = ntohs(msg->id);
    pos += sizeof(msg->id);
    
    memcpy(&msg->nb, buf + pos, sizeof(msg->nb));
    msg->nb = ntohs(msg->nb);
    pos += sizeof(msg->nb);
    
    if (msg->nb > MAX_PEERS - 1) return -1;
    if (buflen < pos + msg->nb * sizeof(uint16_t)) return -1;
    
    for (int i = 0; i < msg->nb; ++i) {
        memcpy(&msg->ids[i], buf + pos, sizeof(uint16_t));
        msg->ids[i] = ntohs(msg->ids[i]);
        pos += sizeof(uint16_t);
    }
    
    return pos;
}
int decode_message(const char *buf, size_t buflen, struct message *msg)
{
    if (!buf || !msg || buflen < 1) return -1;
    
    uint8_t code = buf[0];
    memset(msg, 0, sizeof(struct message)); 
    
    switch(code) {
        case 1:
            return code2struct1(buf, buflen, msg);
        case 2:
            return code2struct2(buf, buflen, msg);
        case 3:
            return code2struct3(buf, buflen, msg);
        case 4:
            return code2struct4(buf, buflen, msg);
        case 5:
            return code2struct5(buf, buflen, msg);
        case 6:
            return code2struct6(buf, buflen, msg);
        case 8:
            return code2struct8(buf, buflen, msg);
        case 9:
            return code2struct9(buf, buflen, msg);
        case 10:
            return code2struct10(buf, buflen, msg);
        case 11:
            return code2struct11(buf, buflen, msg);
        case 12:
            return code2struct12(buf, buflen, msg);
        case 13:
            return code2struct13(buf, buflen, msg);
        case 14:
            return code2struct14(buf, buflen, msg);
        case 15:
            return code2struct15(buf, buflen, msg);
        case 16:
            return code2struct16(buf, buflen, msg);
        case 17:
            return code2struct17(buf, buflen, msg);
        case 18:
            return code2struct18(buf, buflen, msg);
        case 50:
            return code2struct50(buf, buflen, msg);
        case 51:
            return code2struct51(buf, buflen, msg);
        default:
            return -1; 
    }
}
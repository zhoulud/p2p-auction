# AuctionP2P

## Description
Le protocole AuctionP2P est un protocole d’enchères entre pairs. Chaque pair peut débuter une
vente aux enchères et la vente est lancée avec un prix initial. N’importe quel pair est alors libre
d’enchérir, c’est-à-dire de proposer un prix plus élevé que le prix initial. Si la proposition est
validée, l’enchère suivante devra être plus élevée, et ainsi de suite... La vente s’arrête lorsqu’il
n’y a plus aucune nouvelle proposition depuis un certain temps.

## Lancement
Pour compiler le projet, exécutez la commande suivante :

```bash
make
```
Pour lancer le projet, il suffit d'exécuter le binaire `peer` :

```bash
bin/peer
```

## Joindre le serveur
Pur rejoiondre les encheres tapez la commande suivante dans un terminal :

```bash
nc localhost 23456
```
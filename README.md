TP3 OS User - Biceps(Projet BEUIP)

1\. Introduction

Ce projet est la troisième version de l'implémentation de biceps (Bel Interpréteur de Commandes des Elèves de Polytech Sorbonne). Dans ce projet, nous avons implémenté un Shell simple doté de fonctionnalités de messagerie instantanée et de partage de fichiers sur le réseau local, en utilisant le multi-threading POSIX, la programmation réseau (UDP/TCP) et des structures de données dynamiques (liste chaînée triée).



2\. Auteurs

NOM : MA ,YAO

PRENOM :Zhaoyi,Leo



Date de rendu : 23/04/2025



3\. Structure du code

Le code suit strictement une conception modulaire pour assurer la clarté logique et la maintenabilité :



biceps.c : Point d'entrée principal. Implémente la boucle du Shell (via readline), l'affichage du prompt et la gestion de l'historique.



gescom.c / .h : Parseur de commandes. Chargé de découper la chaîne saisie par l'utilisateur en commande et paramètres, et d'exécuter les commandes internes (ex: beuip, cd, exit) ou de lancer des processus pour les commandes externes.



creme.c / .h : Cœur du réseau et logique métier.



Thread Serveur UDP : Gère les notifications de connexion/déconnexion et la réception des messages instantanés.



Thread Serveur TCP : Gère les requêtes distantes pour l'affichage des fichiers (ls) et le téléchargement (get).



Gestion de la liste chaînée : Utilise une liste dynamique pour maintenir les utilisateurs en ligne, en s'assurant qu'ils sont toujours triés par ordre alphabétique selon leur pseudo.



Contrôle de concurrence : Utilise pthread\_mutex pour garantir la sécurité des accès à la liste globale dans un environnement multi-thread.



4\. Compilation et Exécution

Ce projet fournit un Makefile standard supportant les règles suivantes :



Compiler l'application :



Bash

make

Génère l'exécutable biceps.



Compiler pour les tests mémoire :



Bash

make memory-leak

Génère l'exécutable biceps-memory-leaks compilé avec les options de débogage (-g) et sans optimisation (-O0).



Nettoyage :



Bash

make clean

Supprime tous les fichiers objets (.o) et les exécutables.



5\. Commandes Principales (BEUIP)

Une fois biceps lancé, les commandes suivantes sont supportées :



beuip start <user> : Lance les threads serveurs UDP/TCP et diffuse la connexion sur le réseau.



beuip list : Parcourt et affiche la liste des utilisateurs en ligne (format strict : IP : pseudo).



beuip message <user> <msg> : Envoie un message privé à l'utilisateur spécifié.



beuip message all <msg> : Envoie un message broadcast à tous les utilisateurs (via l'adresse 192.168.88.255).



beuip ls <user> : (Bonus Partie 3) Affiche la liste des fichiers contenus dans le répertoire reppub de l'utilisateur distant.



beuip get <user> <file> : (Bonus Partie 3) Télécharge le fichier spécifié depuis le serveur distant vers le répertoire reppub local.



beuip stop : Arrête proprement tous les threads serveurs, libère toute la mémoire allouée et informe le réseau de la déconnexion.



6\. Note concernant les tests Valgrind

Le programme a été strictement testé pour vérifier l'absence de fuites de mémoire.

Les résultats après l'exécution de la commande valgrind --leak-check=full --track-origins=yes sont les suivants :



Definitely lost : 0 bytes (Tous les nœuds de la liste chaînée et les pointeurs alloués dynamiquement sont parfaitement libérés lors de l'appel à beuip stop).



Indirectly lost : 0 bytes.



Still reachable : Les blocs restants (environ \~230KB) sont exclusivement liés à l'état interne de la bibliothèque standard libreadline et à l'allocation des arènes de libpthread (glibc). Ces allocations internes gérées par le système d'exploitation ne peuvent pas être libérées manuellement et ne constituent pas une fuite de mémoire de l'application elle-même.



7\. Exigences du TP remplies

\[x] Utilisation du multi-threading (Serveurs UDP \& TCP)



\[x] Utilisation de mutex pour protéger les variables globales



\[x] Remplacement de la table fixe par une liste chaînée avec tri alphabétique



\[x] Compilation stricte avec les options -Wall -Werror (aucune erreur/warning)



\[x] Rendu de la Partie 3 (échange de fichiers) effectué comme Bonus


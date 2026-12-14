# YASND-WiiU

**Yet Another Simple NAND Dumper**

Un utilitaire dédié à la sauvegarde de la mémoire MLC
de la Nintendo Wii U, fonctionnant directement sur l'IOSU.

Développé par **RuFo_ThE_oNe** avec l'assistance
de ChatGPT, développé par OpenAI.

[English documentation](README.md)

## Captures d'écran

Photographies réelles de la validation matérielle v0.02-alpha.

![Menu principal - version publique](screenshots/main-menu.png)

![Sauvegarde MLC en cours](screenshots/mlc-progress.png)

![Sauvegarde MLC terminée](screenshots/mlc-success.png)

## Pourquoi YASND-WiiU ?

YASND-WiiU est né de travaux concrets de réparation,
de récupération et de sauvegarde de consoles Wii U.

Au cours de ces opérations, un besoin spécifique
est apparu : pouvoir réaliser une sauvegarde indépendante
de la MLC sur une carte SD standard de 32 Go, avec
des informations précises sur la progression et des
contrôles renforcés de l'intégrité de la sauvegarde.

Le Wii U Recovery Menu original de GaryOderNichts
et sa version étendue par jan-hofmeier ont constitué
une excellente base technique pour ce projet.

Cependant, leur vocation première reste la récupération
et la maintenance des consoles, plutôt que la sauvegarde
spécifique de la MLC.

YASND-WiiU adopte une approche différente en se
concentrant exclusivement sur les opérations de sauvegarde.

Il n'a pas vocation à remplacer Recovery Menu ni
les autres utilitaires de sauvegarde NAND de la Wii U.

Il propose une alternative spécialisée aux utilisateurs
souhaitant réaliser une sauvegarde MLC simple et
rigoureusement contrôlée.

## Quelles sont les différences ?

Par rapport à la révision du Recovery Menu utilisée
comme point de départ, YASND-WiiU apporte :

- Une sauvegarde MLC indépendante, sans dump SLC obligatoire.
- Une interface graphique de progression repensée.
- L'affichage du volume écrit et de la taille totale.
- Le pourcentage de progression et le nombre de parties.
- La durée écoulée et la vitesse moyenne de transfert.
- Une estimation du temps restant (ETA).
- Un contrôle préalable de l'espace disponible sur la SD.
- Une protection contre l'écrasement des sauvegardes.
- Une gestion stricte des erreurs de lecture et d'écriture.
- Une tentative de lecture secteur par secteur en cas
  d'échec de lecture d'un bloc.
- L'interruption du dump si un secteur reste illisible.
- La vérification individuelle de la taille des parties.
- Le contrôle explicite de la synchronisation des fichiers
  et du volume.
- Un journal détaillé de la sauvegarde MLC.
- Des sauvegardes OTP, SEEPROM et Syslogs renforcées.
- Des états explicites de réussite et d'échec.

De nombreuses fonctionnalités de récupération sans
rapport avec la sauvegarde ont été retirées afin de
réduire le périmètre et la complexité du projet.

L'environnement d'exécution IOSU, les fondations
graphiques et plusieurs interfaces de bas niveau
proviennent du projet Recovery Menu.

## Philosophie de développement

YASND-WiiU repose sur plusieurs principes :

- Conserver une interface simple.
- Éviter les opérations inutiles.
- Ne jamais écraser silencieusement une sauvegarde.
- Ne jamais ignorer silencieusement une erreur de
  lecture irrécupérable.
- Ne jamais annoncer une réussite après un échec détecté.
- Conserver les fichiers incomplets pour permettre
  une analyse ultérieure.
- Rendre le processus de sauvegarde compréhensible.
- Valider les résultats avec des outils indépendants
  lorsque cela est possible.

Un utilitaire de sauvegarde doit clairement distinguer
une sauvegarde terminée d'une sauvegarde incomplète
ou ayant échoué.

Ces principes guident l'implémentation, mais ne
constituent pas une garantie contre toutes les
défaillances matérielles ou logicielles possibles.

## Fonctionnalités

### Dump MLC

Crée une sauvegarde indépendante de la mémoire
interne MLC sur la carte SD.

La sauvegarde est automatiquement découpée en
parties de 2 Gio maximum pour assurer la
compatibilité avec FAT32.

Fichiers générés :

    mlc.bin.part01
    mlc.bin.part02
    ...
    mlc.log

Le nombre de parties dépend de la géométrie
de la mémoire MLC détectée.

L'écran de progression affiche :

- Une barre de progression et un pourcentage.
- Le volume écrit et la taille totale.
- Le nombre de parties.
- La durée écoulée.
- La vitesse moyenne de transfert.
- Une estimation du temps restant.
- Le nombre de blocs nécessitant une lecture de secours.
- Le nombre de secteurs illisibles.
- L'état actuel de l'opération.

Pour qu'une opération soit déclarée réussie,
la quantité de données attendue doit avoir été
écrite, les tailles des parties vérifiées et
les opérations de synchronisation nécessaires
effectuées avec succès.

### Dump OTP + SEEPROM

Crée les fichiers suivants sur la carte SD :

    otp.bin
    seeprom.bin

Les deux fichiers sont vérifiés après leur écriture.

Les sauvegardes existantes sont protégées
contre l'écrasement.

Ces fichiers contiennent des données sensibles
propres à la console. Conservez-les de manière
privée et sécurisée.

### Dump Syslogs

Copie les journaux système dans le répertoire :

    logs/

L'opération vérifie la taille des fichiers et
signale les erreurs détectées lors des lectures,
des écritures et des synchronisations.

Un répertoire logs existant n'est pas écrasé.

### System Information

Affiche différentes informations sur la console :

- Modèle de console.
- Informations de fabrication.
- Région système.
- Version du système.
- Informations sur la mémoire.
- Informations sur le stockage interne.

Certaines informations permettent d'identifier
la console de manière unique et ne doivent pas
être diffusées publiquement.

### Shutdown

Permet une extinction contrôlée de la console,
incluant la synchronisation et le démontage
de la carte SD.

## Prérequis

- Une console Nintendo Wii U compatible.
- Une carte SD formatée en FAT32.
- Un espace libre suffisant pour la taille MLC détectée.
- Une méthode compatible de lancement d'un payload
  IOSU, telle qu'UDPIH.

Une carte SD de 32 Go a été utilisée avec succès
pour sauvegarder indépendamment la MLC de la
Wii U 32 Go testée.

La capacité réellement disponible varie selon
les cartes SD. YASND-WiiU vérifie l'espace libre
avant de commencer la sauvegarde.

Aroma n'est pas nécessaire pour exécuter le payload.

## Commandes

- EJECT : parcourir les entrées du menu.
- POWER : sélectionner l'entrée en surbrillance.

Suivez les instructions affichées à l'écran.

Ne retirez pas la carte SD et ne débranchez pas
l'alimentation pendant une opération de sauvegarde.

## Installation et utilisation

Le payload exécutable porte le nom :

    recovery_menu

Ce nom est conservé pour assurer la compatibilité
avec le mécanisme de chargement existant.

Copiez-le à la racine de la carte SD et lancez-le
à l'aide d'une méthode compatible.

Instructions détaillées :

- [Guide d'installation](docs/installation.md)
- [Guide d'utilisation](docs/usage.md)

## Validation matérielle

YASND-WiiU a été testé sur une véritable Wii U
européenne de 32 Go utilisant la version système 5.5.5E.

La campagne de validation achevée en décembre 2026
a donné les résultats suivants :

| Test | Résultat |
| --- | --- |
| Vérifications logicielles automatisées | 88 834 réussies |
| Scénarios graphiques de progression | 8/8 réussis |
| Sauvegarde MLC complète | Réussie |
| Taille MLC | 31 205 621 760 octets |
| Nombre de parties MLC | 15 |
| Durée du dump | 1 h 19 min 18 s |
| Vitesse moyenne | 6,25 Mio/s |
| Blocs nécessitant une lecture de secours | 0 |
| Secteurs illisibles signalés | 0 |
| Reconstruction sur PC et vérification SHA-256 | Réussies |
| Déchiffrement indépendant WFS | Réussi |
| Extraction des fichiers WFS | 2 151 fichiers |
| Sauvegardes OTP et SEEPROM | Réussies |
| Sauvegarde des journaux système | Réussie |
| Tests fonctionnels du binaire public | 11/11 réussis |
| Retour au fonctionnement normal de la console | 11/11 réussis |

L'image MLC reconstruite a été ouverte et extraite
avec succès à l'aide de WFS Tools, un outil indépendant,
et de l'OTP généré par YASND-WiiU.

La campagne complète de sauvegarde a été réalisée
avec la version de diagnostic.

La version publique a été testée séparément pour
le démarrage, le fonctionnement du menu, les
informations système, les protections contre
l'écrasement et l'extinction.

Un second dump MLC complet n'a pas été réalisé
avec la version publique.

Consultez le [rapport de validation matérielle](docs/validation/hardware-validation.md)
pour davantage de détails.

## Limitations et avertissements importants

YASND-WiiU est un utilitaire de sauvegarde,
et non un outil de restauration ou de
récupération généraliste de consoles.

- La restauration NAND n'a pas été testée.
- La sauvegarde SLC et SLCCMPT n'est pas proposée.
- Une sauvegarde MLC seule ne constitue pas une
  sauvegarde NAND complète.
- Tous les scénarios de défaillance matérielle
  n'ont pas été testés.
- La validation matérielle a été réalisée sur
  une seule console de 32 Go.
- La compatibilité avec les consoles de 8 Go
  reste à vérifier.
- Une sauvegarde réussie ne garantit pas le
  succès de toutes les procédures de restauration.

Le projet ne prétend pas être le premier
utilitaire de sauvegarde MLC de la Wii U.

Conservez toujours des copies supplémentaires
et vérifiées de vos sauvegardes importantes.

Consultez les [limitations connues](docs/limitations.md).

## Compilation depuis les sources

YASND-WiiU utilise la chaîne de compilation devkitPro.

Version publique :

    make clean
    make -j1 YASND_SELFTEST=0

Version de diagnostic :

    make clean
    make -j1 YASND_SELFTEST=1

La version de diagnostic inclut des fonctionnalités
de test supplémentaires qui ne sont pas destinées
à une utilisation normale.

Consultez la [documentation de compilation](docs/build.md).

## Origines du projet et crédits

YASND-WiiU est dérivé des projets suivants :

- [Wii U Recovery Menu de GaryOderNichts](https://github.com/GaryOderNichts/recovery_menu)
- [Recovery Menu étendu par jan-hofmeier](https://github.com/jan-hofmeier/recovery_menu)

Ce projet n'aurait pas été possible sans leur
travail et les contributions de la communauté
homebrew Wii U.

Les contributeurs historiques comprennent notamment :

- [Maschell](https://github.com/Maschell)
- [dimok789](https://github.com/dimok789)
- [hexkyz](https://github.com/hexkyz)
- [rw-r-r-0644](https://github.com/rw-r-r-0644)
- [decaf-emu](https://github.com/decaf-emu)
- [GerbilSoft](https://github.com/GerbilSoft)

La validation indépendante des sauvegardes a été
réalisée avec [WFS Tools](https://github.com/koolkdev/wfs-tools).

Consultez [CREDITS.md](CREDITS.md) pour les
attributions détaillées.

## Développement assisté par intelligence artificielle

YASND-WiiU a été développé par RuFo_ThE_oNe
avec une assistance importante de ChatGPT,
développé par OpenAI.

ChatGPT a contribué à l'analyse du code source,
à la conception logicielle, à la génération de code,
au débogage, au développement des tests et à la
rédaction de la documentation technique.

RuFo_ThE_oNe a défini les objectifs du projet,
pris les décisions de développement, compilé
le logiciel, effectué les tests sur matériel réel
et validé les résultats sur une véritable Wii U.

Ce projet est présenté en toute transparence
comme un travail collaboratif de développement
assisté par intelligence artificielle.

Les contributions et licences des projets
d'origine sont reconnues et préservées.

## Licence

YASND-WiiU conserve la licence GNU General Public
License version 2 du projet dont il est dérivé.

Consultez le fichier [LICENSE](LICENSE).

Les composants tiers conservent leurs licences
et mentions de droits d'auteur respectives.

## Avertissement

Ce projet homebrew est non officiel.

Il n'est ni affilié à Nintendo ni approuvé par Nintendo.

Utilisez ce logiciel à vos propres risques.

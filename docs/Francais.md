# MakeWay · Circulation sur autoroute dans GTA VI

[**Télécharger la v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/download/v1.0.1/MakeWay-1.0.1-VODKA.zip) · [ASI seule](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/download/v1.0.1/MakeWay.asi) · [Notes de version](https://github.com/banane-dev/GTA6-MakeWay-Highway-Traffic/releases/tag/v1.0.1)

[Installation](#installation) · [Capture en jeu](#capture-en-jeu) · [Guide illustré en anglais](../assets/MakeWay-Guide.jpg) · [English](../README.md) · [Deutsch](Deutsch.md)

![Motard à côté d'une voiture blanche sur l'autoroute](../assets/MakeWay-Cover.jpg)

**Maintenez le klaxon pour demander aux conducteurs devant vous de vous laisser passer.** MakeWay fonctionne en voiture et à moto dans le mode Histoire de GTA 6. Le klaxon garde son bruit habituel. Aucun bouton supplémentaire, aucun menu, aucune sirène et aucun gyrophare.

## Sur la route

| Situation | Effet |
| --- | --- |
| Vous klaxonnez sur l’autoroute. | Tant que le klaxon retentit, MakeWay demande la priorité pour votre véhicule, même dans les bouchons. |
| Vous utilisez le même bouton pour le nitro. | Le boost seul ne déclenche aucune demande. Le mod vérifie en continu que vous actionnez bien le klaxon de votre véhicule. |
| Vous relâchez le bouton ou le klaxon cesse de sonner. | La demande prend fin dès la mise à jour suivante. Un conducteur peut terminer un changement de voie déjà amorcé. |
| Vous klaxonnez en ville. | Le klaxon fonctionne comme d’habitude, quelle que soit votre vitesse ou la largeur de la rue. |

**Le jeu décide qui s’écarte.** MakeWay ne dirige pas les autres véhicules. Certains conducteurs peuvent se décaler légèrement, d’autres rester sur leur voie. Le jeu doit classer les deux extrémités du tronçon comme autoroute. La position, la hauteur et l’orientation du véhicule doivent correspondre à la route. Certaines bretelles, les rues sous un échangeur et les tronçons mal renseignés peuvent donc être exclus.

La demande prend fin si vous quittez l’autoroute ou le poste de conduite, changez de véhicule ou basculez vers une autre application. MakeWay respecte les sirènes actives et les priorités déjà en cours.

## Capture en jeu

![Une moto à côté d’une voiture blanche près du terre-plein central sur une autoroute bordée de palmiers](../assets/screenshots/MakeWay-Motorcycle-Highway.jpg)

*À moto sur l’autoroute dans le mode Histoire de GTA VI. MakeWay n’ajoute aucun indicateur à l’écran. Observez les véhicules devant vous pour voir leur réaction.*

## Installation

**GTA VI en mode Histoire 1.0.2.1** sous Windows x64 (build 1794606036). Mode solo uniquement. Utilisez une seule version de ViceHook.

1. Fermez le jeu et décompressez le ZIP.
2. Copiez `MakeWay.asi` et `MakeWay.ini` dans **un seul** dossier.
   - **VISE avec son interface ViceHook** — utilisez `plugins` à côté de l’exécutable, y compris sur VODKA Continued avec VISE. Sur LarpMoreBetter, il s’agit généralement de `bin\plugins`.
   - **ViceHook autonome** sur VODKA, larp ou un autre environnement compatible — activez les mods natifs et utilisez le dossier `mods` actif contenant `ViceHook.dll`.
3. Conservez votre fichier INI lors des mises à jour. Relancez le jeu en mode Histoire. Maintenez le klaxon sur une autoroute où les véhicules ont la place de changer de voie.

**Erreur 1114 ou 126 ?** Vérifiez que le chargeur fournit ViceHook et qu’il existe une seule copie de ce fichier ASI. Après redémarrage, consultez `Vise.log` pour VISE ou `ViceHook.log` pour ViceHook autonome.

**Pour une mise à jour**, remplacez uniquement `MakeWay.asi` afin de conserver vos réglages. Le fichier ASI séparé est identique à celui du ZIP. En l’absence du fichier INI, le mod applique les valeurs par défaut sans créer de fichier. Pour les modifier, copiez [MakeWay.ini](../src/MakeWay.ini) depuis le ZIP ou les sources.

## Réglages

Modifiez `MakeWay.ini` une fois le jeu fermé. Les réglages prennent effet au prochain lancement.

```ini
[MakeWay]
Enabled=1
TrafficPriority=1
Diagnostics=0
```

- `Enabled=0` désactive MakeWay.
- `TrafficPriority=0` conserve le fonctionnement habituel du klaxon partout.
- `Diagnostics=1` signale aussi les cas où le klaxon reste inactif et consigne plus souvent les motifs de refus liés à la route.

## Vérification et désinstallation

Cherchez `MakeWay 1.0.1: ready` dans `Vise.log` ou `ViceHook.log`. En cas de problème, vérifiez la version du jeu, les deux premiers réglages du fichier INI et l’emplacement des fichiers. Relancez le jeu après avoir remplacé le fichier ASI.

- `driver horn inactive` signifie que le mod n’a pas détecté votre klaxon. C’est normal si vous utilisez uniquement le nitro.
- `ordinary road or exit` indique que le tronçon ne convient pas. Essayez sur la chaussée principale, à distance des sorties.
- `highway priority on, AI flag confirmed` confirme que le jeu a accepté la demande. Observez les véhicules devant vous pour voir leur réaction.
- `priority off` indique la durée de la demande et la raison de son arrêt.

Pour désinstaller le mod, fermez le jeu et supprimez uniquement `MakeWay.asi` et `MakeWay.ini`.

## Crédits

Mod indépendant de **banane-dev**. La couverture et le guide associent des captures en jeu à des icônes générées par IA. Le jeu, le lanceur et le chargeur de mods sont nécessaires séparément. [Crédits et licences](../NOTICES.txt)

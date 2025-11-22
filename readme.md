# Jeu d'échecs

## Utilisation
* `make` à la racine du projet, puis `bin/echecs`
* pour l'affichage en pixelart (voir la partie Affichage), utilisez la commande `bin/echecs pixelart`. Notez que mon programme est prévu pour fonctionner avec un gnome-terminal. Je me doute que vous n'avez pas le meme terminal. Dans le fichier main.c, vous pourrez voir une ébauche de tentative de récupération de l'exécutable du terminal (la piste des variables d'environnement `$TERM` n'ayant pas aboutie)

  Pour faire fonctionner avec _votre_ terminal, il suffit de changer la ligne 91 de jeu.cpp, la commande execlp, pour y mettre votre terminal, et éventuellement adapter les arguments de zoom et d'exécution de mon programme. Pour moi, la commande à exécuter en bash est 
  ```bash
  gnome-terminal --window --zoom=0.3 --geometry=288x145+0+0 -- argv[0] FILS_ECHIQUIER
  
  où argv[0] contient mon exécutable du jeu d'échec
  ```
  Au cas où ça ne fonctionnerait pas, voici un aperçu :
  ![./resources/aperçu.png](./resources/apercu.png)
* dans tout les cas, la version classique, sans pixelart est fonctionnelle

## Structure générale du programme

Le programme contient les classes suivantes : (chacunes dans leurs fichiers .h respectifs)
* Jeu
* Echiquier
* Piece
  * Tour
  * Cavalier
  * Roi
  * Pion
  * Fou

L'idée est que, dans le main, l'utilisateur n'inclus que `jeu.h`, et n'a qu'à créer une instance de Jeu pour lancer une partie : tout le traitement des entrées/sorties est fait dans les classes

Le Jeu contient un Echiquier, qui lui même contient toutes les Pieces.

La logique du jeu d'échec (les règles de déplacement, les vérifications de mat etc.) se fait dans l'objet Jeu.

L'échiquier ne fait que le "stockage" des pièces : il ne contient qu'un tableau de 8x8 pièces, ainsi que des fonctions de déplacement (sans vérification), de création, de suppression, et d'accès à des informations sur les pièces. \
Il contient aussi toutes les fonctions d'affichage.

Les pièces contiennent : 
* leur type, couleur, représentation graphique (selon l'affichage, voir la partie "Affichage")
* une fonction (Piece::mvt_possible) pour vérifier qu'un mouvement est légal _du point de vue de la liberté de mouvement_ (par exemple, en diagonale uniquement pour les Fous)
* un "état", qui n'est utile que pour les Tours, Pions et Roi, pour les vérifications de prise en passant et du premier mouvement pour les Pions, et de roque pour les Tours et le Roi.

Contrairement à ce qui est proposé, mes pièces ne contiennent pas leur position sur l'échiquier, car je ne trouve pas logique qu'une pièce contienne sa position, dans la mesure où celle ci dépend de l'échiquier... \
Pour cette raison, l'Echiquier ne contient pas de liste de pièce blanches et noires, mais contient simplement un tableau de 8x8 pièces.


## Affichage

Il y a deux affichages disponibles pour mon jeu d'échec :

* Affichage classique
  C'est l'affichage en ascii-art, classique, presque non modifié par rapport à la version proposée dans l'énoncé.

* Affichage en pixel art
  Celui là est un peu plus original. Il se sert de caractères spéciaux ANSI pour gérer de la couleur, et fait un affichage du jeu dans une fenêtre séparée. Le gros paragraphe qui suit est une rapide explication du fonctionnement.

  Les "textures" des différentes pièces se trouvent dans le dossier resources. Ce dossier contient des fichiers .png, à partir desquels ont été générés des fichiers (même noms, sans extension), qui sont directement affichables dans le terminal (tant que celui ci supporte les caractères ANSI de controle). Par exemple, vous pouvez essayer la commande `cat bQ_b`, qui devrait afficher la Reine noire, sur une case orange.

  Cet affichage se faisant dans une autre fenêtre, la manière dont je gère cela est en fait via deux tubes, qui font communiquer 2 instances séparées de mon programme. La première instance est en fait exactement similaire à celle de l'affichage classique, sauf que l'affichage y est désactivé. La seconde instance est créée automatiquement, et dans celle ci, seul l'affichage se fera (sans aucune logique/entrée-sortie). 

  J'ai aussi retardé la fermeture du programme de une minute après la fin de la partie, car lorsque le programme se termine, la fenêtre d'affichage se ferme. Le programme peut être fermé à tout momemt avec `Ctrl+C`. 

  Je me suis arrangé pour que tout soit autant que possible "invisible" à l'utilisateur, qui devra simplement exécuter le programme avec l'argument `pixelart` pour choisir cet affichage.
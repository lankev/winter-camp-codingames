Enoncé

&#x20;	Goal

Récupérez de l'énergie pour faire grandir vos robot-serpents et assurez-vous d'avoir les plus long robots en fin de jeu.

&#x20;	Règles

Le jeu se joue sur une grille.



Chaque joueur contrôle une équipe de snakebots. À chaque tour, les snakebots se déplacent simultanément selon les commandes des joueurs.



🗺️ Carte

La grille est vue de côté et est composée de plateformes. Les plateformes sont des cases infranchissables.



Chaque case de la grille peut contenir du vide, une plateforme, un segment du corps d’un snakebot ou de l’énergie.



🐍 Snakebot

Les snakebots sont constitués de plusieurs parties de corps adjacentes occupant chacune une cellule. La première cellule est leur tête.



Les snakebots sont affectés par la gravité. Cela signifie qu’au moins une partie du corps doit se trouver au-dessus de quelque chose de solide, sinon ils vont tomber.



Les autres snakebots sont considérés comme solides, tout comme les plateformes et l’énergie .



↪️ Déplacement

Les snakebots sont en mouvement permanent et, à chaque tour, continuent dans la dernière direction qu’ils suivaient, sauf si le joueur leur donne une nouvelle direction.



La direction initiale est vers le haut.



Lors d’un déplacement, un snakebot avance sa tête dans la direction à laquelle il fait face, et le reste de son corps le suit.



Cas 1 : Si la cellule dans laquelle la tête du snakebot s’est déplacée contient une plateforme ou une autre partie de corps, la tête du snakebot est détruite et la partie suivante de son corps devient la nouvelle tête. Cela ne se produit que s’il reste au moins trois parties. Sinon, le snakebot entier est supprimé.



Cas 2 : Si la cellule dans laquelle le snakebot s’est déplacé contient de l’énergie, le snakebot va la manger. Cela a deux effets :



Le snakebot grandit : une nouvelle partie du corps apparaît à l’extrémité de son corps.

L'énergie disparait et cette cellule n’est plus considérée comme solide.

Ces collisions sont résolues simultanément pour tous les snakebots.



Cas spécial : Si plusieurs têtes de snakebots entrent en collision sur une cellule contenant de l’énergie, cette énergie est considérée comme mangée par chacun des snakebots !



Une fois les déplacements et suppressions résolus, tous les snakebots tombent vers le bas jusqu’à ce qu’une partie de leur corps repose sur quelque chose de solide.



Il est possible d’étendre votre snakebot au-delà des limites de la grille. Mais tomber hors de la zone de jeu entraînera la suppression du snakebot.



🎬 Actions

À chaque tour, les joueurs doivent fournir au moins une action sur la sortie standard.



Les actions doivent être séparées par un point-virgule ; et être l’une des suivantes.



Commandes pour déplacer le snakebot d’identifiant id :

id UP : donne la direction UP au snakebot (x,y)=(0,-1).

id DOWN : donne la direction DOWN au snakebot (x,y)=(0,1).

id LEFT : donne la direction LEFT au snakebot (x,y)=(-1,0).

id RIGHT : donne la direction RIGHT au snakebot (x,y)=(1,0).

Toute action de déplacement peut être suivie d’un texte qui sera affiché au-dessus du snakebot concerné à des fins de débogage.



Commandes spéciales :



MARK x y : place un marqueur aux coordonnées spécifiées. Les marqueurs sont visibles dans le viewer à des fins de débogage.

WAIT : ne rien faire.



⛔ Fin de partie

La partie se termine si l’une des conditions suivantes est vraie à la fin d’un tour :

Tous les snakebots d’un joueur ont été supprimés.

Il ne reste plus d’énergie à manger.

200 tours se sont écoulés.



Conditions de victoire

Avoir plus de parties de corps au total sur l’ensemble de vos snakebots que votre adversaire à la fin de la partie.

Conditions de défaite

Votre programme ne fournit pas de commande dans le temps imparti ou l’une des commandes est invalide.



&#x20;	Détails techniques

Le code source de ce jeu sera publié sur ce dépôt GitHub.

🐞 Conseils de débogage

L'action MARK x y permet d'afficher jusqu'à 4 marqueurs par tour dans le viewer.

Survolez la grille pour voir des informations supplémentaires sur la cellule sous votre curseur.

Appuyez sur l’icône d’engrenage du viewer pour accéder à des options d’affichage supplémentaires.

Utilisez le clavier pour contrôler l’action : espace pour lire/pause, flèches pour avancer image par image.


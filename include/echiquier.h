#pragma once

#include "piece.h"
#include <string>
#include <array>
#include <vector>
#include <fstream>

class Echiquier {
    public:

        /// pipes pour faire fonctionner le pixelart
        static std::string pipe_vers_affichage;
        /// pipes pour faire fonctionner le pixelart
        static std::string pipe_vers_controleur;
        /** @brief 
            @param etat_init représentation canonique de l'état à charger au début
            @param display_type 0 pour affichage console en ascii classique \n
                           1 pour affichage en pixel art \n
                           42 qui est utilisé en interne pour le pixel art \n
        */
        Echiquier(
            int display_type=0,
            std::string etat_init=",,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,"
                  );

        ~Echiquier();

        /** @brief
         * remplace le pointeur dans la case xf,yf
         * par le pointeur dans la case xi,yi
         * et met nullptr dans xi,yi \n
         * 
         * aucune vérification, on écrase ce qu'il y avait avant
         * à part qu'on est bien dans l'échiquier
         * (si on y est pas, il ne se passe rien )
         */
        void deplace(int xi, int yi, int xf, int yf);

        /** @brief
         * affiche le plateau \n
         * l'affichage est adapté selon m_display_type
         */
        void affiche();

        /** @brief
        surligne en vert (par défaut) la case donnée \n
        le code est l'un des code ANSI de surlignage
        donc entre 40 et 47 ou entre 100 et 107 
        */
        void highlight(int x, int y, int color_code=42);
        /// surcharge  qui accepte une piece du type "a1"
        void highlight(std::string piece, int color_code=42);

        /** @brief
         * modifie l'échiquier pour qu'il contienne l'état (canonique)
         * donné en argument \n
         * en pratique, décharge toutes les pièces,
         * et recharge celles voulues
         */
        void load_repr_cano(std::string repr);

        /** @brief
         * supprime toutes les pièces présentes sur l'échiquier
         */
        void vider();

        /// renvoie la représentation canonique de l'état actuel
        std::string get_repr_cano();

        /** @brief
        remplace le pointeur de pièce d'une des cases \n
        écrase le pointeur de l'ancienne pièce
        */
       void set_piece(int x, int y, Piece* piece);

        /** @brief
         * renvois la texture utilisée par la pièce donnée en argument
         * color,bg \in {0,1} avec 0=blanc, 1=noir
         * 
         * \par type = 
         *       "P"/"Pion" \n
         *       "R"/"Tour" \n
         *       "N"/"Cavalier" \n
         *       "K"/"Roi"  \n
         *       "Q"/"Dame" \n
         *       "B"/"Fou" \n
         *       "X"/"Empty" (pour les cases vides)
         * \endparblock \n
         *       et pour les bords du plateau : \n
         *       "a","b","c","d","e","f","g","h" les lettres \n
         *       "1","2","3","4","5","6","7","8" les chiffres \n
         *       " "/"0" : pour la case vide en haut à gauche \n
         * (attention aux majuscules/minuscules)
         **/
        std::array<std::string,16> get_texture(std::string type="P", int bg=0);






        // ---- spécifique afficheur pixel art
        /** @brief
        la boucle principale de l'afficheur. \n
        on le place ici pour réduire un maximum le code dans le main
        puisque dans l'idéal, tout ça devrait être caché à l'utilisateur
        */
        static void afficheur_pixelart();


        /// accès à la pièce sur la case donnée
        /// renvois nullptr si la case est vide
        Piece* get_piece(int x, int y);
        /// surcharge pour accéder par position canonique
        Piece* get_piece(std::string pos);

    protected:
        // affichage classique
        /// cases rectangulaires
        void affiche_classique();
        /// cases carrées
        void affiche_classique_2();

        /** @brief affichage pixel art \n
        les "sprites" sont généré par un petit soft que j'ai écrit en C \n
        à partir de fichiers png contenant les pixel art \n

        source des pixels art des pièces 
        https://www.deviantart.com/isimp4aerith/art/Pixel-Chess-Pieces-890601559
        */
        void affiche_pixel_art();

        /// surlignage classique rectangle
        void highlight_classique(int x, int y, int color_code);
        /// surlignage classique carre
        void highlight_classique_2(int x, int y, int color_code);
        /// surlignage pixelart
        void highlight_pixel_art(int x, int y, int color_code);




        /// stocke l'état de l'échiquier \n
        /// nullptr si case vide
        std::array<std::array<Piece*, 8>, 8> m_pieces;

        /// stocke l'état de l'échiquier sous forme canonique
        std::string m_repr_cano;

        /// 0  : classique \n
        /// 1  : pixel art - controle \n
        /// 42 : pixel art - affichage \n
        int m_display_type;



        /** @brief
        contient les textures des caractères 1-8 A-H \n
        0    = vide \n
        1-8  = 1-8 \n
        9-16 = A-H \n
        17   = uni blanc \n
        18   = uni orange
        */
        std::array<std::array<std::string,16>,19> m_texture;


};







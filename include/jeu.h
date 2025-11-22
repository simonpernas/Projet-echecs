#pragma once

#include <iostream>
#include <string>
#include <vector>
#include "echiquier.h"

class Jeu {
    public:
        enum ErrorCode {
            /// pas d'erreur
            NO_ERROR,
            /// sortie de plateau / caractères invalides
            BAD_MOVE,
            /// pas de pièce sur la case de départ              
            NO_PIECE_ON_START,
            /// le mouvement est illégal pour la pièce (diagonale pour les fous, etc)
            ILLEGAL_MOVE_FOR_PIECE,
            /// le mouvement fait passer au dessus d'un allié
            ILLEGAL_JUMP,
            /// le joueur sera en échec après son coup
            CHECK_AFTER_MOVE,
            /// le roque n'est pas authorisé
            ILLEGAL_CASTLING,
            /// le pion a essayé de manger devant lui
            PAWN_EATS_FORWARD,
            /// le pion veut aller en diagonale sans prendre
            PAWN_DIAGONAL_WITHOUT_EAT,
            /// le joueur essaye de s'auto prendre
            SELF_EAT,
            /// le joueur bouge une piece qui n'est pas de sa couleur 
            NOT_YOUR_PIECE         
        };
        /// les pipes pour faire fonctioner le pixelart (voir readme.md)
        static std::string pipe_vers_affichage;
        /// les pipes pour faire fonctioner le pixelart (voir readme.md)
        static std::string pipe_vers_controleur;

        /** @brief
        \par displaystyle : 
                       0 = affichage "classique", dans la console
                       1 = affichage en pixel art, dans une nouvelle fenetre
        \endparblock
        \par etat_init :
                "default" = position de départ classique
                sinon, l'argument est traité comme une représentation canonique
        \endparblock
        */
        Jeu(int display_style=0, std::string etat_init = "wR,wN,wB,wQ,wK,wB,wN,wR,wP,wP,wP,wP,wP,wP,wP,wP,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,bP,bP,bP,bP,bP,bP,bP,bP,bR,bN,bB,bQ,bK,bB,bN,bR,");
       
        
        /** @brief
        Surcharge du constructeur, pour prendre en argument
        les arguments donnés en ligne de commande
        (et donc gérer automatiquement le coup du pixelart etc)
        */
        Jeu(int argc, char* argv[], std::string etat_init="wR,wN,wB,wQ,wK,wB,wN,wR,wP,wP,wP,wP,wP,wP,wP,wP,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,bP,bP,bP,bP,bP,bP,bP,bP,bR,bN,bB,bQ,bK,bB,bN,bR,");
        
        
        ~Jeu();


        /// renvois le message en clair associé à un ErrorCode
        std::string translate_error_code_move(Jeu::ErrorCode code=NO_ERROR);


    protected:
        /// renvois la ligne et la colonne à partir d'une position
        /// en notation algébrique \n
        /// renvois {-1,-1} si mvt.length() != 2
        std::array<int,2> convert_from_algebric(std::string mvt);

        /** @brief
        La main loop pour l'affichage en pixelart \n
        C'est ce qui est exécuté du coté de la fenetre d'affichage
        */
        static void instance_pixel_art(std::string etat_init);


        /** @brief
            traiter une commande \n
            @return true si le jeu continue,
            false si le jeu s'arrete (victoire / égalité)
        */
        bool traiter_msg(std::string msg);

        /** @brief
         * prend un mouvement en notation standard (exemple: a2a3) \n
         * do_prom effectue ou non les promotions \n
         *    par défaut ça fait la promotion si besoin; \n
         *    quand c'est utilisé pour le test de l'échec, on ne fait pas la promotion (pas besoin) \n
         * @return un code d'erreur (NO_ERROR si tout est bon)
         */
        ErrorCode deplace(std::string mvt, bool do_prom=true);


        /** @brief
        fonction regroupant tout les tests, pour savoir si un mouvement
        est permis ou non, vu l'état actuel du plateau
        @return un ErrorCode
        */
        ErrorCode mvt_valide(int xi, int yi, int xf, int yf, bool pour_verif_echec=false);
        /// surcharge pour accepter un mouvement en notation algébrique
        ErrorCode mvt_valide(std::string mvt, bool pour_verif_echec=false);

        /// verification qu'un mouvement ne saute pas au dessus d'une case occupée
        bool verif_pas_de_saut(int xi, int yi, int xf, int yf);

        /** @brief
        fonction qui dit si dans l'état actuel du plateau, le roi demandé
        est en echec \n
        vrai si echec \n
        faux sinon
        */
        bool situation_echec(Color couleur);

        /** @brief
        est-ce que le joueur actuel a ne serait-ce qu'un coup qui ne le 
        met pas en échec ?
        */
        bool situation_pat();

        /** @brief
        renvois true si le mouvement met en échec le joueur pour qui c'est le tour
        (selon m_akidjouer)
        */
        bool mvt_cause_echec(int col_dep, int ligne_dep, int col_arr, int ligne_arr);
        bool mvt_cause_echec(std::string mvt);


        /** @brief
        Retourne un tableau contenant les cases accessibles depuis la pièce
        présente en x,y \n
        @param pour_verif_echec : si true, désactive certaines vérifications
        @param show : true/false si on veut afficher (en vert) les cases accessibles
        */
        std::vector<std::pair<int,int>> get_accessible(int x, int y, bool pour_verif_echec, bool show=false);

        /** @brief
        renvois true si la case indiquée est accessible par le joueur demandé
        false sinon
        */
        bool est_accessible_par(int x, int y, Color c);

        /** @brief
        après qu'un coup soit joué (et accepté en terme de légalité),
        demande au joueur en quelle piece promouvoir le pion, s'il y a lieu
        */
        void gestion_promotion(int x, int y);

        /// fait le petit roque pour le joueur dont c'est le tour,
        /// si c'est possible
        ErrorCode gestion_petit_roque();
        /// fait le grand roque pour le joueur dont c'est le tour,
        /// si c'est possible
        ErrorCode gestion_grand_roque();


        /// handler de ctrl+c
        static void handler_sg(int sg);

        /// l'échiquier du jeu
        Echiquier m_e;

        /// stocke la couleur du joueur dont c'est le tour
        Color m_akidjouer=white;     

        /// 0  : classique \n
        /// 1  : pixel art - controle \n
        /// 42 : pixel art - affichage \n
        int m_display_type;

        /// stockage pour la prise en passant
        int m_col_en_passant_possible;

        /// contient la case d'un pion qui va être promu \n
        /// si -1,-1, il n'y a pas de promotion
        std::array<int,2> m_promotion = {-1,-1}; 

        /// la dernière pièce qui a été jouée
        Piece* m_last_played;


        /** @brief
        lit (attend) un message et le renvois \n
        gère automatiquement selon qu'on est coté controleur ou afficheur \n
        évidemment, il vaut mieux pas appeler ça si on est pas en pixelart \n
        s'il y a plusieurs messages en attente, les renvois tous (d'où le vector) \n
        */
        std::vector<std::string> read_msg();
        /** @brief
        envois un message \n
        gère automatiquement selon qu'on est coté controleur ou afficheur
        */
        void send_msg(std::string msg);

        /// les pipes pour communiquer entre le controleur et l'affichage
        int vers_affichage;
        /// les pipes pour communiquer entre le controleur et l'affichage
        int vers_controleur;

};
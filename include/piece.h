#pragma once

#include <string>
#include <array>

enum Color {
    white,
    black,
    no_color
};

class Piece {
    public:
        /** @brief
        \par type :
               P = Pion \n 
               R = Tour \n
               N = Cavalier \n
               B = Fou \n
               K = Roi \n
               Q = Dame \n
               U = Unknown (non utilisé en théorie) \n
               \endparblock
        \par couleur :
                  0 = blanc \n
                  1 = noir \n
                  \endparblock
        */
        Piece(std::string type="U", Color couleur=white);
        Piece(char type='U', Color couleur=white);
        virtual ~Piece();

        /// renvoie le string utilisé pour afficher la piece
        std::string get_repr();

        /// renvois P, R, Q, K, N, B selon la piece
        std::string get_type();

        /** @brief
        renvois la texture 16x16 de la pièce (pour affichage pixel art)
        @param bg = la couleur de la case en fond
        */
        std::array<std::string,16> get_texture(Color bg=white);
        
        /** @brief
        charge la texture donnée en argument
        */
        void load_texture();
        
        /// renvois la couleur de la piece
        Color get_color();

        /// (re)définis ce par quoi
        void set_repr(std::string new_repr);

        /// donne la validité géométrique d'un mouvement \n
        /// par exemple, en diagonale uniquement pour un Fou
        virtual bool mvt_possible(int xi, int yi, int xf, int yf);

        /// récupère l'état d'une piece \n
        /// voir les valeurs possibles dans chaque sousclasses 
        virtual int get_etat();
        /// définis l'état d'une piece
        virtual void set_etat(int etat=0);

        /// renvois une copie de la pièce,
        /// créée avec new (pensez à la delete)
        Piece* copy();

    protected:
        /* @brief
        Les pions, les tours et le roi ont besoin d'une aaa"mémoire"
        de leur mouvements, pour leurs possibilités de mouvements
        */
        int m_etat;

        /// le type (P,Q,K etc) de la piece
        std::string m_type;

        /// couleur de la piece
        Color m_couleur;

        /// représentation de la pièce en un caractère
        std::string m_repr;

        /** @brief
        représentation de la pièce en texture 16x16 \n
        en fait 2 textures : \n
        une sur fond blanc \n
        une sur fond "noir" (orange)
        */
        std::array<std::string,16> m_texture_black_bg;
        std::array<std::string,16> m_texture_white_bg;

};


class Pion : public Piece {
    public:
        Pion(Color couleur=white);
        ~Pion();

        /** @brief
        0 : le pion n'a pas encore bougé \n
            > il ne peut pas se faire prendre en passant \n
            > le pion peut avancer de deux cases \n
        1 : le dernier coup du pion a été d'avancer de deux cases \n
            attention cet état ne reste que pour le prochain coup de
            l'équipe ennemie \n
            > il peut se faire prendre en passant \n
            > il ne peut plus avancer que d'une case à la fois \n
        2 : le reste \n
            > pas de prise en passant \n
            > pas de double avance
        */
        void set_etat(int etat);

        bool mvt_possible(int xi, int yi, int xf, int yf);

    protected:
};

class Tour : public Piece {
    public:
        Tour(Color couleur=white);
        ~Tour();

        /** @brief
        0 : la tour n'a pas bougé \n
        1 : la tour a bougé (donc plus de roque avec cette tour)
        */
        void set_etat(int etat);

        bool mvt_possible(int xi, int yi, int xf, int yf);
    protected:
};

class Fou : public Piece {
    public:
        Fou(Color couleur=white);
        ~Fou();

        bool mvt_possible(int xi, int yi, int xf, int yf);
};

class Cavalier : public Piece {
    public:
        Cavalier(Color couleur=white);
        ~Cavalier();

        bool mvt_possible(int xi, int yi, int xf, int yf);
};

class Roi : public Piece {
    public:
        Roi(Color couleur=white);
        ~Roi();

        /** @brief
        0 : le roi n'a pas bougé \n
        1 : le roi a bougé (donc plus de roque autorisé)
        */
        void set_etat(int etat);

        bool mvt_possible(int xi, int yi, int xf, int yf);
};

class Dame : public Piece {
    public:
        Dame(Color couleur=white);
        ~Dame();

        bool mvt_possible(int xi, int yi, int xf, int yf);
};
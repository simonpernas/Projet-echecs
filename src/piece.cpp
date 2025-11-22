#include "piece.h"
#include <iostream>
#include <fstream>

using namespace std;

#define PATH_RESOURCE "./resources/"


Piece::Piece(string type, Color couleur): m_type(type), m_couleur(couleur) {
    m_repr = "?";
    m_etat=0;
    load_texture();
}
Piece::Piece(char type, Color couleur): m_couleur(couleur) {
    string s;
    s = type;
    m_type = s;
    m_repr = "U";
    m_etat=0;
    load_texture();
}

void Piece::load_texture() {
    string path_black_bg(PATH_RESOURCE);
    path_black_bg += m_couleur == white ? "w" : "b";
    path_black_bg += m_type;
    path_black_bg += "_b";
    string path_white_bg(PATH_RESOURCE);
    path_white_bg += m_couleur == white ? "w" : "b";
    path_white_bg += m_type;
    path_white_bg += "_w";

    ifstream file_black_bg(path_black_bg);
    // cout << path_black_bg << " : " << endl;
    for(int line=0;line<16;line++) {
        getline(file_black_bg, m_texture_black_bg[line]);
        // cout << m_texture_black_bg[line] << endl;
    }
    file_black_bg.close();

    ifstream file_white_bg(path_white_bg);
    // cout << path << " : " << endl;
    for(int line=0;line<16;line++) {
        getline(file_white_bg, m_texture_white_bg[line]);
    }
    file_white_bg.close();
}

Piece::~Piece() {

}

string Piece::get_type() {
    return m_type;
}
string Piece::get_repr() {
    return m_repr;
}
void Piece::set_repr(std::string new_repr) {
    m_repr = new_repr;
}

Color Piece::get_color() {
    return m_couleur;
}


bool Piece::mvt_possible(int xi, int yi, int xf, int yf) {
    // cout << "Piece.mvt_possible" << endl;
    // de base , on vérifie juste que le mouvement ne sort pas du plateau
    // et que la case de départ est différente de la case d'arrivée
    // c'est la seule chose commune à toute les pièces
    if(xf<0 || xf>7 || yf<0 || yf>7) {
        return false;
    }
    return (xi != xf) || (yi != yf);
}


int Piece::get_etat() {
    return m_etat;
}
void Piece::set_etat(int etat) {
    m_etat = etat;
}

array<string,16> Piece::get_texture(Color bg) {
    if(bg==white) {
        return m_texture_white_bg;
    }
    return m_texture_black_bg;
}

Piece* Piece::copy() {
    Piece* p = new Piece(get_type(), get_color());
    p->m_etat = m_etat;
    p->m_repr = m_repr;
    for(int i=0;i<16;i++) {
        p->m_texture_black_bg[i] = m_texture_black_bg[i];
        p->m_texture_white_bg[i] = m_texture_white_bg[i];
    }
    return p;
}

// --------------------------------------------------------------
// Pion
Pion::Pion(Color couleur) : Piece("P",couleur) {
    m_etat = 0;
    m_repr = "♟";
}
Pion::~Pion() {}

bool Pion::mvt_possible(int xi, int yi, int xf, int yf) {
    // cout << "Pion.mvt_possible" << endl;
    if( ! Piece::mvt_possible(xi,yi,xf,yf)) {
        return false;
    }
    // le pion est la seule piece directionnelle, donc on doit séparer la vérif pour les pieces noir/blanches
    if(m_couleur == white) {
        if(yf <= yi) { // le pion ne peut pas reculer
            return false;
        }
        if(xi == xf) {
            if(yf == yi+1) { // on peut toujours avancer de 1
                return true;
            }
            if(yf == yi+2) { // on peut avancer de 2 seulement si on a jamais bougé
                return m_etat == 0;
            }
        }
        if(xf == xi-1 || xf == xi+1) { // prise (on ne vérifie pas ici qu'il y a quelquechose à prendre)
            return yf == yi+1;
        }

        return false;
    }
    // le else est inutile, mais c'est pour la symétrie
    else {
        if(yf >= yi) { // le pion ne peut pas reculer
            return false;
        }
        if(xi == xf) {
            if(yf == yi-1) { // on peut toujours avancer de 1
                return true;
            }
            if(yf == yi-2) { // on peut avancer de 2 seulement si on a jamais bougé
                return m_etat == 0;
            }
        }
        if(xf == xi-1 || xf == xi+1) { // prise (on ne vérifie pas ici qu'il y a quelquechose à prendre)
            return yf == yi-1;
        }
        return false;
    }
}

void Pion::set_etat(int etat) {
    if(etat <0 || etat>2) {
        m_etat = 2;
    }
    else {
        m_etat = etat;
    }
}


// --------------------------------------------------------------
// Tour
Tour::Tour(Color couleur) : Piece("R",couleur) {
    m_etat = 0;
    m_repr = "♜";
}
Tour::~Tour() {}

void Tour::set_etat(int etat) {
    if(etat != 0 && etat != 1) {
        m_etat = 1;
    }
    else {
        m_etat = etat;
    }
}

bool Tour::mvt_possible(int xi, int yi, int xf, int yf) {
    if( ! Piece::mvt_possible(xi,yi,xf,yf)) {
        return false;
    }
    return (xi != xf) ^ (yi != yf); 
}
// --------------------------------------------------------------
// Fou
Fou::Fou(Color couleur) : Piece("B",couleur) {
    m_repr = "♝";
}
Fou::~Fou() {}

bool Fou::mvt_possible(int xi, int yi, int xf, int yf) {
    if( ! Piece::mvt_possible(xi,yi,xf,yf)) {
        return false;
    }
    return (yf == yi + (xf-xi)) || (yf == yi - (xf-xi));
}

// --------------------------------------------------------------
// Cavalier
Cavalier::Cavalier(Color couleur) : Piece("N",couleur) {
    m_repr = "♞";
}
Cavalier::~Cavalier() {}

bool Cavalier::mvt_possible(int xi, int yi, int xf, int yf) {
    if( ! Piece::mvt_possible(xi,yi,xf,yf)) {
        return false;
    }
    return (abs(xf-xi)==2 && abs(yf-yi)==1) || (abs(xf-xi)==1 && abs(yf-yi)==2);
}


// --------------------------------------------------------------
// Roi
Roi::Roi(Color couleur) : Piece("K",couleur) {
    m_repr = "♚";
}
Roi::~Roi() {}

bool Roi::mvt_possible(int xi, int yi, int xf, int yf) {
    if( ! Piece::mvt_possible(xi,yi,xf,yf)) {
        return false;
    }
    return abs(xf-xi) <= 1 && abs(yf-yi) <= 1;
}

void Roi::set_etat(int etat) {
    if(etat != 0 && etat != 1) {
        m_etat = 1;
    }
    else {
        m_etat = etat;
    }
}


// --------------------------------------------------------------
// Dame
Dame::Dame(Color couleur) : Piece("Q",couleur) {
    m_repr = "♛";
}
Dame::~Dame() {}

bool Dame::mvt_possible(int xi, int yi, int xf, int yf) {
    if( ! Piece::mvt_possible(xi,yi,xf,yf)) {
        return false;
    }
    return ((xi != xf) ^ (yi != yf)) || (yf == yi + (xf-xi)) || (yf == yi - (xf-xi));
}





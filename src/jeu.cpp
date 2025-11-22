#include "jeu.h"
#include <regex>


// uniquement pour la gestion de deux fenetres
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <stdlib.h>
// -----------

int msleep(long msec); // définie dans echiquier

using std::cout;
using std::cerr;
using std::cin;
using std::endl;
using std::string;
using std::vector;
using std::array;
using std::pair;
using std::regex;
using std::regex_match;

bool saisie_correcte_petitroque(const string& cmd);
bool saisie_correcte_grandroque(const string& cmd);

string Jeu::pipe_vers_affichage = "/tmp/pipe_vers_echiquier";
string Jeu::pipe_vers_controleur = "/tmp/pipe_vers_controleur";

Jeu* ref_jeu_pour_handler;

void Jeu::handler_sg(int sg) {
    (void)sg;
    cout << endl;
    cout << "Vous avez fait Ctrl+C !" << endl;
    cout << "situation finale : " << endl <<
    ref_jeu_pour_handler->m_e.get_repr_cano() << endl;
    ref_jeu_pour_handler->traiter_msg("/quit");
    ref_jeu_pour_handler->m_e.vider();
    exit(0);
}


Jeu::Jeu(int display_style, string etat_init) : m_display_type(display_style) {

    ref_jeu_pour_handler = this;

    m_last_played = nullptr;
    m_col_en_passant_possible = -1;

    // m_e.vider();
    m_e = Echiquier(42, etat_init);
    
}

Jeu::Jeu(int argc, char* argv[], string etat_init) {
    
    ref_jeu_pour_handler = this;


    m_last_played = nullptr;
    m_col_en_passant_possible = -1;

    m_display_type = 0;
    if(argc >=2 && strcmp(argv[1], "pixelart") == 0) {
        cout << "affichage pixel art !" << endl << 
                "ecrivez vos commandes ici, et observez la magie dans la fenetre qui vient de s'ouvrir" << endl;
        m_display_type=1;

        // pipes + création de la fenetre échiquier
        // en pratique on créé une nouvelle instance du programme,
        // mais qui ne contiendra qu'un objet Echiquier qui sera
        // là seulement pour l'affichage 
        // la logique de si un mouvement est valide ou non sera
        // toujorus fait sur un échiquier local
        mkfifo(Echiquier::pipe_vers_affichage.c_str(), 0666);
        mkfifo(Echiquier::pipe_vers_controleur.c_str(), 0666);
        switch(fork()) {
            case -1:
                cerr << "erreur fork" << endl;
                exit(1);
            case 0: // echiquier
                // https://stackoverflow.com/questions/10668958/opening-a-console-from-app
                execlp("gnome-terminal", "gnome-terminal", "--window", "--zoom=0.3", "--geometry=288x145+0+0", "--", argv[0], "FILS_ECHIQUIER", NULL );
                // VOTRE NOM DE TERMINAL, JUSTE ICI
                // execlp("gnome-terminal", "gnome-terminal", "--window", "--zoom=1", "--geometry=80x40+0+0", "--", argv[0], "FILS_ECHIQUIER", NULL );
                exit(0);
            default:
                break;
        }
        vers_affichage = open(Jeu::pipe_vers_affichage.c_str(),O_WRONLY);
        vers_controleur = open(Jeu::pipe_vers_controleur.c_str(),O_RDONLY);
        // cout << "ok." << endl;
    }

    if(argc >= 2 && strcmp(argv[1], "FILS_ECHIQUIER") == 0) {
        cout << "lancement afficheur " << endl;
        // Echiquier::afficheur_pixelart();
        // Echiquier e(42, etat_init);
        Jeu::instance_pixel_art(etat_init);
        exit(0);
    }
    
    // gérer le Ctrl+C
    struct sigaction s;
    memset(&s,0,sizeof(s));
    s.sa_handler = handler_sg;
    sigaction(SIGINT, &s, NULL);
    

    // Echiquier m_e(m_display_type==1?1:0, etat_init);
    m_e = Echiquier(m_display_type==1?1:0, etat_init);

    m_e.load_repr_cano(etat_init);

    // e = Echiquier(pixel_art?1:0);
    m_e.affiche();

    string mvt = "";

    bool continuer = true;
    while(continuer && getline(cin, mvt)) {
        continuer = traiter_msg(mvt);
        // msleep(200);
    }


    if(m_display_type == 1) {
        cout << "Le programme va se fermer dans \x1b[41m\x1b[1m1 minute\x1b[0m." << endl <<
        "Faites Ctrl+C pour arreter avant" << 
        "(c'est pour éviter de fermer la fenetre de l'échiquier trop tôt)" << endl;
        cout.flush();
        msleep(1000*60);
    }    
    
    send_msg("fermetoistpmerci");
    // traiter_msg("/quit");


    cout << "position finale : " << endl;
    cout << m_e.get_repr_cano() << endl;
}

Jeu::~Jeu() {
    if(m_display_type != 0) {
        // vers_affichage.close();
        // vers_controleur.close();
        close(vers_affichage);
        close(vers_controleur);
    }
}


void Jeu::instance_pixel_art(string etat_init) {

    Jeu jeu(42,etat_init);
    jeu.m_e.load_repr_cano(etat_init);

    jeu.m_e.affiche();
    jeu.vers_affichage = open(Jeu::pipe_vers_affichage.c_str(),O_RDONLY);
    jeu.vers_controleur = open(Jeu::pipe_vers_controleur.c_str(),O_WRONLY);
    // cout << "lancement fonction read_msg" << endl;
    vector<string> cmds = jeu.read_msg();
    // cout << "fonction read_msg terminée" << endl;

    string cmd = cmds[cmds.size()-1]; cmds.pop_back();
    while(cmd != "/quit") {
        jeu.traiter_msg(cmd);
        if(cmds.size() == 0) {
            cmds = jeu.read_msg();
        }
        cmd = cmds[cmds.size()-1]; cmds.pop_back();
    }
    cout << "fin !" << endl;
    msleep(300);

    cmds = jeu.read_msg();
    
}


bool Jeu::traiter_msg(string msg) {
    if(msg.length() == 0 || msg[0] == '#') {
        return true;
    }

    if(m_display_type == 1) { // pour pixelart
        send_msg(msg);
    }

    if(msg == "/quit") {
        return false;
    }

    // affiche tout les mouvements possibles de la case demandée
    if(msg.length() == 2) { 
        int col = msg[0] - 'a';
        int ligne = msg[1] - '1';
        get_accessible(col,ligne, false, true); // pas ignorer les échecs, afficher oui
    }

    // test echec (debug, il y a un test automatique après chaque coup)
    else if(msg == "ech" && m_display_type != 42) {
        cout << "test echec .." << endl;
        if(situation_echec(white)) {
            cout << "les blancs sont en échec !" << endl;
        }
        if(situation_echec(black)) {
            cout << "les noirs sont en échec !" << endl;
        }
        cout << "fin test" << endl;
    }
    // forcer l'affichage (debug)
    else if(msg == "aff") {
        // cout << "affichage" << endl;
        m_e.affiche();
    }
    // débug pour l'afficheur pixelart, pas utile
    else if(msg.substr(0,4) == "send") {
        // cout << "send " << msg.substr(5)<< endl;
        send_msg(msg.substr(5));
    }
    // petit roque (les roques sont traités séparément des coups classiques)
    else if(saisie_correcte_petitroque(msg)) {
        ErrorCode res = gestion_petit_roque();
        if(res != NO_ERROR && m_display_type != 42) {
            cout << Jeu::translate_error_code_move(res) << " (petit roque)" << endl;
        }
        else {
            m_akidjouer = m_akidjouer==white?black:white;
        }
    }
    // grand roque
    else if(saisie_correcte_grandroque(msg)) {
        ErrorCode res = gestion_grand_roque();
        if(res != NO_ERROR && m_display_type != 42) {
            cout << Jeu::translate_error_code_move(res) << " (grand roque)" << endl;
        }
        else {
            m_akidjouer = m_akidjouer==white?black:white;
        }
    }
    // un coup, simplement
    else {
        ErrorCode res = deplace(msg);
        if(res != NO_ERROR) {
            if(m_display_type != 42)
                cout << Jeu::translate_error_code_move(res) << endl;
        }
        else {
            m_akidjouer = m_akidjouer==white?black:white;
        }
    }
    if(situation_pat()) {
        if(situation_echec(m_akidjouer)) {
            // pat + echec = mat en somme
            cout << "Les " << 
            (m_akidjouer==white?string("Blancs"):string("Noirs")) <<
            " sont en échec et mat !" << endl;
        }
        else {
            // juste pat
            cout << "Pat ! égalité" << endl;
        }
        return false;
    }
    return true;
}


array<int,2> Jeu::convert_from_algebric(string mvt) {
    if(mvt.length() != 2) {
        return {-1,-1};
    }
    // array<int,2> ret;
    // ret[0] = mvt[0] - 'a';
    // ret[1] = mvt[1] - '1';
    return {mvt[0]-'a', mvt[1] - '1'};
}



bool Jeu::verif_pas_de_saut(int xi, int yi, int xf, int yf) {
    if(xi==xf) {
        int dy = yf > yi ? 1 : -1;
        for(int i=yi+dy;i!=yf;i+=dy) {
            if(m_e.get_piece(xi,i) != nullptr) {
                return false;
            }
        }
        return true;
    }
    // cas déplacement horizontal
    if(yi==yf) {
        int dx = xf > xi ? 1 : -1;
        for(int i=xi+dx;i!=xf;i+=dx) {
            if(m_e.get_piece(i,yi) != nullptr) {
                return false;
            }
        }
        return true;
    }

    // sinon c'est diagonal
    int dx = xf > xi ? 1 : -1;
    int dy = yf > yi ? 1 : -1;

    int x_int = xi+dx;
    int y_int = yi+dy;
    for( ; x_int!=xf ; x_int+=dx, y_int += dy) {
        if(m_e.get_piece(x_int,y_int) != nullptr) {
            return false;
        }
    }
    return true;
}


bool Jeu::situation_echec(Color couleur) {
    int xr = -1;
    int yr = -1; // les coordonnées du roi
    for(int col=0;col<8;col++) {
        for(int ligne=0;ligne<8;ligne++) {
            Piece* p = m_e.get_piece(col,ligne);    
            if(p!=nullptr && p->get_type() == "K" && p->get_color() == couleur) {
                xr = col;
                yr = ligne;

                ligne=8;
                col=8;
            }
        }
    }
    if(xr == -1 || yr == -1) {
        cout << "Erreur : pas de roi " 
        << (couleur==white ? "blanc" : "noir") << " sur le plateau (?)" << endl;
        return false;
    }
    // cout << "le roi " << (couleur==white ? "blanc" : "noir") << " est en "
    // << xr << "," << yr << endl;
    
    // cout << "en f7, il y a : " << m_e.get_piece(5,6) << endl;
    
    for(int col=0;col<8;col++) {
        for(int ligne=0;ligne<8;ligne++) {
            Piece* p = m_e.get_piece(col,ligne);
            if(p!=nullptr && p->get_type() != "K") {
                vector<pair<int,int>> accessible = get_accessible(col,ligne,true,false);
                // cout << "test avec " << p->get_type() << " " << p->get_color() << 
                // "  coups possibles : " << accessible.size() << endl;
                if(p->get_color() != couleur) {
                    for(auto coord : accessible) {
                        // if(p->get_color() == white && p->get_type() == "Q") {
                        //     cout << "test reine : " << coord.first << "," << coord.second << endl;
                        // }
                        if(coord.first == xr && coord.second == yr) {
                            // cout << "ECHEC O M G" << endl;
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}


vector<pair<int,int>> Jeu::get_accessible(int x, int y, bool pour_verif_echec, bool show) {

    if(show) {    
        if(m_display_type == 1) {
            // string s;
            // s += ('a'+x);
            // s += ('1'+y);
            // send_msg(s);
        }
        else {
            m_e.affiche();
        }
    }
    Piece* p = m_e.get_piece(x,y);

    vector<pair<int,int>> res;
    if(p == nullptr) {
        return res; // vide
    }

    if(show) {
        m_e.highlight(x+1,y+1,100);
    }

    for(int col=0;col<8;col++) {
        for(int ligne=0;ligne<8;ligne++) {
            if(this->mvt_valide(x,y,col,ligne, pour_verif_echec) == NO_ERROR) {
                if(show && m_display_type != 1) m_e.highlight(col+1,ligne+1);
                res.push_back({col,ligne});
                // cout << col << "," << ligne << endl;
            }
        }
    }
    return res;
}

bool Jeu::est_accessible_par(int x, int y, Color c) {
    for(int col=0;col<8;col++) {
        for(int ligne=0;ligne<8;ligne++) {
            if(x == col && y == ligne) {
                continue;
            }
            Piece* p = m_e.get_piece(col,ligne);
            if(p != nullptr && p->get_color() == c) {
                auto accessible = get_accessible(col,ligne, true, false);
                for(auto coord : accessible) {
                    if(coord.first == x && coord.second == y) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

Jeu::ErrorCode Jeu::mvt_valide(std::string mvt, bool pour_verif_echec) {
    if(mvt.length() < 4) { // mouvement pas valide directement
        return BAD_MOVE;
    }
    string case_dep = mvt.substr(0,2);
    string case_arr = mvt.substr(2,2);
    int col_dep = case_dep[0] - 'a';
    int ligne_dep = case_dep[1] - '1';
    int col_arr = case_arr[0] - 'a';
    int ligne_arr = case_arr[1] - '1';
    return mvt_valide(col_dep, ligne_dep, col_arr,ligne_arr, pour_verif_echec);
}

Jeu::ErrorCode Jeu::mvt_valide(int xi, int yi, int xf, int yf, bool pour_verif_echec) {
    Piece* p = m_e.get_piece(xi,yi);
    if(p == nullptr) {
        // cout << "la piece n'existe pas" << endl;
        return NO_PIECE_ON_START;
    }

    if(!pour_verif_echec && m_akidjouer != p->get_color()) {
        return NOT_YOUR_PIECE;
    }
    if(!p->mvt_possible(xi,yi,xf,yf)) {
        return ILLEGAL_MOVE_FOR_PIECE;
    }

    int prise = -1;
    if(m_e.get_piece(xf,yf) != nullptr) {
        prise = m_e.get_piece(xf,yf)->get_color();
    } 
    
    // cas part pion, pour les prisesif(type_moved == "P") {
    if(p->get_type() == "P") {
        if(prise==-1
        && (xi != xf)) {
            // si un pion veut se déplacer en diagonale, mais sans prendre
            if( !(
                m_col_en_passant_possible == xf
                && ( (yf == 5 && p->get_color() == white) 
                    || (yf == 2 && p->get_color() == black))) ){
                // c'est PAS une prise en passant, donc ok
                return PAWN_DIAGONAL_WITHOUT_EAT;
            }
        }
        if(prise != -1 && (xi == xf)) {
            // si un pion veut prendre sans se déplacer en diagonale
            return PAWN_EATS_FORWARD;
        }
    }

    // vérif que si prise, c'est l'ennemi
    if(prise == p->get_color()) {
        return SELF_EAT;
    }

    // vérif qu'on ne tente pas de sauter au dessus d'une piece
    // (si on est pas un cavalier)
    if(p->get_type() != "N" && !verif_pas_de_saut(xi,yi,xf,yf)) {
        return ILLEGAL_JUMP;
    }

    // vérification que le mouvement ne met pas en echec

    if((!pour_verif_echec) && mvt_cause_echec(xi,yi,xf,yf)) {
        return CHECK_AFTER_MOVE;
    }

    return NO_ERROR;
}


Jeu::ErrorCode Jeu::deplace(std::string mvt, bool do_prom) {
    // cout << "deplace : " << mvt << endl;

    ErrorCode ret = mvt_valide(mvt);
    if(ret == NO_ERROR) {
        array<int,2> tmp = convert_from_algebric(mvt.substr(0,2));
        int col_dep = tmp[0];
        int ligne_dep = tmp[1];
        tmp = convert_from_algebric(mvt.substr(2,2));
        int col_arr = tmp[0];
        int ligne_arr = tmp[1];

        Piece* dep = m_e.get_piece(col_dep,ligne_dep);
        Piece* arr = m_e.get_piece(col_arr,ligne_arr);
        
        string type_moved = dep->get_type();
        
        // coups spéciaux
        // prise en passant : on supprime la piece "en dessous" de la case d'arrivée
        // on a peu de conditions à tester, sachant qu'ici on sait que le mouvement est valide
        // cout << "type_moved : " << type_moved << endl <<
        // "col_dep = " << col_dep << " col_arr = " << col_arr << endl <<
        // "arr==nullptr ?" << (arr == nullptr) << endl;
        
        if((type_moved == "P")
        && (col_dep != col_arr)
        && (arr == nullptr) ) {
            if(dep->get_color() == white) {
                cout << "pep : suppr " << col_arr << "/5" << endl;
                delete m_e.get_piece(col_arr, 4);
                m_e.set_piece(col_arr, 4, nullptr);
            }
            else {
                cout << "pep : suppr " << col_arr << "/4" << endl;
                delete m_e.get_piece(col_arr, 3);
                m_e.set_piece(col_arr, 3, nullptr);
            }
        }
        // roque : TODO


        m_col_en_passant_possible = -1;
        // mise à jour des status
        if(type_moved == "P") {
            // int etat = m_pieces[col_dep][ligne_dep]->get_etat();
            if(abs(ligne_arr - ligne_dep) == 2) {
                dep->set_etat(1);
                m_col_en_passant_possible = col_arr;
            }
            else {
                dep->set_etat(2);
            }
        }
        else if(type_moved == "R" || type_moved == "K") {
            dep->set_etat(1);
        }
        
        if(m_last_played != nullptr && m_last_played->get_type() == "P") {
            if(m_last_played->get_etat() == 1) { 
                // pour retirer la possibilité de prendre en passant ce pion
                m_last_played->set_etat(2);
            }
        }
        m_last_played = dep;

        // dans le cas d'une prise, on supprime ce qu'il y a sur la case d'arrivée
        // (sauf prise en passant, mais on a déjà géré ça plus haut)
        if(arr != nullptr) {
            delete arr; 
        }
        m_e.set_piece(col_arr, ligne_arr, dep);
        m_e.set_piece(col_dep, ligne_dep, nullptr);


        // cout << type_moved << " " << ligne_arr << " " << (m_akidjouer == white) << endl;
        // gestion promotion
        if(type_moved == "P" && do_prom && (
            (ligne_arr == 7 && m_akidjouer == white)
            || (ligne_arr==0 && m_akidjouer == black)
            )) {
            m_e.affiche();
            m_e.highlight(col_arr+1,ligne_arr+1, 106);
            m_e.highlight(col_dep+1,ligne_dep+1, 100);
            gestion_promotion(col_arr,ligne_arr);
        }

        m_e.affiche();
        m_e.highlight(col_dep+1,ligne_dep+1, 100);
        m_e.highlight(col_arr+1,ligne_arr+1, 42);
    }
    return ret;
}


bool Jeu::mvt_cause_echec(string mvt) {
    if(mvt.length() < 4) { // problème (a priori n'arrivera pas)
        return true;
    }
    string case_dep = mvt.substr(0,2);
    string case_arr = mvt.substr(2,2);
    int col_dep = case_dep[0] - 'a';
    int ligne_dep = case_dep[1] - '1';
    int col_arr = case_arr[0] - 'a';
    int ligne_arr = case_arr[1] - '1';
    return mvt_cause_echec(col_dep, ligne_dep, col_arr,ligne_arr);
}

bool Jeu::mvt_cause_echec(int col_dep, int ligne_dep, int col_arr, int ligne_arr) {
    Piece* dep = m_e.get_piece(col_dep, ligne_dep);
    Piece* arr = m_e.get_piece(col_arr, ligne_arr);

    // cout << m_e.get_piece(col_dep, ligne_dep) << endl;
    // cout << m_e.get_piece(col_arr, ligne_arr) << endl;

    // on force le mouvement, quel qu'il soit, sur l'échiquier
    m_e.deplace(col_dep,ligne_dep,col_arr,ligne_arr);
    // on teste s'il y a échec dans cette situation
    // cout << "test pour joueur " << (m_akidjouer==white?string("blanc"):string("noir")) << endl;
    bool echec = situation_echec(m_akidjouer);
    // et on reset
    m_e.set_piece(col_dep, ligne_dep, dep);
    m_e.set_piece(col_arr, ligne_arr, arr);

    return echec;
}

bool Jeu::situation_pat() {
    // très peu optimisé, on regarde simplement TOUT LES MOUVEMENTS
    // de toutes les pièces de l'équipe, et s'il y en a au moins un qui
    // passe la vérification de toutes les contraintes, c'est bon

    for(int col=0;col<8;col++) {
        for(int ligne=0;ligne<8;ligne++) {
            if(get_accessible(col,ligne,false,false).size() != 0) {
                return false;
            }
        }
    }
    return true;
}


void Jeu::gestion_promotion(int x, int y) {
    // suppression du pion
    delete m_e.get_piece(x,y);
    string rep = "";

    if(m_display_type != 42) {
        cout << "En quelle pièce voulez-vous promouvoir votre pion ? (Q,R,B,N)" << endl;
        getline(cin, rep);
        // cout << "rep : " << rep << endl;
        while(rep != "Q" && rep != "R" && rep != "B" && rep != "N") {
            cin.ignore();
            cout << "Pièces disponibles : Q, R, B, N (et pas '" << rep << "')" << endl;
            cout << "En quelle pièce voulez-vous promouvoir votre pion ? (Q,R,B,N)" << endl;
            
            getline(cin, rep);
        }
        // cout << "rep : " << rep << endl;
    }
    else{ // cas afficheur pixel art : on lit ce que le controleur nous envois
        vector<string> tmp = read_msg();
        rep = tmp[0];
    }
    // cout << "rep : " << rep << endl;

    if(m_display_type == 1) {
        // const char * to_send = rep.c_str();
        // write(vers_affichage, to_send, strlen(to_send));
        cout << "coté controlleur, on envoit : " << rep << "pour promotion" << endl;
        send_msg(rep);
    }
    Piece* p;
    switch(rep[0]) {
        case 'Q':
            cout << "promotion dame" << endl;
            p = new Dame(m_akidjouer);
            break;
        case 'R':
            cout << "promotion tour" << endl;
            p = new Tour(m_akidjouer);
            break;
        case 'B':
            cout << "promotion fou" << endl;
            p = new Fou(m_akidjouer);
            break;
        case 'N':
            cout << "promotion cavalier" << endl;
            p = new Cavalier(m_akidjouer);
            break;
        default: // prévoir l'impossible
            cout << "promotion bizarre" << endl;
            p = new Pion(m_akidjouer);
    }
    m_e.set_piece(x,y,p);
    m_last_played = p;
}


Jeu::ErrorCode Jeu::gestion_petit_roque() {
    Piece* roi;
    Piece* tour;
    if(m_akidjouer == white) {
        roi = m_e.get_piece("e1");
        tour = m_e.get_piece("h1");
    }
    else {
        roi = m_e.get_piece("e8");
        tour = m_e.get_piece("h8");
    }

    if(roi == nullptr || roi->get_etat()!=0
    || tour == nullptr || tour->get_etat()!=0) {
        return ILLEGAL_CASTLING;
    }


    Color ennemi = (m_akidjouer==white?black:white); // la couleur de l'ennemi
    int ligne = m_akidjouer==white?0:7; // la ligne du roque
    if(est_accessible_par( 5, ligne, ennemi) 
    || est_accessible_par( 6, ligne, ennemi)) {
        return ILLEGAL_CASTLING;
    }


    if(m_e.get_piece(5, ligne) != nullptr
    || m_e.get_piece(6, ligne) != nullptr) {
        return ILLEGAL_CASTLING;
    }

    m_e.deplace(4,ligne,6,ligne);
    m_e.deplace(7,ligne,5,ligne);

    m_e.affiche();
    m_e.highlight(5,ligne+1,100);
    m_e.highlight(7,ligne+1,42);

    return NO_ERROR;
}

Jeu::ErrorCode Jeu::gestion_grand_roque() {

    Piece* roi;
    Piece* tour;
    if(m_akidjouer == white) {
        roi = m_e.get_piece("e1");
        tour = m_e.get_piece("a1");
    }
    else {
        roi = m_e.get_piece("e8");
        tour = m_e.get_piece("a8");
    }

    if(roi == nullptr || roi->get_etat()!=0
    || tour == nullptr || tour->get_etat()!=0) {
        cout << "roi ou tour bougé ";
        return ILLEGAL_CASTLING;
    }


    Color ennemi = (m_akidjouer==white?black:white); // la couleur de l'ennemi
    int ligne = m_akidjouer==white?0:7; // la ligne du roque
    if(est_accessible_par( 2, ligne, ennemi) 
    || est_accessible_par( 3, ligne, ennemi)) {
        cout << "echec sur le chemin";
        return ILLEGAL_CASTLING;
    }


    if(m_e.get_piece(2, ligne) != nullptr
    || m_e.get_piece(3, ligne) != nullptr
    || m_e.get_piece(1, ligne) != nullptr) {
        cout << "chemin pas libre";
        return ILLEGAL_CASTLING;
    }

    m_e.deplace(4,ligne,2,ligne);
    m_e.deplace(0,ligne,3,ligne);

    m_e.affiche();
    m_e.highlight(3,ligne+1,100);
    m_e.highlight(4,ligne+1,42);


    return NO_ERROR;
}


vector<string> Jeu::read_msg() {
    // cout << "reading ..." << endl;
    char buffer[1024];
    int n;
    if(m_display_type == 42) {
        // cout << "42..." << vers_affichage << endl;
        n=read(vers_affichage, buffer, 1024);
    }
    else {
        // cout << "pas 42 mais " << m_display_type << "..." << vers_controleur << endl;
        n=read(vers_controleur, buffer, 1024);
    }
    buffer[n] = '\0';
    // cout << "raw : " << buffer << endl;
    vector<string> rep;
    if(n==0) {
        return rep;
    }
    int nb=0;
    rep.push_back("");
    for(int i=0;buffer[i] != '\0' && i < 1024;i++) {
        if(buffer[i] == '|') {
            nb++;
            rep.push_back("");
        }
        else {
            rep[nb] += buffer[i];
        }
    }
    // rep.pop_back();
    // rep.push_back("fininstr");
    // for(auto msg : rep) {
        // cout << "read '" << msg << "'" << endl;
    // }
    return rep;
}
void Jeu::send_msg(string msg) {
    // cout << "sending '" << msg + "|'" << endl;
    const char * to_send = (msg + "|").c_str();
    if(m_display_type == 42) {
        write(vers_controleur, to_send, strlen(to_send));
    }
    else {
        write(vers_affichage, to_send, strlen(to_send));
    }
    // cout << "done." << endl;
    msleep(100); // délai, sinon ça fait bugger l'ordre dans lequel les commandes arrivent
}


string Jeu::translate_error_code_move(Jeu::ErrorCode code) {
    switch(code) {
        case NO_ERROR:
            return "OK";
        case BAD_MOVE:
            return "Le mouvement est mal écrit";
        case NO_PIECE_ON_START:
            return "La case de départ est vide, voyons !";
        case ILLEGAL_MOVE_FOR_PIECE:
            return "Wait, that's illegal";
        case ILLEGAL_JUMP:
            return "Wow t'es pas un cavalier, tu sautes pas comme ça au dessus des gens";
        case CHECK_AFTER_MOVE:
            return "Tu seras en échec après ce coup, pas bon >:(";
        case ILLEGAL_CASTLING:
            return "Le roque n'est pas possible, désolé (pas déso)";
        case PAWN_EATS_FORWARD:
            return "Un pion ne peut pas prendre en avançant tout droit";
        case PAWN_DIAGONAL_WITHOUT_EAT:
            return "Un pion ça va tout droit, sauf si ça veut prendre :(";
        case SELF_EAT:
            return "Bah alors, tu veux t'autoprendre ???";
        case NOT_YOUR_PIECE:
            return "C'est aux " + (m_akidjouer==white?string("Blancs"):string("Noirs")) + " de jouer";
        default:
            return "Erreur " + std::to_string(code) + " (inconnue...)";
    }
}

bool saisie_correcte(string const & cmd) {
    regex mouvmtpattern("[a-h][1-8][a-h][1-8]");
    return regex_match(cmd,mouvmtpattern);

}

bool saisie_correcte_petitroque(string const & cmd) {
    regex mouvmtpattern("(O|o|0)-(O|o|0) *");
    return regex_match(cmd,mouvmtpattern);
}

bool saisie_correcte_grandroque(string const & cmd) {
    regex mouvmtpattern("(O|o|0)-(O|o|0)-(O|o|0) *");
    return regex_match(cmd,mouvmtpattern);
}



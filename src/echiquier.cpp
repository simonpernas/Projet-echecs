#include "echiquier.h"
#include <iostream>
#include <fstream>
#include <sys/ioctl.h> // pour récupérer la taille du terminal

// uniquement pour le pixel art
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <string.h>

using namespace std;

int msleep(long msec) // copié de https://stackoverflow.com/questions/1157209/is-there-an-alternative-sleep-function-in-c-to-milliseconds
{
    struct timespec ts;
    int res;

    if (msec < 0)
    {
        errno = EINVAL;
        return -1;
    }

    ts.tv_sec = msec / 1000;
    ts.tv_nsec = (msec % 1000) * 1000000;

    do {
        res = nanosleep(&ts, &ts);
    } while (res && errno == EINTR);

    return res;
}

string Echiquier::pipe_vers_affichage = "/tmp/pipe_vers_echiquier";
string Echiquier::pipe_vers_controleur = "/tmp/pipe_vers_controleur";

Echiquier::Echiquier(int display_type, string etat_init) : m_display_type(display_type) {

    // cout << "création échiquier type " << m_display_type << " "
    // << etat_init << endl;

    // initialisation de l'échiquier et des pièces
    for(int i=0;i<8;i++) {
        for(int j=0; j<8;j++) {
            m_pieces[i][j] = nullptr;
        }
    }
    this->load_repr_cano(etat_init);
    

    // if(m_display_type == 1) {
    //     // pipes + création de la fenetre échiquier
    //     // en pratique on créé une nouvelle instance du programme,
    //     // mais qui ne contiendra qu'un objet Echiquier qui sera
    //     // là seulement pour l'affichage 
    //     // la logique de si un mouvement est valide ou non sera
    //     // toujorus fait sur un échiquier local
    //     mkfifo(Echiquier::pipe_vers_affichage.c_str(), 0666);
    //     mkfifo(Echiquier::pipe_vers_controleur.c_str(), 0666);
    //     switch(fork()) {
    //         case -1:
    //             cerr << "erreur fork" << endl;
    //             exit(1);
    //         case 0: // echiquier
    //             // https://stackoverflow.com/questions/10668958/opening-a-console-from-app
    //             execlp("gnome-terminal", "gnome-terminal", "--window", "--zoom=0.3", "--geometry=288x145+0+0", "--", executable_path.c_str(), "FILS_ECHIQUIER", NULL );
    //             exit(0);
    //         default:
    //             break;
    //     }
    //     vers_affichage = open(Echiquier::pipe_vers_affichage.c_str(),O_WRONLY);
    //     vers_controleur = open(Echiquier::pipe_vers_controleur.c_str(),O_RDONLY);
    // }

    // chargement des trucs spécifiques au pixelart
    if(m_display_type == 42) {
        // vers_affichage = open(Echiquier::pipe_vers_affichage.c_str(),O_RDONLY);
        // vers_controleur = open(Echiquier::pipe_vers_controleur.c_str(),O_WRONLY);
        // textures
        string path;
        for(int i=1;i<=8;i++) {
            path = "./resources/";
            path += to_string(i);
            ifstream file (path);
            // cout << path << " : " << endl;
            for(int line=0;line<16;line++) {
                getline(file, m_texture[i][line]);
            }
            file.close();
        }
        for(char i='A';i<='H';i++) {
            path = "./resources/";
            path += i;
            ifstream file (path);
            // cout << path << " : " << endl;
            for(int line=0;line<16;line++) {
                getline(file, m_texture[i-'A'+9][line]);
            }
            file.close();
        }
        path = "./resources/EMPTY";
        ifstream file (path);
        // cout << path << " : " << endl;
        for(int line=0;line<16;line++) {
            getline(file, m_texture[0][line]);
        }
        file.close();
        file.open("./resources/wX_w");
        for(int line=0;line<16;line++) {
            getline(file, m_texture[17][line]);
        }
        file.close();
        file.open("./resources/wX_b");
        for(int line=0;line<16;line++) {
            getline(file, m_texture[18][line]);
        }
        file.close();
        // ----   
    }
}


// void Echiquier::afficheur_pixelart() {
    
//     string etat_init = "wR,wN,wB,wQ,wK,wB,wN,wR,wP,wP,wP,wP,wP,wP,wP,wP,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,,bP,bP,bP,bP,bP,bP,bP,bP,bR,bN,bB,bQ,bK,bB,bN,bR,";

//     string etat_2 = "wR,wN,wB,wQ,wK,wB,,wR,wP,wP,wP,,wP,wP,wP,wP,,,,,,wN,,,,,,wP,,,,,,,,bP,,,,,,,,,,,,,bP,bP,bP,,bP,bP,bP,bP,bR,bN,bB,bQ,bK,bB,bN,bR,";

//     Echiquier e(42, etat_init);
//     // e.affiche();

//     cout << "BONJOUR C MOI" << endl;
    
//     vector<string> cmds = e.read_msg();

//     for(auto cmd : cmds) {
//         cout << cmd << endl;
//     }

//     string cmd = cmds[cmds.size()-1]; cmds.pop_back();
//     while(cmd != "quit") {
//         cout << "réception : '" << cmd << "'" << endl;
//         // e.traiter_msg(cmd);
//         if(cmds.size() == 0) {
//             cmds = e.read_msg();
//         }
//         cmd = cmds[cmds.size()-1]; cmds.pop_back();
//     }
//     cout << "fin !" << endl;
//     msleep(300);
// }




Echiquier::~Echiquier() {
    this->vider();
}

void Echiquier::vider() {
    for(int i=0;i<8;i++) {
        for(int j=0; j<8;j++) {
            if(m_pieces[i][j] != nullptr) {
                // cout << "deleting " << i << "/" << j << 
                // " that was a " << m_pieces[i][j]->get_type() << endl;
                delete m_pieces[i][j];
                m_pieces[i][j] = nullptr;
            }
        }
    }
}


array<string,16> Echiquier::get_texture(string type, int bg) {
    if(type == "X" || type == "Empty") {
        return m_texture[17+(bg==white ? 0 : 1)];
    }
    else if(type == "a") {
        return m_texture[9];
    }
    else if(type == "b") {
        return m_texture[10];
    }
    else if(type == "c") {
        return m_texture[11];
    }
    else if(type == "d") {
        return m_texture[12];
    }
    else if(type == "e") {
        return m_texture[13];
    }
    else if(type == "f") {
        return m_texture[14];
    }
    else if(type == "g") {
        return m_texture[15];
    }
    else if(type == "h") {
        return m_texture[16];
    }
    else if(type == "1") {
        return m_texture[1];
    }
    else if(type == "2") {
        return m_texture[2];
    }
    else if(type == "3") {
        return m_texture[3];
    }
    else if(type == "4") {
        return m_texture[4];
    }
    else if(type == "5") {
        return m_texture[5];
    }
    else if(type == "6") {
        return m_texture[6];
    }
    else if(type == "7") {
        return m_texture[7];
    }
    else if(type == "8") {
        return m_texture[8];
    }
    else {
        return m_texture[0]; // case vide (transparante)
    }
}



void Echiquier::load_repr_cano(std::string repr) {
    // cout << "repr : " << repr << endl;
    string tmp = "";
    int curseur=0;
    for(int i=0;i<64;i++) {
        tmp = "";
        // cout << "construction tmp..." << endl;
        while(repr[curseur] != ',') {
            // cout << tmp << endl;
            tmp += repr[curseur]; 
            curseur++;
        }
        // cout << "terminé ! tmp = '" << tmp << "'" << endl;
        int x = i%8;
        int y = i/8;
        if(tmp == "") {
            m_pieces[x][y] = nullptr;
        }
        else {
            Color couleur = (tmp[0] == 'b') ? black : white;
            /*
            // cout << x << "," << y << " = " << i << "  tmp = " << tmp << endl;            
            m_pieces[x][y] = new Piece(tmp[1], couleur);

            // string s = "\33[" + to_string((tmp[0] == 'b') ? 31 : 0) + "m";
            // s += tmp[1];
            // s += "\33[0m";
            string s;
            s = tmp[1];
            m_pieces[x][y]->set_repr(s);
            // m_pieces[x][y]->set_repr(tmp);
            */

            if(tmp[1] == 'P') {
                m_pieces[x][y] = new Pion(couleur);
            }
            else if(tmp[1] == 'R') {
                m_pieces[x][y] = new Tour(couleur);
            }
            else if(tmp[1] == 'B') {
                m_pieces[x][y] = new Fou(couleur);
            }
            else if(tmp[1] == 'N') {
                m_pieces[x][y] = new Cavalier(couleur);
            }
            else if(tmp[1] == 'K') {
                m_pieces[x][y] = new Roi(couleur);
            }
            else if(tmp[1] == 'Q') {
                m_pieces[x][y] = new Dame(couleur);
            }
            else {
                m_pieces[x][y] = new Piece(tmp[1], couleur);
                // string s = "\33[" + to_string((tmp[0] == 'b') ? 31 : 0) + "m";
                // s += tmp[1];
                // s += "\33[0m";
                string s;
                s = tmp[1];
                m_pieces[x][y]->set_repr(s);
            }
            // cout << "piece créée, texture = " << endl;
            // array<string,16> texture = m_pieces[x][y]->get_texture(black);
            // for(string l : texture) {
            //     cout << l << endl;
            // }
        }
        curseur++;
    }

}

// adapté de ce qui est donné dans l'énoncé
string Echiquier::get_repr_cano() {
    string repr;
    for (size_t row(0); row<8; row++){
        for (char col(0);col<8;col++) { 
            Piece* p = get_piece(col,row);
            if (p != nullptr) {
                repr += (p->get_color()==white)?string("w"):string("b");
                repr += p->get_type();
            }
            repr += ",";
        }
    }
    m_repr_cano = repr;
    // cout << "repr = " << repr << endl;
    return m_repr_cano;
}

void Echiquier::affiche() {
    // cout << "AFFICHAGE O M G " << m_display_type << endl;
    // return;
    if(m_display_type == 42) {
        affiche_pixel_art();
    }
    else if(m_display_type==0) {
        system("clear");
        affiche_classique_2();
    }
    else {
        // vers_affichage << "aff\n";

        // string reponse;
        // vers_controleur >> reponse;
        // cout << "réponse : " << reponse << endl;
        // send_msg("aff");
    }
    // cout << "affiche " << m_display_type << endl;
}

void Echiquier::affiche_classique_2() {
    cout << "    a   b   c   d   e   f   g   h " << endl;
    cout << "  ╔═══╦═══╦═══╦═══╦═══╦═══╦═══╦═══╗" << endl;
    cout << "8 ║";
    for(int col=0;col<8;col++) {
        cout << " ";
        if(m_pieces[col][7] != nullptr) { 
            if(m_pieces[col][7]->get_color() == white) {
                cout << m_pieces[col][7]->get_repr();
            }
            else {
                cout << "\x1b[31m" << m_pieces[col][7]->get_repr() << "\x1b[0m";
            }
        }
        else {
            cout << " ";
        }
        cout << " ║";
    }
    cout << endl;
    
    for(int ligne=6;ligne>=0;ligne--) {
        cout << "  ╠═══╬═══╬═══╬═══╬═══╬═══╬═══╬═══╣" << endl;
        cout << ligne+1 << " ║";
        for(int col=0;col<8;col++) {
            cout << " ";
            if(m_pieces[col][ligne] != nullptr) {
                if(m_pieces[col][ligne]->get_color() == white) {
                    cout << m_pieces[col][ligne]->get_repr();
                }
                else {
                    cout << "\x1b[31m" << m_pieces[col][ligne]->get_repr() << "\x1b[0m";
                }
            }
            else {
                cout << " ";
            }
            cout << " ║";
        }
        cout << endl;
    }
    cout << "  ╚═══╩═══╩═══╩═══╩═══╩═══╩═══╩═══╝" << endl;

}

void Echiquier::affiche_classique() {
    cout << "     a     b     c     d     e     f     g     h   " << endl;
    cout << "  ╔═════╦═════╦═════╦═════╦═════╦═════╦═════╦═════╗" << endl;
    cout << "8 ║";
    for(int col=0;col<8;col++) {
        cout << "  ";
        if(m_pieces[col][7] != nullptr) { 
            if(m_pieces[col][7]->get_color() == white) {
                cout << m_pieces[col][7]->get_repr();
            }
            else {
                cout << "\x1b[31m" << m_pieces[col][7]->get_repr() << "\x1b[0m";
            }
        }
        else {
            cout << " ";
        }
        cout << "  ║";
    }
    cout << endl;
    
    for(int ligne=6;ligne>=0;ligne--) {
        cout << "  ╠═════╬═════╬═════╬═════╬═════╬═════╬═════╬═════╣" << endl;
        cout << ligne+1 << " ║";
        for(int col=0;col<8;col++) {
            cout << "  ";
            if(m_pieces[col][ligne] != nullptr) {
                if(m_pieces[col][ligne]->get_color() == white) {
                    cout << m_pieces[col][ligne]->get_repr();
                }
                else {
                    cout << "\x1b[31m" << m_pieces[col][ligne]->get_repr() << "\x1b[0m";
                }
            }
            else {
                cout << " ";
            }
            cout << "  ║";
        }
        cout << endl;
    }
    cout << "  ╚═════╩═════╩═════╩═════╩═════╩═════╩═════╩═════╝" << endl;

}

void Echiquier::affiche_pixel_art() {
    system("clear");

    array<string,16> lignebuf;

    array<string,16> texture;

    texture = this->get_texture("0");
    for(int j=0;j<16;j++) {
        lignebuf[j] += texture[j];
    }
    for(int i='a';i<='h';i++) {
        string a; a = i;
        texture = this->get_texture(a);
        for(int j=0;j<16;j++) {
            lignebuf[j] += texture[j];
        }
    }
    for(string s : lignebuf) {
        cout << s << endl;
    }

    for(int ligne=7 ; ligne >= 0 ; ligne--) {
        texture = this->get_texture(to_string(ligne+1));
        for(int i=0;i<16;i++) {
            lignebuf[i] = texture[i];
            // lignebuf[i] = "";
        }
        for(int col=0 ; col<8 ; col++) {
            Color bg = (ligne+col+1)%2 == 0 ? white : black;
            // cout << "affichage l=" << ligne << " c=" << col << endl;
            if(m_pieces[col][ligne] != nullptr) {
                // int color = m_pieces[col][ligne]->get_color();
                texture = m_pieces[col][ligne]->get_texture(bg);
            }
            else {
                texture = this->get_texture("X", bg);
            }
            for(int i=0;i<16;i++) {
                lignebuf[i] += texture[i];
            }
        }
        for(string s : lignebuf) {
            cout << s << endl;
        }
    }
}

void Echiquier::highlight(int x, int y, int color_code) {
    if(m_display_type == 42) {
        highlight_pixel_art(x,y,color_code);
    }
    else if (m_display_type == 0) {
        highlight_classique_2(x,y,color_code);
    }
    else {
        // string s;
        // s += ('a'+x);
        // s += ('1'+y);
        // s += "/";
        // s += to_string(color_code);
        // cout << "sending : " << s << endl;
        // send_msg(s);
    }
}

void Echiquier::highlight(string piece, int color_code) {
    this->highlight(piece[0]-'a', piece[1]-'1', color_code);
}

void getTerminalSize(int *h, int *w) {
    struct winsize win;
    ioctl(0, TIOCGWINSZ, &win);
    *h = win.ws_row;
    *w = (win.ws_col);
}

void Echiquier::highlight_classique_2(int x, int y, int color_code) {
    int w; int h; getTerminalSize(&h,&w);
    cout << "\x1b[s"; // sauvegarde curseur
    cout << "\x1b[" << 1+2*(8-y+1) << ";" << 4*x << "H"; // déplacement
    cout << "\x1b[" << color_code << "m "; // surlignage
    if(m_pieces[x-1][y-1] != nullptr) {
        if(m_pieces[x-1][y-1]->get_color() == white) {
            cout << m_pieces[x-1][y-1]->get_repr();
        }
        else {
            cout << "\x1b[31m" << m_pieces[x-1][y-1]->get_repr();
        }
    }
    else {
        cout << " ";
    }
    cout << " \x1b[0m"; // reset couleur
    cout << "\x1b[u"; // reset position
}

void Echiquier::highlight_classique(int x, int y, int color_code) {
    int w; int h; getTerminalSize(&h,&w);
    cout << "\x1b[s"; // sauvegarde curseur
    cout << "\x1b[" << h-2*y << ";" << 4+6*(x-1) << "H"; // déplacement
    cout << "\x1b[" << color_code << "m  "; // surlignage
    if(m_pieces[x-1][y-1] != nullptr) {
        if(m_pieces[x-1][y-1]->get_color() == white) {
            cout << m_pieces[x-1][y-1]->get_repr();
        }
        else {
            cout << "\x1b[31m" << m_pieces[x-1][y-1]->get_repr();
        }
    }
    else {
        cout << " ";
    }
    cout << "  \x1b[0m"; // reset couleur
    cout << "\x1b[u"; // reset position
}
void Echiquier::highlight_pixel_art(int x, int y, int color_code) {
    int w; int h; getTerminalSize(&h,&w);
    cout << "\x1b[s"; // sauvegarde curseur

    cout << "\x1b[" << h-16*y << ";" << 1+32*x << "H"; // déplacement ligne du haut
    cout << "\x1b[" << color_code 
         << "m                                "; // surlignage
    cout << "\x1b[" << h-16*y+15 << ";" << 1+32*x << "H"; // déplacement ligne du bas
    cout << "\x1b[" << color_code 
         << "m                                "; // surlignage
    for(int i=0;i<14;i++) {// les bords
        cout << "\x1b[" << h-16*y+1+i << ";" << 1+32*x << "H"
        << "\x1b[" << color_code << "m  \x1b[0m";
        cout << "\x1b[" << h-16*y+1+i << ";" << 1+32*x+30 << "H"
        << "\x1b[" << color_code << "m  \x1b[0m";
    }
    cout << "\x1b[0m"; // reset couleur
    cout << "\x1b[u"; // reset position
    fflush(stdout);
}




void Echiquier::deplace(int xi, int yi, int xf, int yf) {
    if(xi < 0 || xi > 7 || yi < 0 || yi > 7
    || xf < 0 || xf > 7 || yf < 0 || yf > 7) {
        return;
    }
    set_piece(xf,yf, get_piece(xi,yi));
    set_piece(xi,yi,nullptr);
}




Piece* Echiquier::get_piece(int x, int y) {
    if(x < 0 || x > 7 || y < 0 || y > 7) {
        return nullptr;
    }
    return m_pieces[x][y];
}

void Echiquier::set_piece(int x, int y, Piece* piece) {
    if(x < 0 || x > 7 || y < 0 || y > 7) {
        return;
    }
    m_pieces[x][y] = piece;
}

Piece* Echiquier::get_piece(string pos) {
    return m_pieces[pos[0]-'a'][pos[1]-'1'];
}

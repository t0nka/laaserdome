#include <ncurses.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W=31, H=15, N=W*H, START=W+1 };
// Directions are indexed clockwise from east.
static const int step[] = {1,W,-1,-W};
typedef struct {
    char tile[N], solution[N], beam[N];
    bool link[N];
    int goal, budget, used, cursor, shots, hints;
    bool won;
} Game;

static int turn(int d, char mirror) {
    if (mirror=='/') return 3-d;
    if (mirror=='\\') return d^1;
    return d;
}

enum { EASY, NORMAL, HARD, MODES, MAX_MIRRORS=16 };
static const char *mode_name[MODES]={"LEICHT","NORMAL","SCHWER"};
static const int initial[MODES]={3,7,11};
static int mode=NORMAL;

static int mirrors(int difficulty,int round) {
    int target=initial[difficulty]+round-1;
    return target>MAX_MIRRORS?MAX_MIRRORS:target;
}

static void generate(Game *g,int target) {
    // Grow a tree of rooms. Parent links give a guaranteed route to each room.
    for (;;) {
        *g=(Game){.cursor=START+1};
        memset(g->tile,'#',N);
        int parent[N]={0}, dir[N]={0}, bends[N]={0};
        int rooms[N]={START+2}, count=1, candidates=0;
        parent[START+2]=START;
        memset(g->tile+START,' ',3);
        while (count) {
            // Favour the newest room for longer, winding paths at high levels.
            int i=target>=9 && arc4random_uniform(4) ? count-1 : (int)arc4random_uniform(count);
            int p=rooms[i], choices[4], n=0;
            for (int d=0;d<4;d++) {
                int q=p+2*step[d];
                if (q>0 && q<N && q%W>0 && q%W<W-1 &&
                    abs(q%W-p%W)<=2 && g->tile[q]=='#') choices[n++]=d;
            }
            if (!n) {
                rooms[i]=rooms[--count];
                continue;
            }
            int d=choices[arc4random_uniform(n)], q=p+2*step[d];
            g->tile[p+step[d]]=g->tile[q]=' ';
            rooms[count++]=q;
            parent[q]=p;
            dir[q]=d;
            bends[q]=bends[p]+(dir[p]!=d);
            if (q%W>=15 && q/W>=3 && bends[q]==target &&
                arc4random_uniform(++candidates)==0) g->goal=q;
        }
        if (!candidates) continue;
        for (int q=g->goal;q!=START;q=parent[q]) {
            int p=parent[q];
            if (dir[p]!=dir[q]) {
                g->solution[p]=(dir[p]^1)==dir[q]?'\\':'/';
                g->budget++;
            }
        }
        return;
    }
}

static void edit(Game *g, int p, char c) {
    if (p==START || p==g->goal || g->tile[p]=='#') return;
    int used=g->used+(c!=' ')-(g->tile[p]!=' ');
    if (used>g->budget) return;
    g->used=used;
    g->tile[p]=c;
    memset(g->beam,0,N);
    memset(g->link,0,N);
}

enum { ICE=1, WALL, LASER, GOLD, GREEN, MUTED, PANEL, TEXT };
static void palette(void) {
    if (!has_colors()) return;
    start_color();
    // Keep an eight-colour palette for Terminal.app and older terminals.
    short basic[]={0,6,6,1,3,2,7,4,7};
    short neon[]={0,51,74,203,220,84,103,24,189};
    for (int i=ICE;i<=TEXT;i++)
        init_pair(i,COLORS>=256?neon[i]:basic[i],COLORS>=256?233:COLOR_BLACK);
    bkgdset(' '|COLOR_PAIR(TEXT));
}

static int board_y(void) {
    return (LINES-22+(LINES>=28?4:0))/2+3;
}

static void field(const Game *g,int head) {
    int y=board_y(),x=(COLS-62)/2;
    for (int p=0;p<N;p++) {
        char c=g->tile[p], gap=g->link[p]?'-':' ';
        int style=COLOR_PAIR(GOLD)|A_BOLD;
        if (c=='#') {
            bool left=p%W && g->tile[p-1]=='#';
            bool right=p%W<W-1 && g->tile[p+1]=='#';
            bool up=p>=W && g->tile[p-W]=='#';
            bool down=p<N-W && g->tile[p+W]=='#';
            c=left && right && !up && !down?'-':
              up && down && !left && !right?'|':'+';
            gap=right?'-':' ';
            style=COLOR_PAIR(WALL);
        } else if (p==START || p==g->goal) {
            c=p==START?'>':'O';
            style=COLOR_PAIR(p==START?LASER:GREEN)|A_BOLD|A_REVERSE;
        } else if (g->beam[p]) {
            if (c==' ') c=g->beam[p];
            style=COLOR_PAIR(LASER)|A_BOLD;
        } else if (c==' ') {
            if ((p%W)%2 && (p/W)%2) c='.';
            style=COLOR_PAIR(PANEL);
        }
        if (p==head) { c='*'; style=COLOR_PAIR(GOLD)|A_BOLD; }
        if (head<0 && p==g->cursor && !g->won) {
            if (c==' ' || c=='.') c='+';
            style=COLOR_PAIR(ICE)|A_BOLD|A_REVERSE;
        }
        attrset(style);
        mvaddch(y+p/W,x+2*(p%W),c);
        attrset(g->link[p]?COLOR_PAIR(LASER)|A_BOLD:COLOR_PAIR(WALL));
        addch(gap);
    }
}

static void keys(int y,int x,const char *label,const char *action) {
    attrset(COLOR_PAIR(ICE)|A_BOLD);
    mvprintw(y,x,"[%s]",label);
    attrset(COLOR_PAIR(TEXT));
    printw(" %s",action);
}

#include "scores.h"

static void draw(Game *g,int round,const char *message) {
    erase();
    int y=board_y()-3,x=(COLS-62)/2;
    attrset(A_NORMAL);
    if (LINES<22 || COLS<62) {
        mvaddstr(0,0,"Bitte Terminal auf 62 x 22 vergroessern. Q beendet.");
        refresh();
        return;
    }
    attrset(COLOR_PAIR(ICE)|A_BOLD);
    if (LINES>=28) {
        const char *logo[]={
            "#   ### ### ### ##  ##  ### # # ###",
            "#   # # #   #   # # # # # # ### #  ",
            "#   ### ### ##  ##  # # # # ### ## ",
            "#   # #   # #   # # # # # # # # #  ",
            "### # # ### ### # # ##  ### # # ###"
        };
        for (int i=0;i<5;i++) {
            attrset(COLOR_PAIR(i<3?ICE:WALL)|A_BOLD);
            mvaddstr(y-4+i,x+13,logo[i]);
        }
    } else mvaddstr(y,x,"///  L A S E R D O M E");
    attrset(COLOR_PAIR(MUTED));
    mvaddstr(y+1,x,"LEVEL       SPIEGEL                         SCHUESSE");
    attrset(COLOR_PAIR(TEXT)|A_BOLD);
    mvprintw(y+1,x+6,"%02d",round);
    mvprintw(y+1,x+20,"%2d/%02d",g->used,g->budget);
    mvprintw(y+1,x+53,"%02d",g->shots);
    for (int i=0;i<g->budget;i++) {
        attrset(COLOR_PAIR(i<g->used?GOLD:MUTED)|A_BOLD);
        mvaddch(y+1,x+27+i,i<g->used?'/':'.');
    }
    attrset(COLOR_PAIR(ICE)|A_BOLD);
    mvprintw(y+2,x+46,"START / %s",mode_name[mode]);
    field(g,-1);
    attrset(COLOR_PAIR(g->won?GREEN:ICE)|A_BOLD);
    mvaddstr(y+18,x,g->won?"*** TREFFER ***   [Enter] Naechste Runde    [Q] Ende":message);
    attrset(COLOR_PAIR(GOLD)|A_BOLD);
    mvprintw(y+19,x,"%-12s  %09d PTS",player.name,player.points);
    if (g->won) printw("  +%d",reward(g));
    keys(y+19,x+44,"T","Top 10");
    if (storage_error) mvaddstr(y+18,x,"Nur lokal im Speicher! Datei konnte nicht gespeichert werden.");
    keys(y+20,x,"WASD","Cursor");
    keys(y+20,x+15,"Space","Spiegel");
    keys(y+20,x+33,"X","Loesch");
    keys(y+20,x+44,"Enter","Feuer");
    keys(y+21,x,"H","Tipp");
    keys(y+21,x+15,"R","Reset");
    keys(y+21,x+33,"N","Neu");
    keys(y+21,x+44,"Q","Ende");
    refresh();
}

static bool fire(Game *g, bool animate) {
    unsigned char seen[N]={0};
    int p=START,d=0;
    memset(g->beam,0,N);
    memset(g->link,0,N);
    g->shots++;
    while (!(seen[p] & (1<<d))) {
        seen[p]|=1<<d;
        int prev=p;
        p+=step[d];
        if (d%2==0 && g->tile[p]!='#') g->link[p<prev?p:prev]=true;
        if (p==g->goal) return true;
        if (p==START || g->tile[p]=='#') break;
        char line=d%2?'|':'-';
        g->beam[p]=g->beam[p] && g->beam[p]!=line?'+':line;
        d=turn(d,g->tile[p]);
        if (animate) {
            field(g,p);
            refresh();
            napms(22);
        }
    }
    return false;
}

static int test(void) {
    for (int i=1;i<=12;i++) {
        Player e={.points=i*100,.wins=i};
        snprintf(e.name,sizeof e.name,"P%d",i);
        rank_player(e);
    }
    rank_player((Player){"P5",1500,13});
    rank_player((Player){"P5",100,1});
    if (strcmp(top[0].name,"P5") || top[0].points!=1500 || top[9].points!=300) return 1;
    for (int i=1;i<10;i++) if (top[i].points>=top[i-1].points) return 1;
    Game sample={.budget=7,.shots=2,.hints=1};
    if (reward(&sample)!=550) return 1;
    puts("Top 10 und Punkte geprueft.");
    for (int m=0;m<MODES;m++) {
        if (mirrors(m,1)!=3+4*m) return 1;
        for (int r=2;r<=30;r++) {
            int last=mirrors(m,r-1);
            if (mirrors(m,r)!=(last<MAX_MIRRORS?last+1:last)) return 1;
        }
    }
    for (int i=0;i<1000;i++) {
        Game g;
        int target=mirrors(EASY,1+i%14);
        generate(&g,target);
        if (g.budget!=target) return 1;
        if (fire(&g,false)) return 1;
        for (int p=0;p<N;p++) if (g.solution[p]) edit(&g,p,g.solution[p]);
        if (g.used!=g.budget || !fire(&g,false)) return 1;
        for (int p=0;p<N;p++) if (g.solution[p]) {
            edit(&g,p,' ');
            if (fire(&g,false)) return 1;
            edit(&g,p,g.solution[p]);
        }
    }
    puts("1000 Labyrinthe geprueft: alle loesbar.");
    return 0;
}

int main(int argc,char **argv) {
    if (argc==2 && !strcmp(argv[1],"--test")) return test();
    initscr();
    cbreak(); noecho(); keypad(stdscr,TRUE); curs_set(0);
    palette();
    storage_error=!load_scores();
    if (!leaderboard(true)) { endwin(); return 0; }
    Game g;
    int round=1;
    generate(&g,mirrors(mode,round));
    const char *msg="Lenke den Laser von > nach O. Space setzt und dreht Spiegel.";
    for (;;) {
        draw(&g,round,msg);
        int k=getch();
        if (k>='A' && k<='Z') k+='a'-'A';
        if (k=='q') break;
        if (LINES<22 || COLS<62 || k==KEY_RESIZE) continue;
        bool enter=k=='\n' || k=='\r' || k==KEY_ENTER;
        if (k=='t') {
            if (!leaderboard(false)) break;
            if (new_player) {
                new_player=false;
                round=1;
                generate(&g,mirrors(mode,round));
                msg="Neues Spiel. Lenke den Laser von > nach O.";
            }
            continue;
        }
        if (k=='n' || (g.won && enter)) {
            round+=g.won;
            generate(&g,mirrors(mode,round));
            msg="Neues Labyrinth. Der Sender feuert nach rechts.";
            continue;
        }
        if (g.won) continue;
        int p=g.cursor;
        switch (k) {
            case KEY_LEFT: case 'a': p--; break;
            case KEY_RIGHT: case 'd': p++; break;
            case KEY_UP: case 'w': p-=W; break;
            case KEY_DOWN: case 's': p+=W; break;
            case ' ': case '/': case '\\': case 'x': case KEY_BACKSPACE: {
                char c=k==' '?(g.tile[p]=='/'?'\\':'/'):
                       (k=='/' || k=='\\'?k:' ');
                if (g.tile[p]=='#' || p==START || p==g.goal)
                    msg="Waehle ein freies Gangfeld.";
                else if (g.used==g.budget && g.tile[p]==' ' && c!=' ')
                    msg="Alle Spiegel verbaut. X entfernt einen Spiegel.";
                else { edit(&g,p,c); msg="Enter feuert den Laser. X entfernt den Spiegel."; }
                break;
            }
            case 'r':
                for (int j=0;j<N;j++) if (g.tile[j]!='#') edit(&g,j,' ');
                p=START+1; msg="Labyrinth zurueckgesetzt."; break;
            case 'h':
                msg="Alle Spiegel sitzen richtig. Enter feuert.";
                for (int j=0;j<N;j++) {
                    if (g.solution[j] && g.tile[j]!=g.solution[j]) {
                        g.hints++; p=j; msg=g.solution[j]=='/'?"Hier fehlt /":"Hier fehlt \\"; break;
                    }
                }
                break;
            default:
                if (enter) {
                    memset(g.beam,0,N);
                    memset(g.link,0,N);
                    draw(&g,round,"Feuer!");
                    g.won=fire(&g,true);
                    if (g.won) {
                        player.points+=reward(&g);
                        player.wins++;
                        rank_player(player);
                        if (!storage_error) storage_error=!save_scores();
                    }
                    msg="Der Strahl wurde blockiert. Pruefe den letzten Abschnitt.";
                }
        }
        if (p/W>0 && p/W<H-1 && p%W>0 && p%W<W-1) g.cursor=p;
    }
    endwin();
    return 0;
}

#include <errno.h>
#include <limits.h>
#include <unistd.h>

typedef struct {
    char name[13];
    int points, wins;
} Player;

static Player top[10], player;
static bool storage_error, new_player;
static char scorefile[PATH_MAX];

static void rank_player(Player entry) {
    int pos=0;
    while (pos<10 && strcmp(top[pos].name,entry.name)) pos++;
    if (pos<10 && top[pos].points>=entry.points) return;
    if (pos==10) {
        if (entry.points<=top[9].points) return;
        pos=9;
    }
    while (pos && top[pos-1].points<entry.points) {
        top[pos]=top[pos-1];
        pos--;
    }
    top[pos]=entry;
}

static bool load_scores(void) {
    const char *home=getenv("HOME");
    if (!home || !*home || snprintf(scorefile,sizeof scorefile,"%s/.laserdome-scores",home)
            >=(int)sizeof scorefile) return false;
    FILE *f=fopen(scorefile,"r");
    if (!f) return errno==ENOENT;
    char line[128];
    while (fgets(line,sizeof line,f)) {
        Player e={0};
        char extra;
        if (sscanf(line,"%12[A-Z0-9_-] %9d %9d %c",e.name,&e.points,&e.wins,&extra)==3
                && e.points>0 && e.wins>0) rank_player(e);
    }
    bool ok=!ferror(f);
    return fclose(f)==0 && ok;
}

static bool save_scores(void) {
    char tmp[PATH_MAX+12];
    snprintf(tmp,sizeof tmp,"%s.XXXXXX",scorefile);
    int fd=mkstemp(tmp);
    if (fd<0) return false;
    FILE *f=fdopen(fd,"w");
    if (!f) { close(fd); unlink(tmp); return false; }
    bool ok=true;
    for (int i=0;i<10 && top[i].points;i++)
        if (fprintf(f,"%s %d %d\n",top[i].name,top[i].points,top[i].wins)<0) ok=false;
    if (fclose(f)==0 && ok && rename(tmp,scorefile)==0) return true;
    unlink(tmp);
    return false;
}

static int reward(const Game *g) {
    int value=g->budget*100-50*(g->shots-1)-100*g->hints;
    return value<100?100:value;
}

static bool leaderboard(bool signup) {
    for (;;) {
        erase();
        int y=(LINES-22)/2,x=(COLS-62)/2;
        if (y>=0 && LINES>=22 && COLS>=62) {
            attrset(COLOR_PAIR(ICE)|A_BOLD);
            mvaddstr(y,x+9,"///  L A S E R D O M E    //    TOP 10  ///");
            attrset(COLOR_PAIR(MUTED));
            mvaddstr(y+2,x+7,"RANG    SPIELER             RUNDEN      PUNKTE");
            mvhline(y+3,x+7,'-',46);
            for (int i=0;i<10;i++) {
                Player e=top[i];
                bool mine=e.points && !strcmp(e.name,player.name);
                attrset(COLOR_PAIR(mine?GREEN:i==0?GOLD:e.points?TEXT:MUTED)|A_BOLD);
                mvprintw(y+4+i,x+7,"%c %02d    %-12s",mine?'>':' ',i+1,e.points?e.name:"---");
                if (e.points) mvprintw(y+4+i,x+32,"%9d   %9d",e.wins,e.points);
            }
            attrset(COLOR_PAIR(MUTED));
            mvhline(y+14,x+7,'-',46);
            attrset(COLOR_PAIR(ICE)|A_BOLD);
            if (signup) {
                mvprintw(y+16,x+12,"DEIN NAME   [ %-12s ]",player.name);
                if (strlen(player.name)<12) mvaddch(y+16,x+26+strlen(player.name),'_');
                attrset(COLOR_PAIR(GOLD)|A_BOLD);
                mvprintw(y+18,x+7,"Stufe  [<]  %s  [>]    Start mit %2d Spiegeln",
                         mode_name[mode],initial[mode]);
                keys(y+19,x+10,"Enter","Start");
                keys(y+19,x+34,"Esc","Ende");
                mvaddstr(y+17,x+12,"1-12 Zeichen   A-Z  0-9  -  _");
            } else {
                mvprintw(y+16,x+7,"Aktuell   %-12s  %9d   %9d",player.name,player.wins,player.points);
                keys(y+19,x+7,"T","Zurueck");
                keys(y+19,x+25,"P","Neuer Spieler");
                keys(y+19,x+46,"Q","Ende");
            }
            if (storage_error) mvaddstr(y+20,x+7,"Speichern nicht moeglich. Nur diese Sitzung.");
        } else mvaddstr(0,0,"Bitte Terminal auf 62 x 22 vergroessern. Esc beendet.");
        refresh();
        int k=getch();
        if (k==27) return !signup;
        if (LINES<22 || COLS<62) continue;
        if (k>='a' && k<='z') k-='a'-'A';
        bool enter=k=='\n' || k=='\r' || k==KEY_ENTER;
        if (!signup) {
            if (k=='Q') return false;
            if (k=='T' || enter) return true;
            if (k=='P') { player=(Player){0}; signup=true; new_player=true; }
            continue;
        }
        if (k==KEY_LEFT || k=='<') mode=(mode+MODES-1)%MODES;
        if (k==KEY_RIGHT || k=='>') mode=(mode+1)%MODES;
        size_t n=strlen(player.name);
        if (enter && n) return true;
        if ((k==KEY_BACKSPACE || k==127 || k==8) && n) player.name[n-1]=0;
        if (n<12 && ((k>='A' && k<='Z') || (k>='0' && k<='9') || k=='-' || k=='_'))
            player.name[n]=(char)k;
    }
}

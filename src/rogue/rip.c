/*
 * File for the fun ends
 * Death or a total win
 *
 * @(#)rip.c	3.13 (Berkeley) 6/16/81
 */

#include "curses.h"
#include <sys/time.h>
#include <signal.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/resource.h>
#include <fcntl.h>
#include <pwd.h>
#include "mach_dep.h"
#include "rogue.h"

static char *rip[15] = {		
"                       __________",
"                      /          \\",
"                     /    REST    \\",
"                    /      IN      \\",
"                   /     PEACE      \\",
"                  /                  \\",
"                  |                  |",
"                  |                  |",
"                  |    killed by     |",
"                  |                  |",
"                  |       1980       |",
"                 *|     *  *  *      | *",
"         ________)/\\\\_//(\\/(/\\)/\\//\\/|_)_______",
    0
};

char	*killname();

/*
 * death:
 *	Do something really fun when he dies
 */

/*
 * end_term:
 *	A SIGTERM that comes while the game is ending ends what is left
 *	of it, not the process: the player is no longer asked for
 *	anything, and the score is written as if the player had gone on
 */
static void
end_term(sig)
int sig;
{
    static int null = -1;

    if (sig == 0)			/* set up, ready for the signal */
	null = open("/dev/null", O_RDONLY);
    else
    {
	term_seen = TRUE;
	if (null >= 0)
	    dup2(null, 0);		/* every read from now on ends */
    }
}

/*
 * end_on_term:
 *	From here on, let a SIGTERM end the game's waits instead of the
 *	game, and ignore a hangup, an interrupt and a quit, any of which
 *	would end it unscored.  It is called by everything that ends a
 *	game, before the first wait for the player.
 */
end_on_term()
{
    struct sigaction sa;
    static bool done = FALSE;

    if (done)
	return;
    done = TRUE;
    end_term(0);
    memset((char *) &sa, 0, sizeof sa);
    sa.sa_handler = end_term;		/* without SA_RESTART: reads end */
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, (struct sigaction *) NULL);
    signal(SIGHUP, SIG_IGN);		/* not auto_save(): the game is over */
    signal(SIGINT, SIG_IGN);		/* nor quit(), nor an end unscored */
    signal(SIGQUIT, SIG_IGN);
}

/*
 * last_words:
 *	The hero is dying for good: end the game as any ending does, and
 *	let a message still showing wait for the player here, not in
 *	readchar(), whose end of input would end the game unscored
 */
static void
last_words()
{
    end_on_term();
    if (mpos)
    {
	wmove(cw, 0, mpos);
	waddstr(cw, morestr);
	draw(cw);
	rg_space();
	mpos = 0;
    }
}

int term_seen = FALSE;

death(monst)
register short monst;
{
    register char **dp = rip, *killer; 	/**replace w rip**/
    register struct tm *lt;
    long date;
    char buf[80];
    struct tm *localtime();

    if (ISWEARING(R_RESURRECT)) {
	int die = TRUE;

	if (resurrect-- == 0) {
	    last_words();
	    msg("You've run out of lives.");
	}
	else if (!save_resurrect(ring_value(R_RESURRECT))) {
	    last_words();
	    msg("Your attempt to return from the grave fails.");
	}
	else {
	    register struct linked_list *item;
	    register struct linked_list *next_item;
	    register struct object *obj;
	    register int rm, flags, cnt;
	    coord pos;

	    die = FALSE;
	    msg("You feel sudden warmth and then nothingness.");
	    teleport();
	    if (ring_value(R_RESURRECT) > 0) {
		pstats.s_hpt = 2 * pstats.s_const;
		pstats.s_const = max(pstats.s_const - 1, 3);
	    }
	    else {
		for (item=pack; item!=NULL; item=next_item) {
		    obj = (struct object *) ldata(item);
		    if (obj->o_flags & ISOWNED || obj->o_flags & ISPROT) {
			next_item = next(item);
			continue;
		    }
		    flags = obj->o_flags;
		    obj->o_flags &= ~ISCURSED;
		    if (obj == cur_armor)
			cur_armor = NULL;
		    dropcheck(obj);
		    obj->o_flags = flags;
		    next_item = next(item);
		    detach(pack, item);
		    freeletter(item);
		    attach(lvl_obj, item);
		    inpack--;
		    if (obj->o_type == ARTIFACT)
			has_artifact &= ~(1 << obj->o_which);
		    cnt = 0;
		    do {
			rm = rnd_room();
		        rnd_pos(&rooms[rm], &pos);
		    } until (winat(pos.y, pos.x) == FLOOR || ++cnt > 500);
		    if (cnt > 500)
			pos = hero;
		    mvaddch(pos.y, pos.x, obj->o_type);
		    obj->o_pos = pos;
		}
		pstats.s_hpt = pstats.s_const;
		pstats.s_const = max(pstats.s_const - roll(2,2), 3);
	    }
	    pstats.s_lvl = max(pstats.s_lvl, 1);
	    no_command += 2 + rnd(4);
	    if (on(player, ISHUH))
		lengthen(unconfuse, rnd(8)+HUHDURATION);
	    else
		fuse(unconfuse, 0, rnd(8)+HUHDURATION, AFTER);
	    turn_on(player, ISHUH);
	    light(&hero);
	}
	if (die) {
	    end_on_term();
	    wmove(cw, mpos, 0);
	    waddstr(cw, morestr);
	    draw(cw);
	    rg_space();
	}
	else
	    return;
	}
    end_on_term();			/* the hero is not coming back */
    time(&date);
    lt = localtime(&date);
    clear();
    wclear(cw);
    move(8, 0);
    while (*dp)
	printw("%s\n", *dp++);
    mvaddstr(14, 28-((strlen(whoami)+1)/2), whoami);
    sprintf(buf, "%ld Points", pstats.s_exp );
    mvaddstr(15, 28-((strlen(buf)+1)/2), buf);
    killer = killname(monst);
    mvaddstr(17, 28-((strlen(killer)+1)/2), killer);
    mvaddstr(18, 26, (sprintf(prbuf, "%4d", 1900 + lt->tm_year), prbuf));
    move(LINES-1, 0);
    idenpack();
    wrefresh(cw);
    refresh();
    if (in_flight != NULL)	/* what killed him is still in the air */
	discard(in_flight);
    score(pstats.s_exp, KILLED, monst);
    exit(0);
}

/*
 * score -- figure score and post it.
 */

/* VARARGS2 */
score(amount, flags, monst)
long amount;
short monst;
{
    static struct sc_ent {
	long sc_score;
	char sc_name[76];
	long sc_gold;
	int sc_flags;
	int sc_level;
	int sc_uid;
	short sc_artifacts;
	short sc_monster;
    } top_ten[10];
    register struct sc_ent *scp;
    register int i;
    bool unread, locked = TRUE;
    char *why = "could not be read";
    register struct sc_ent *sc2;
    register FILE *outf;
    register char *killer;
    register int prflags = 0;
    register int fd;
    sigset_t hold, omask;
    static char *reason[] = {
	"killed",
	"quit",
	"a winner",
	"a total winner"
    };
    int	endit();
    char *packend;
    extern int fd_score;
    struct passwd *pp, *getpwuid();

    end_on_term();
    if (!rg_result(amount, flags, monst))
	mvaddstr(LINES - 2, 0, "Sorry, no record of this game could be written.");
    signal(SIGHUP, SIG_IGN);
#if defined(BSD4)
    (void) TtySetOriginalChars();
#endif
#if defined(USGV3) || defined(USGV5)
    noraw();
    nl();
#endif
    if (flags != WINNER && flags != TOTAL && flags != SCOREIT) {
	if (flags == CHICKEN)
	    packend = "when you quit";
	else
	    packend = "at your untimely demise";
	mvaddstr(LINES - 1, 0, retstr);
	refresh();
	getnstr(prbuf, LINELEN - 1);
	showpack(packend);
    }

    /*
     * Open file and read list
     */

    if (fd_score < 0)
	return;

    outf = fdopen(fd_score, "w");

    for (scp = top_ten; scp < &top_ten[10]; scp++)
    {
	scp->sc_score = 0L;
	for (i = 0; i < 76; i++)
	    scp->sc_name[i] = rnd(255);
	scp->sc_gold = 0L;
	scp->sc_flags = RN;
	scp->sc_level = RN;
	scp->sc_monster = RN;
	scp->sc_artifacts = 0;
	scp->sc_uid = RN;
    }

    if (flags != SCOREIT)
    {
	mvaddstr(LINES - 1, 0, retstr);
	refresh();
	fflush(stdout);
	getnstr(prbuf, LINELEN - 1);
    }
    if (wizard) {
	if (strncmp(prbuf, "edit", 4) == 0)
	    prflags = 1;
	else if (strncmp(prbuf, "force", 5) == 0)
	    prflags = 2;
    }

    /*
     * Hold back a hangup or a terminate until the table is written: a
     * terminate cuts short each of hold_sc()'s waits, and enough of
     * them would give up the lock, and the score with it.
     */
    sigemptyset(&hold);
    sigaddset(&hold, SIGHUP);
    sigaddset(&hold, SIGTERM);
    if (prflags == 0)
	sigprocmask(SIG_BLOCK, &hold, &omask);
    if (!waswizard || prflags != 0)
	locked = hold_sc(fd_score);	/* closing the file lets it go */
    i = encread((char *) top_ten, sizeof top_ten, fd_score);
    unread = i < 0;			/* a table not read is not written */
    if (!locked && !unread)		/* nor is one another game holds */
    {
	unread = TRUE;
	why = "was kept locked";
    }
    for (scp = sc2 = top_ten; scp < &top_ten[10]; scp++)
	if ((char *) (scp + 1) - (char *) top_ten <= i && scp->sc_score != 0
	    && scp->sc_flags >= 0 && scp->sc_flags <= 3
	    && scp->sc_monster >= D_FIRE && scp->sc_monster <= NUMMONST + 1)
		*sc2++ = *scp;
    while (sc2 < &top_ten[10])
	sc2++->sc_score = 0;
    /*
     * Insert player in list if need be
     */
    if (!waswizard && !unread)
    {
	struct	sc_ent	*sc3;
	int uid = geteuid();
	char name[3*LINELEN];
	for (scp = top_ten; scp < &top_ten[10]; scp++) {
	    if (amount > scp->sc_score)
		break;
	    else if(scp->sc_uid == uid)
		scp = &top_ten[9];
	}
	if (scp < &top_ten[10])
	{
	    for(sc3 = scp; sc3 < &top_ten[10]; sc3++)
		if(sc3->sc_uid == uid){
		    for (sc2 = sc3; sc2 < &top_ten[9]; sc2++)
			*sc2 = *(sc2 + 1);
		    top_ten[9].sc_score = 0L;
		    for (i = 0; i < 76; i++)
			top_ten[9].sc_name[i] = rnd(255);
		    top_ten[9].sc_gold = 0L;
		    top_ten[9].sc_flags = RN;
		    top_ten[9].sc_level = RN;
		    top_ten[9].sc_monster = RN;
		    top_ten[9].sc_artifacts = 0;
		    top_ten[9].sc_uid = RN;
		    sc3--;
		}
	    for (sc2 = &top_ten[9]; sc2 > scp; sc2--)
		*sc2 = *(sc2-1);
	    scp->sc_score = amount;
	    scp->sc_gold = purse;
	    scp->sc_uid = getuid();
	    strcpy(name, whoami);
	    if ((pp = getpwuid(scp->sc_uid)) == NULL) {
		sprintf(prbuf, " (%d)", scp->sc_uid);
		strcat(name, prbuf);
	    }
	    else {
		sprintf(prbuf, " (%s)", pp->pw_name);
		if (strcmp(name, pp->pw_name))
		    strcat(name, prbuf);
	    }
	    sprintf(prbuf, ", Level %d %s", pstats.s_lvl, 
			cnames[player.t_ctype][min(pstats.s_lvl,11) - 1]);
	    strcat(name, prbuf);
	    strncpy(scp->sc_name, name, 75);
	    scp->sc_name[75] = '\0';
	    scp->sc_flags = flags;
	    if (flags == WINNER || flags == TOTAL)
		scp->sc_level = max_level;
	    else
		scp->sc_level = level;
	    scp->sc_monster = monst;
	    scp->sc_artifacts = picked_artifact;
	}
    }
    if (prflags == 0)
    {
	put_scores((char *) top_ten, sizeof top_ten, outf,
	    !waswizard && !unread);
	sigprocmask(SIG_SETMASK, &omask, (sigset_t *) NULL);
    }
    if (flags != SCOREIT) {
	clear();
	refresh();
	endwin();
    }
    /*
     * Print the list
     */
    if (unread)
	printf("\nThe score file %s, and %s.\n", why,
	    waswizard ? "is left as it is" : "this score is not in it");
    printf("\nTop Ten Adventurers:\nRank\tScore\tGold\t\tName\n");
    for (scp = top_ten; scp < &top_ten[10]; scp++) {

	if (scp->sc_score) {
	    scp->sc_name[75] = '\0';
	    for (i = 0; scp->sc_name[i] != '\0'; i++)
		if (scp->sc_name[i] < ' ' || scp->sc_name[i] > '~')
		    scp->sc_name[i] = '?';
	    printf("%d\t%ld\t%ld\t%s:\n", (int) (scp - top_ten) + 1,
		scp->sc_score, scp->sc_gold, scp->sc_name);
	    if (scp->sc_artifacts) {
		char things[60];
		int  i;
		bool first = TRUE;

		things[0] = '\0';
		for (i = 0; i <= MAXARTIFACT; i++) {
		    if (scp->sc_artifacts & (1 << i)) {
			if (strlen(things))
			    strcat(things, ", ");
			if (first) {
			    strcat(things, "retrieved ");
			    first = FALSE;
			}
			if (55 - strlen(things) < strlen(arts[i].ar_name)) {
			    printf("\t\t\t%s\n", things);
			    things[0] = '\0';
		        }
			strcat(things, arts[i].ar_name);
		    }
		}
		if (strlen(things)) 
		    printf("\t\t\t%s,", things);
		putchar('\n');
	    }
	    printf("\t\t\t%s on level %d", 
		reason[scp->sc_flags], scp->sc_level);
	    if (scp->sc_flags == 0) {
		printf(" by");
		killer = killname(scp->sc_monster);
		printf(" %s", killer);
	    }
	    if (prflags == 1)
	    {
		fflush(stdout);
		if (fgets(prbuf, LINELEN, stdin) != NULL && prbuf[0] == 'd')
		{
		    for (sc2 = scp; sc2 < &top_ten[9]; sc2++)
			*sc2 = *(sc2 + 1);
		    top_ten[9].sc_score = 0L;
		    for (i = 0; i < 76; i++)
			top_ten[9].sc_name[i] = rnd(255);
		    top_ten[9].sc_gold = 0L;
		    top_ten[9].sc_flags = RN;
		    top_ten[9].sc_level = RN;
		    top_ten[9].sc_monster = RN;
		    scp--;
		}
	    }
	    else if (prflags == 2)
	    {
		if (scp == top_ten)
	            scp->sc_artifacts = 1;
		  
		printf(". (zapped)\n");
	    }
	    else
		printf(".\n");
	}
    }
    if (prflags != 0)
	put_scores((char *) top_ten, sizeof top_ten, outf, !unread);
}

/*
 * put_scores:
 *	Update the list file: write the table back over the score file,
 *	if it has changed, and close the file, which lets go of the lock.
 */
put_scores(table, size, outf, changed)
char *table;
unsigned int size;
FILE *outf;
int changed;
{
    struct rlimit lim;
    sigset_t set, oset;

    if (changed
	&& !(getrlimit(RLIMIT_FSIZE, &lim) == 0
	    && lim.rlim_cur < size + 12 * sizeof (int)))
    {
	sigemptyset(&set);
	sigaddset(&set, SIGINT);
	sigaddset(&set, SIGHUP);
	sigaddset(&set, SIGTERM);
	sigaddset(&set, SIGQUIT);
	sigprocmask(SIG_BLOCK, &set, &oset);
	fseek(outf, 0L, 0);
	encwrite(table, size, outf);
	fflush(outf);
	sigprocmask(SIG_SETMASK, &oset, (sigset_t *) NULL);
    }
    fclose(outf);
}

/*
 * hold_sc:
 *	Lock the score file.  The lock goes when the file is closed.
 *	Return TRUE if the file could be locked.
 */
hold_sc(fd)
int fd;
{
    register int cnt;
    static struct flock fl;

    fl.l_type = F_WRLCK;
    for (cnt = 0; fcntl(fd, F_SETLK, &fl) < 0; cnt++)
    {
	if (cnt == 10)
	    return FALSE;
	sleep(1);
    }
    return TRUE;
}

total_winner()
{
    register struct linked_list *item;
    register struct object *obj;
    register int worth, oldpurse;
    register char c;
    struct linked_list *bag = NULL;

    end_on_term();
    clear();
    standout();
    addstr("                                                               \n");
    addstr("  @   @               @   @           @          @@@  @     @  \n");
    addstr("  @   @               @@ @@           @           @   @     @  \n");
    addstr("  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n");
    addstr("   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n");
    addstr("      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n");
    addstr("  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n");
    addstr("   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n");
    addstr("                                                               \n");
    addstr("     Congratulations, you have made it to the light of day!    \n");
    standend();
    addstr("\nYou have joined the elite ranks of those who have escaped the\n");
    addstr("Dungeons of Doom alive.  You journey home and sell all your loot at\n");
    addstr("a great profit and are admitted to the fighters guild.\n");
    mvaddstr(LINES - 1, 0, spacemsg);
    refresh();
    rg_space();
    clear();
    idenpack();
    oldpurse = purse;
    mvaddstr(0, 0, "   Worth  Item");
    for (c = 'a', item = pack; item != NULL; c++, item = next(item)) {
	obj = (struct object *) ldata(item);
	worth = get_worth(obj);
	purse += worth;
	if (obj->o_type == ARTIFACT && obj->o_which == TR_PURSE) 
	    bag = obj->art_stats.t_art;
	mvprintw(c - 'a' + 1, 0, "%c) %8d  %s", c, 
		worth, inv_name(obj, FALSE));
    }
    if (bag != NULL) {
	mvaddstr(LINES - 1, 0, morestr);
	refresh();
	rg_space();
	clear();
	mvprintw(0, 0, "Contents of the Magic Purse of Yendor:\n");
	for (c = 'a', item = bag; item != NULL; c++, item = next(item)) {
	    obj = OBJPTR(item);
	    worth = get_worth(obj);
	    whatis(item);
	    purse += worth;
	    mvprintw(c - 'a' + 1, 0, "%c) %8d %s\n", c, 
			worth, inv_name(obj, FALSE));
	}
    }
    mvprintw(c - 'a' + 1, 0,"   %6d  Gold Pieces          ", oldpurse);
    refresh();
    if (has_artifact == 255) 
	score(pstats.s_exp, TOTAL, 0);
    else
	score(pstats.s_exp, WINNER, 0);
    exit(0);
}

char *
killname(monst)
register short monst;
{
    static char mons_name[80];

    if (monst >= 0) {
	switch (monsters[monst].m_name[0]) {
	    case 'a':
	    case 'e':
	    case 'i':
	    case 'o':
	    case 'u':
		sprintf(mons_name, "an %s", monsters[monst].m_name);
		break;
	    default:
		sprintf(mons_name, "a %s", monsters[monst].m_name);
	}
	return(mons_name);
    }
    else
	switch (monst)
	{
	    case D_ARROW:
		return "an arrow";
	    case D_DART:
		return "a dart";
	    case D_BOLT:
		return "a bolt";
	    case D_POISON:
		return "poison";	/* Cursed healing potion */
	    case D_POTION:
		return "a cursed potion";
	    case D_PETRIFY:
		return "petrification";
	    case D_SUFFOCATION:
		return "suffocation";
	    case D_INFESTATION:
		return "a parasite";
	    case D_DROWN:
		return "drowning";
	    case D_FALL:
		return "falling";
	    case D_FIRE:
		return "slow boiling in oil";
	}
}

/*
 * showpack:
 *	Display the contents of the hero's pack
 */
showpack(howso)
char *howso;
{
	reg char *iname;
	reg int cnt, worth, ch, oldpurse;
	reg struct linked_list *item;
	reg struct object *obj;
	struct linked_list *bag = NULL;

	cnt = 1;
	clear();
	mvprintw(0, 0, "Contents of your pack %s:\n",howso);
	ch = 'a';
	oldpurse = purse;
	purse = 0;
	for (item = pack; item != NULL; item = next(item)) {
		obj = OBJPTR(item);
		worth = get_worth(obj);
		whatis(item);
		purse += worth;
		if (obj->o_type == ARTIFACT && obj->o_which == TR_PURSE)
			bag = obj->art_stats.t_art;
		iname = inv_name(obj, FALSE);
		mvprintw(cnt, 0, "%c) %s\n",ch,iname);
		ch += 1;
		if (++cnt > LINES - 5 && next(item) != NULL) {
			cnt = 1;
			mvaddstr(LINES - 1, 0, morestr);
			refresh();
			rg_space();
			clear();
		}
	}
	if (bag != NULL) {
		mvaddstr(LINES - 1, 0, morestr);
		refresh();
		rg_space();
		clear();
		cnt = 1;
		ch = 'a';
		mvprintw(0, 0, "Contents of the Magic Purse of Yendor %s:\n",
			howso);
		for (item = bag; item != NULL; item = next(item)) {
			obj = OBJPTR(item);
			worth = get_worth(obj);
			whatis(item);
			purse += worth;
			mvprintw(cnt, 0, "%c) %s\n", ch, inv_name(obj, FALSE));
			ch += 1;
			if (++cnt > LINES - 5 && next(item) != NULL) {
				cnt = 1;
				mvaddstr(LINES - 1, 0, morestr);
				refresh();
				rg_space();
				clear();
			}
		}
	}
	mvprintw(cnt + 1,0,"Carrying %d gold pieces", oldpurse);
	mvprintw(cnt + 2,0,"Carrying objects worth %d gold pieces", purse);
	purse += oldpurse;
	refresh();
}

void byebye()
{
    if (rg_playing())		/* a file being played back is cut short */
	rg_refuse("Sorry, saved game was not played back.");
    if (!isendwin()) {
        clear();
	endwin();
    }
    printf("\n");
#if defined(BSD4)
    (void) TtySetOriginalChars();
#endif
    exit(0);
}

/*
 * save_resurrect: 
 *	chance of resurrection according to modifed D&D probabilities
 */
save_resurrect(bonus)
int bonus;
{
    register need, adjust;

    adjust = pstats.s_const + bonus - luck;
    if (adjust > 17)
	return TRUE;
    else if (adjust < 14)
	need = 5 * (adjust + 5);
    else
	need = 90 + 2 * (adjust - 13);
    return (roll(1, 100) < need);
}

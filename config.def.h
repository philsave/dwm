/* See LICENSE file for copyright and license details. */

#include <X11/XF86keysym.h>

/* appearance */
static const unsigned int borderpx       = 2;        /* border pixel of windows */
static const unsigned int snap           = 32;       /* snap pixel */
static const unsigned int gappih         = 5;        /* horiz inner gap between windows */
static const unsigned int gappiv         = 5;        /* vert inner gap between windows */
static const unsigned int gappoh         = 10;       /* horiz outer gap between windows and screen edge */
static const unsigned int gappov         = 10;       /* vert outer gap between windows and screen edge */
static       int smartgaps               = 0;        /* 1 means no outer gap when there is only one window */
static const int swallowfloating         = 0;        /* 1 means swallow floating windows by default */
static const unsigned int systraypinning = 0;        /* 0: sloppy systray follows selected monitor, >0: pin systray to monitor X */
static const unsigned int systrayonleft  = 0;        /* 0: systray in the right corner, >0: systray on left of status text */
static const unsigned int systrayspacing = 2;        /* systray spacing */
static const int systraypinningfailfirst = 1;        /* 1: if pinning fails, display systray on the first monitor, False: display systray on the last monitor*/
static const int showsystray             = 1;        /* 0 means no systray */
static const int showbar                 = 1;        /* 0 means no bar */
static const int topbar                  = 1;        /* 0 means bottom bar */
static const char *fonts[]          = { "Hack:size=10" };
static const char dmenufont[]       = "Hack:size=10";
static char normbgcolor[]           = "#222222";
static char normbordercolor[]       = "#444444";
static char normfgcolor[]           = "#bbbbbb";
static char selfgcolor[]            = "#eeeeee";
static char selbordercolor[]        = "#005577";
static char selbgcolor[]            = "#005577";
static char *colors[][3] = {
       /*               fg           bg           border   */
       [SchemeNorm] = { normfgcolor, normbgcolor, normbordercolor },
       [SchemeSel]  = { selfgcolor,  selbgcolor,  selbordercolor  },
};

/* tagging */
static const char *tags[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9" };

static const Rule rules[] = {
	/* xprop(1):
	 *	WM_CLASS(STRING) = instance, class
     *	WM_NAME(STRING) = title
     */
	/* class              instance  title           tags mask  isfloating  isterminal  noswallow  monitor */
	{ "Gimp",             NULL,     NULL,           0,         1,          0,           0,        -1 },
	{ "Firefox",          NULL,     NULL,           1 << 8,    0,          0,          -1,        -1 },
	{ "st-256color",      NULL,     NULL,           0,         0,          1,           0,        -1 },
	{ NULL,               NULL,     "Event Tester", 0,         0,          0,           1,        -1 }, /* xev */
};

/* layout(s) */
static const float mfact     = 0.55; /* factor of master area size [0.05..0.95] */
static const int nmaster     = 1;    /* number of clients in master area */
static const int resizehints = 1;    /* 1 means respect size hints in tiled resizals */
static const int lockfullscreen = 1; /* 1 will force focus on the fullscreen window */
static const int refreshrate = 120;  /* refresh rate (per second) for client move/resize */

#define FORCE_VSPLIT 1  /* nrowgrid layout: force two clients to always split vertically */
#include "vanitygaps.c"

static const Layout layouts[] = {
	/* symbol     arrange function */
	{ "[]=",      tile },    /* first entry is default */
	{ "[M]",      monocle },
	{ "[@]",      spiral },
	{ "[\\]",     dwindle },
	{ "H[]",      deck },
	{ "TTT",      bstack },
	{ "===",      bstackhoriz },
	{ "HHH",      grid },
	{ "###",      nrowgrid },
	{ "---",      horizgrid },
	{ ":::",      gaplessgrid },
	{ "|M|",      centeredmaster },
	{ ">M>",      centeredfloatingmaster },
	{ "><>",      NULL },    /* no layout function means floating behavior */
	{ NULL,       NULL },
};

#include "shiftview.c"

/* key definitions */
#define MODKEY Mod4Mask
#define TAGKEYS(KEY,TAG) \
	{ MODKEY,                       KEY,      view,           {.ui = 1 << TAG} }, \
	{ MODKEY|ControlMask,           KEY,      toggleview,     {.ui = 1 << TAG} }, \
	{ MODKEY|ShiftMask,             KEY,      tag,            {.ui = 1 << TAG} }, \
	{ MODKEY|ControlMask|ShiftMask, KEY,      toggletag,      {.ui = 1 << TAG} },
#define STACKKEYS(MOD,ACTION) \
	{ MOD, XK_j,     ACTION##stack, {.i = INC(+1) } }, \
	{ MOD, XK_k,     ACTION##stack, {.i = INC(-1) } }, \
/*	{ MOD, XK_grave, ACTION##stack, {.i = PREVSEL } }, \ */
/*	{ MOD, XK_q,     ACTION##stack, {.i = 0 } }, \ */
/*	{ MOD, XK_a,     ACTION##stack, {.i = 1 } }, \ */
/*	{ MOD, XK_z,     ACTION##stack, {.i = 2 } }, \ */
/*	{ MOD, XK_x,     ACTION##stack, {.i = -1 } }, */

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

/* commands */
static char dmenumon[8]; /* component of dmenucmd, manipulated in spawn() */
static const char *dmenucmd[] = { "dmenu_run", "-m", dmenumon, "-fn", dmenufont, "-nb", normbgcolor, "-nf", normfgcolor, "-sb", selbordercolor, "-sf", selfgcolor, NULL };
static const char *termcmd[]    = { "st", NULL };
static const char *up_vol[]     = { "pactl", "set-sink-volume", "@DEFAULT_SINK@", "+10%",   NULL };
static const char *down_vol[]   = { "pactl", "set-sink-volume", "@DEFAULT_SINK@", "-10%",   NULL };
static const char *mute_vol[]   = { "pactl", "set-sink-mute",   "@DEFAULT_SINK@", "toggle", NULL };
static const char *play_pause[] = { "playerctl", "play-pause", NULL };
static const char *next_track[] = { "playerctl", "next", NULL };
static const char *prev_track[] = { "playerctl", "previous", NULL };
static const char *brighter[]   = { "brightnessctl", "set", "10%+", NULL };
static const char *dimmer[]     = { "brightnessctl", "set", "10%-", NULL };
static const char *lockcmd[]    = { "slock", NULL };
static const char *filecmd[]    = { "pcmanfm", NULL };
static const char *browsercmd[] = { "firefox", NULL };
static const char *scrcmd[]     = { "screenshot.sh", NULL };
static const char *scrselcmd[]  = { "screenshotsel.sh", NULL };
static const char *scractcmd[]  = { "screenshotact.sh", NULL };

static const Key keys[] = {
	/* modifier                     key           function        argument */
	{ MODKEY,                       XK_d,         spawn,          {.v = dmenucmd } },
	{ MODKEY,                       XK_Return,    spawn,          {.v = termcmd } },
	{ MODKEY,                       XK_e,         spawn,          {.v = filecmd } },
	{ MODKEY,                       XK_w,         spawn,          {.v = browsercmd } },
	{ MODKEY|ShiftMask,             XK_l,         spawn,          {.v = lockcmd } },
    { 0,                            XK_Print,     spawn,          {.v = scrcmd } },
    { ShiftMask,                    XK_Print,     spawn,          {.v = scrselcmd } },
    { Mod1Mask,                     XK_Print,     spawn,          {.v = scractcmd } },

	{ MODKEY,                       XK_b,         togglebar,      {0} },
	STACKKEYS(MODKEY,                             focus)
	STACKKEYS(MODKEY|ShiftMask,                   push)
	{ MODKEY,                       XK_i,         incnmaster,     {.i = +1 } },
	{ MODKEY|ShiftMask,             XK_i,         incnmaster,     {.i = -1 } },
	{ MODKEY,                       XK_h,         setmfact,       {.f = -0.05} },
	{ MODKEY,                       XK_l,         setmfact,       {.f = +0.05} },
	{ MODKEY,                       XK_space,     zoom,           {0} },

	{ MODKEY,                       XK_z,         incrgaps,       {.i = +1 } },
	{ MODKEY,                       XK_x,         incrgaps,       {.i = -1 } },
	{ MODKEY,                       XK_a,         togglegaps,     {0} },
	{ MODKEY|ShiftMask,             XK_a,         defaultgaps,    {0} },

	{ MODKEY,                       XK_Tab,       view,           {0} },
	{ MODKEY,                       XK_q,         killclient,     {0} },

	{ MODKEY,                       XK_t,         setlayout,      {.v = &layouts[0]} }, /* Tile layout */
	{ MODKEY,                       XK_m,         setlayout,      {.v = &layouts[1]} }, /* Monocle */
	{ MODKEY,                       XK_r,         setlayout,      {.v = &layouts[2]} }, /* Spiral */ 
	{ MODKEY|ShiftMask,             XK_r,         setlayout,      {.v = &layouts[3]} }, /* Dwindle */
	{ MODKEY,                       XK_u,         setlayout,      {.v = &layouts[5]} }, /* Bottom stack */
	{ MODKEY,                       XK_o,         setlayout,      {.v = &layouts[6]} }, /* Bottom stack (horizontal) */
    { MODKEY,                       XK_f,         setlayout,      {.v = &layouts[13]} }, /* Floating */
    { MODKEY|ShiftMask,             XK_f,         togglefullscr,  {0} },
	{ MODKEY|ShiftMask,             XK_space,     togglefloating, {0} },

	{ MODKEY,                       XK_0,         view,           {.ui = ~0 } },
	{ MODKEY|ShiftMask,             XK_0,         tag,            {.ui = ~0 } },
	{ MODKEY,                       XK_comma,     focusmon,       {.i = -1 } },
	{ MODKEY,                       XK_period,    focusmon,       {.i = +1 } },
	{ MODKEY|ShiftMask,             XK_comma,     tagmon,         {.i = -1 } },
	{ MODKEY|ShiftMask,             XK_period,    tagmon,         {.i = +1 } },
    { MODKEY,                       XK_Page_Up,   shiftview,      {.i = -1 } },
    { MODKEY,                       XK_Page_Down, shiftview,      {.i = +1 } },
    { MODKEY,                       XK_F5,        xrdb,           {.v = NULL } },

	TAGKEYS(                        XK_1,                         0)
	TAGKEYS(                        XK_2,                         1)
	TAGKEYS(                        XK_3,                         2)
	TAGKEYS(                        XK_4,                         3)
	TAGKEYS(                        XK_5,                         4)
	TAGKEYS(                        XK_6,                         5)
	TAGKEYS(                        XK_7,                         6)
	TAGKEYS(                        XK_8,                         7)
	TAGKEYS(                        XK_9,                         8)

	{ MODKEY|ShiftMask,             XK_q,         quit,           {0} },

    { 0,             XF86XK_AudioMute,            spawn,          {.v = mute_vol } },
    { 0,             XF86XK_AudioLowerVolume,     spawn,          {.v = down_vol } },
    { 0,             XF86XK_AudioRaiseVolume,     spawn,          {.v = up_vol } },
	{ 0,             XF86XK_AudioPlay,            spawn,          {.v = play_pause} },
	{ 0,             XF86XK_AudioNext,            spawn,          {.v = next_track} },
	{ 0,             XF86XK_AudioPrev,            spawn,          {.v = prev_track} },
    { 0,             XF86XK_MonBrightnessDown,    spawn,          {.v = dimmer } },
    { 0,             XF86XK_MonBrightnessUp,      spawn,          {.v = brighter } },
};

/* button definitions */
/* click can be ClkTagBar, ClkLtSymbol, ClkStatusText, ClkWinTitle, ClkClientWin, or ClkRootWin */
static const Button buttons[] = {
	/* click                event mask      button          function        argument */
	{ ClkLtSymbol,          0,              Button1,        setlayout,      {0} },
	{ ClkLtSymbol,          0,              Button3,        setlayout,      {.v = &layouts[2]} },
	{ ClkWinTitle,          0,              Button2,        zoom,           {0} },
	{ ClkStatusText,        0,              Button2,        spawn,          {.v = termcmd } },
	{ ClkClientWin,         MODKEY,         Button1,        movemouse,      {0} },
	{ ClkClientWin,         MODKEY,         Button2,        togglefloating, {0} },
	{ ClkClientWin,         MODKEY,         Button3,        resizemouse,    {0} },
	{ ClkTagBar,            0,              Button1,        view,           {0} },
	{ ClkTagBar,            0,              Button3,        toggleview,     {0} },
	{ ClkTagBar,            MODKEY,         Button1,        tag,            {0} },
	{ ClkTagBar,            MODKEY,         Button3,        toggletag,      {0} },
	{ ClkTagBar,            0,              Button4,        shiftview,      {.i = -1} },
	{ ClkTagBar,            0,              Button5,        shiftview,      {.i = 1} },
};


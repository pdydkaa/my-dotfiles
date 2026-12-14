/* first match in keys[] wins */

#define MODKEY WLR_MODIFIER_LOGO
#define ALT_MODKEY WLR_MODIFIER_ALT

#define TAGKEYS(KEY,SKEY,TAG) \
	{ MODKEY,                    KEY,            view,            {.ui = 1 << TAG} }, \
	{ MODKEY|WLR_MODIFIER_CTRL,  KEY,            toggleview,      {.ui = 1 << TAG} }, \
	{ MODKEY|WLR_MODIFIER_SHIFT, SKEY,           tag,             {.ui = 1 << TAG} }, \
	{ MODKEY|WLR_MODIFIER_CTRL|WLR_MODIFIER_SHIFT,SKEY,toggletag, {.ui = 1 << TAG} }

#define SHCMD(cmd) { .v = (const char*[]){ "/bin/sh", "-c", cmd, NULL } }

static const char *termcmd[] = { "foot", NULL };
static const char *rofi[] = { "rofi", "-show", "drun", NULL };
static const char *volupcmd[]   = { "wpctl", "set-volume", "-l", "1.0", "@DEFAULT_AUDIO_SINK@", "5%+", NULL };
static const char *voldowncmd[] = { "wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", "5%-", NULL };
static const char *volmutecmd[] = { "wpctl", "set-mute", "@DEFAULT_AUDIO_SINK@", "toggle", NULL };
static const char *brupcmd[]    = { "brightnessctl", "set", "10%+", NULL };
static const char *brdowncmd[]  = { "brightnessctl", "set", "10%-", NULL };

static const Key keys[] = {
	{ MODKEY,                    XKB_KEY_space,       spawn,            {.v = rofi} },
        { MODKEY,                    XKB_KEY_p,           spawn,            SHCMD("swayimg ~/Pictures/Reg*") },
	{ MODKEY,                    XKB_KEY_z,		     zoomfit,	       {0} },
	{ MODKEY,                    XKB_KEY_Tab,         focusstackcenter, {.i = +1} },
	{ MODKEY,                    XKB_KEY_k,           focusstackcenter, {.i = -1} },
	{ MODKEY,                    XKB_KEY_f,           togglefullscreen, {0} },  /* dead. firefox has it */
	{ MODKEY,                    XKB_KEY_0,           view,             {.ui = ~0} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_parenright,  tag,              {.ui = ~0} },
	{ MODKEY,                    XKB_KEY_comma,       focusmon,         {.i = WLR_DIRECTION_LEFT} },
	{ MODKEY,                    XKB_KEY_period,      focusmon,         {.i = WLR_DIRECTION_RIGHT} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_less,        tagmon,           {.i = WLR_DIRECTION_LEFT} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_greater,     tagmon,           {.i = WLR_DIRECTION_RIGHT} },
	TAGKEYS(          XKB_KEY_1, XKB_KEY_exclam,                        0),
	TAGKEYS(          XKB_KEY_2, XKB_KEY_at,                            1),
	TAGKEYS(          XKB_KEY_3, XKB_KEY_numbersign,                    2),
	TAGKEYS(          XKB_KEY_4, XKB_KEY_dollar,                        3),
	TAGKEYS(          XKB_KEY_5, XKB_KEY_percent,                       4),
	TAGKEYS(          XKB_KEY_6, XKB_KEY_asciicircum,                   5),
	TAGKEYS(          XKB_KEY_7, XKB_KEY_ampersand,                     6),
	TAGKEYS(          XKB_KEY_8, XKB_KEY_asterisk,                      7),
	TAGKEYS(          XKB_KEY_9, XKB_KEY_parenleft,                     8),
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_q,           quit,             {0} },
	{ MODKEY,                    XKB_KEY_t,           togglerioclock,   {0} }, /* NEW: Toggle clock since bar is gone */

	/* focusdir 0 up 1 left 2 down 3 right. movecanvas 0 left 1 right 2 up 3 down */
	{ MODKEY,                    XKB_KEY_w,           focusdir,         {.ui = 0} },
	{ MODKEY,                    XKB_KEY_a,           focusdir,         {.ui = 1} },
	{ MODKEY,                    XKB_KEY_s,           focusdir,         {.ui = 2} },
	{ MODKEY,                    XKB_KEY_d,           focusdir,         {.ui = 3} },
	{ MODKEY,                    XKB_KEY_Home,        homecanvas,       {0} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Left,        movecanvas,       {.i = 0} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Right,       movecanvas,       {.i = 1} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Up,          movecanvas,       {.i = 2} },
	{ MODKEY|WLR_MODIFIER_SHIFT, XKB_KEY_Down,        movecanvas,       {.i = 3} },
	{ MODKEY,		             XKB_KEY_c,           centerwindow,     {0} },

	{ MODKEY, XKB_KEY_equal, zoom,      {.f =  +0.25f} },
	{ MODKEY, XKB_KEY_minus, zoom,      {.f = -0.25f} },

	/* Media keys */
	{ 0, XKB_KEY_XF86AudioRaiseVolume,  spawn, {.v = volupcmd} },
	{ 0, XKB_KEY_XF86AudioLowerVolume,  spawn, {.v = voldowncmd} },
	{ 0, XKB_KEY_XF86AudioMute,         spawn, {.v = volmutecmd} },
	{ 0, XKB_KEY_XF86MonBrightnessUp,   spawn, {.v = brupcmd} },
	{ 0, XKB_KEY_XF86MonBrightnessDown, spawn, {.v = brdowncmd} },

        /* custom ass keybinds */
        { 0,                                XKB_KEY_F1,             spawn,              SHCMD("wpctl set-mute @DEFAULT_AUDIO_SINK@ toggle") },
        { 0,                                XKB_KEY_F2,             spawn,              SHCMD("wpctl set-volume @DEFAULT_AUDIO_SINK@ 2%-") },
        { 0,                                XKB_KEY_F3,             spawn,              SHCMD("wpctl set-volume @DEFAULT_AUDIO_SINK@ 2%+") },
        { 0,                                XKB_KEY_F5,             spawn,              SHCMD("brightnessctl set 5%-") },
        { 0,                                XKB_KEY_F6,             spawn,              SHCMD("brightnessctl set +5%") },
	{ 0,                                XKB_KEY_Print,          spawn,              SHCMD("grim -g \"$(slurp)\" ~/Pictures/Screenshots/$(date +'%Y%m%d_%H%M%S').png") },
        { MODKEY,                           XKB_KEY_i,              toggleriomode,      {0} },

	{ WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT,XKB_KEY_Terminate_Server, quit, {0} },
#define CHVT(n) { WLR_MODIFIER_CTRL|WLR_MODIFIER_ALT,XKB_KEY_XF86Switch_VT_##n, chvt, {.ui = (n)} }
	CHVT(1), CHVT(2), CHVT(3), CHVT(4), CHVT(5), CHVT(6),
	CHVT(7), CHVT(8), CHVT(9), CHVT(10), CHVT(11), CHVT(12),
};

static const Button buttons[] = {
	{ ClkClient, MODKEY, BTN_LEFT,   moveresize,     {.ui = CurMove} },
	{ ClkClient, MODKEY, BTN_RIGHT,  moveresize,     {.ui = CurResize} },
	{ ClkClient, MODKEY|WLR_MODIFIER_SHIFT, BTN_LEFT, movecanvasmouse, {.f = 1} },
	{ ClkRoot, MODKEY|WLR_MODIFIER_SHIFT, BTN_LEFT, movecanvasmouse, {.f = 1} },
	{ ClkRoot, 0, BTN_LEFT, movecanvasmouse, {.f = 1} },
	{ ClkRoot, 0, BTN_RIGHT, riomenu, {0} },

	{ ClkClient, MODKEY, SCROLL_UP,   zoom, {.f = +0.25f} },
	{ ClkClient, MODKEY, SCROLL_DOWN, zoom, {.f = -0.25f} },

	{ ClkRoot, MODKEY, SCROLL_UP,   zoom, {.f = +0.25f} },
	{ ClkRoot, MODKEY, SCROLL_DOWN, zoom, {.f = -0.25f} },

	{ ClkRoot, 0, SCROLL_UP,   zoom, {.f = +0.25f} },
	{ ClkRoot, 0, SCROLL_DOWN, zoom, {.f = -0.25f} },
};

static const TabletButton tabletbuttons[] = {
	{ 0,            0,                     NULL,       {0} }
};

static const TabletPadButton tabletpadbuttons[] = {
	{ 0,            0,                     NULL,       {0} }
};
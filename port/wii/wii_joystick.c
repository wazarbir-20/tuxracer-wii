#include <malloc.h>
#include <ogc/system.h>
/*
 * Wii input for Tux Racer: replaces joystick.c (same API, see joystick.h)
 * and turns controller buttons into the keys the menus understand.
 *
 * wii_input_frame() is called once per frame from winsys.c.
 *
 * Racing. Steering ("x axis") comes from the GameCube stick, the Nunchuk
 * stick, the D-pad, or the Wiimote held sideways (NES style) and tilted
 * like a steering wheel. Logical buttons are the game's default joystick
 * numbers (game_config.c): 0 = paddle, 1 = trick, 2 = brake, 3 = jump.
 *
 *                 paddle  brake  jump  trick   pause  back
 *   Wiimote side    2       1     A     B        +     HOME
 *   + Nunchuk       A       B     Z     C        +     HOME
 *   GameCube        A       B     X     Y      Start    Z
 *
 * Menus. D-pad / sticks = arrow keys, A or 2 = Enter (A only when the
 * Wiimote does not point at the screen: then A is a mouse click),
 * B / 1 / HOME = Escape. GameCube: A = Enter, B = Escape.
 *
 * Build with EXTRA=-DWII_AUTOTEST for an unattended demo used in Dolphin:
 * it presses Enter regularly in menus and paddles/steers while racing.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <SDL.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <stdio.h>
#include "joystick.h"

enum { LB_PADDLE = 0, LB_TRICK = 1, LB_BRAKE = 2, LB_JUMP = 3, LB_COUNT };

static bool_t buttons[LB_COUNT];
static bool_t continue_down;
static scalar_t axis_x, axis_y;
static u32 prev_wpad, prev_pad;
static int prev_dir_x, prev_dir_y;
static unsigned frame_no;

void init_joystick()
{
    /* WPAD/PAD were initialised by SDL's Wii main(), which already asks
       Wiimote 1 for buttons + accelerometer + IR. */
}

bool_t is_joystick_active()
{
    return True;
}

static void push_key( SDLKey sym )
{
    SDL_Event ev;
    memset( &ev, 0, sizeof ev );
    ev.type = SDL_KEYDOWN;
    ev.key.state = SDL_PRESSED;
    ev.key.keysym.sym = sym;
    ev.key.keysym.unicode = sym < 128 ? sym : 0;
    SDL_PushEvent( &ev );
    ev.type = SDL_KEYUP;
    ev.key.state = SDL_RELEASED;
    SDL_PushEvent( &ev );
}

static scalar_t clampd( scalar_t v )
{
    return v < -1 ? -1 : ( v > 1 ? 1 : v );
}

/* Calibrated Nunchuk stick axis in -1..1 */
static scalar_t nunchuk_axis( joystick_t *js, int x_axis )
{
    int pos = x_axis ? js->pos.x : js->pos.y;
    int c = x_axis ? js->center.x : js->center.y;
    int mn = x_axis ? js->min.x : js->min.y;
    int mx = x_axis ? js->max.x : js->max.y;
    if ( pos >= c ) return mx > c ? clampd( (scalar_t)( pos - c ) / ( mx - c ) ) : 0;
    return c > mn ? clampd( (scalar_t)( pos - c ) / ( c - mn ) ) : 0;
}

void wii_input_frame( int racing, int mode )
{
    WPADData *wd;
    u32 held, pressed, pad_held, pad_pressed;
    bool_t ok, nunchuk, pointing;
    scalar_t x = 0, y = 0;      /* racing axes */
    int dir_x = 0, dir_y = 0;   /* menu directions (-1, 0, 1) */
    int i;

    frame_no++;
    PAD_ScanPads();
    WPAD_ScanPads();

    wd = WPAD_Data( WPAD_CHAN_0 );
    ok = wd && wd->err == WPAD_ERR_NONE;
    held = ok ? wd->btns_h : 0;
    pressed = held & ~prev_wpad;
    prev_wpad = held;
    nunchuk = ok && wd->exp.type == WPAD_EXP_NUNCHUK;
    pointing = ok && wd->ir.valid;

    pad_held = PAD_ButtonsHeld( 0 );
    pad_pressed = pad_held & ~prev_pad;
    prev_pad = pad_held;

    /* Diagnostics in log.txt: heartbeat, mode changes, button presses.
       Every SD write stalls the game, so only in WII_VERBOSE builds. */
#ifdef WII_VERBOSE
    {
        static int last_mode = -1, logged_presses;
        if ( mode != last_mode || frame_no % 300 == 1 ) {
            struct mallinfo mi = mallinfo();
            wii_log( "[mem] heap used %d KB, arena %d KB, mem1 free %d KB, mem2 free %d KB\n",
                     mi.uordblks / 1024, mi.arena / 1024,
                     (int)((u32)SYS_GetArenaHi() - (u32)SYS_GetArenaLo()) / 1024,
                     (int)((u32)SYS_GetArena2Hi() - (u32)SYS_GetArena2Lo()) / 1024 );
            wii_log( "[tuxwii] frame %u mode %d wpad_err %d ir %d exp %d\n",
                     frame_no, mode, wd ? wd->err : -99, pointing,
                     ok ? wd->exp.type : -1 );
            last_mode = mode;
        }
        if ( ( pressed || pad_pressed ) && logged_presses < 100 ) {
            logged_presses++;
            wii_log( "[tuxwii] press wpad %08x pad %04x (frame %u)\n",
                     pressed, pad_pressed, frame_no );
        }
    }
#endif

    for ( i = 0; i < LB_COUNT; i++ ) buttons[i] = False;

    /* ---------- Wiimote (+ Nunchuk) ---------- */
    if ( nunchuk ) {
        buttons[LB_PADDLE] = ( held & WPAD_BUTTON_A ) != 0;
        buttons[LB_BRAKE]  = ( held & WPAD_BUTTON_B ) != 0;
        buttons[LB_JUMP]   = ( held & WPAD_NUNCHUK_BUTTON_Z ) != 0;
        buttons[LB_TRICK]  = ( held & WPAD_NUNCHUK_BUTTON_C ) != 0;
        x = nunchuk_axis( &wd->exp.nunchuk.js, 1 );
        y = -nunchuk_axis( &wd->exp.nunchuk.js, 0 );
        if ( fabs( x ) < 0.2 ) x = 0;
        if ( fabs( y ) < 0.2 ) y = 0;
    } else {
        buttons[LB_PADDLE] = ( held & WPAD_BUTTON_2 ) != 0;
        buttons[LB_BRAKE]  = ( held & WPAD_BUTTON_1 ) != 0;
        buttons[LB_JUMP]   = ( held & WPAD_BUTTON_A ) != 0;
        buttons[LB_TRICK]  = ( held & WPAD_BUTTON_B ) != 0;

        /* Sideways D-pad: physical "up" points left */
        if ( held & WPAD_BUTTON_UP )   x = -1;
        if ( held & WPAD_BUTTON_DOWN ) x = 1;

        /* Steering-wheel tilt: gravity moves onto the Wiimote's long (Y)
           axis; about 35 degrees of tilt gives a full turn. */
        if ( x == 0 && ok ) {
            scalar_t t = clampd( wd->gforce.y / 0.57 );
            if ( fabs( t ) > 0.12 ) x = t;
        }
    }

    /* Menu directions from the D-pad as held upright (pointer style) */
    if ( held & WPAD_BUTTON_UP )    dir_y = -1;
    if ( held & WPAD_BUTTON_DOWN )  dir_y = 1;
    if ( held & WPAD_BUTTON_LEFT )  dir_x = -1;
    if ( held & WPAD_BUTTON_RIGHT ) dir_x = 1;
    if ( nunchuk ) {
        scalar_t nx = nunchuk_axis( &wd->exp.nunchuk.js, 1 );
        scalar_t ny = nunchuk_axis( &wd->exp.nunchuk.js, 0 );
        if ( nx < -0.6 ) dir_x = -1; else if ( nx > 0.6 ) dir_x = 1;
        if ( ny > 0.6 ) dir_y = -1; else if ( ny < -0.6 ) dir_y = 1;
    }

    /* ---------- GameCube pad ---------- */
    {
        s8 sx = PAD_StickX( 0 ), sy = PAD_StickY( 0 );
        if ( abs( sx ) > 12 ) x = clampd( sx / 72.0 );
        if ( abs( sy ) > 12 ) y = -clampd( sy / 72.0 );
        if ( pad_held & PAD_BUTTON_LEFT )  { x = -1; dir_x = -1; }
        if ( pad_held & PAD_BUTTON_RIGHT ) { x = 1;  dir_x = 1; }
        if ( pad_held & PAD_BUTTON_UP )    dir_y = -1;
        if ( pad_held & PAD_BUTTON_DOWN )  dir_y = 1;
        if ( sx < -50 ) dir_x = -1; else if ( sx > 50 ) dir_x = 1;
        if ( sy > 50 ) dir_y = -1; else if ( sy < -50 ) dir_y = 1;
        buttons[LB_PADDLE] |= ( pad_held & PAD_BUTTON_A ) != 0;
        buttons[LB_BRAKE]  |= ( pad_held & PAD_BUTTON_B ) != 0;
        buttons[LB_JUMP]   |= ( pad_held & PAD_BUTTON_X ) != 0;
        buttons[LB_TRICK]  |= ( pad_held & PAD_BUTTON_Y ) != 0;
    }

    continue_down = ( held & ( WPAD_BUTTON_A | WPAD_BUTTON_2 | WPAD_BUTTON_PLUS ) ) ||
                    ( pad_held & ( PAD_BUTTON_A | PAD_BUTTON_START ) );

#ifdef WII_AUTOTEST
    if ( frame_no % 600 == 0 ) {
        int f = 0, ch = 0; Uint16 fmt = 0;
        Mix_QuerySpec( &f, &fmt, &ch );
        fprintf( stderr, "[autotest] frame %u music=%d channels_playing=%d mixer=%dHz/%dch\n",
                 frame_no, Mix_PlayingMusic(), Mix_Playing( -1 ), f, ch );
    }
    /* Unattended demo: Enter every 2 s in menus; paddle and weave in races */
    if ( !racing ) {
        if ( frame_no % 120 == 60 ) push_key( SDLK_RETURN );
        continue_down = ( frame_no % 120 ) < 10;
    } else {
        buttons[LB_PADDLE] = ( frame_no % 90 ) < 45;
        x = sin( frame_no / 40.0 ) * 0.8;
        continue_down = False;
    }
#endif

    axis_x = x;
    axis_y = y;

    /* ---------- keys ---------- */
    if ( ( pressed & WPAD_BUTTON_PLUS ) || ( pad_pressed & PAD_BUTTON_START ) ) {
        push_key( SDLK_p );
    }
    if ( ( pressed & WPAD_BUTTON_HOME ) || ( pad_pressed & PAD_TRIGGER_Z ) ) {
        push_key( SDLK_ESCAPE );
    }

    if ( !racing ) {
        /* Arrow keys on new direction, Enter / Escape on press */
        if ( dir_x != prev_dir_x && dir_x != 0 ) push_key( dir_x < 0 ? SDLK_LEFT : SDLK_RIGHT );
        if ( dir_y != prev_dir_y && dir_y != 0 ) push_key( dir_y < 0 ? SDLK_UP : SDLK_DOWN );
        if ( ( pressed & WPAD_BUTTON_2 ) || ( ( pressed & WPAD_BUTTON_A ) && !pointing ) ||
             ( pad_pressed & PAD_BUTTON_A ) ) {
            push_key( SDLK_RETURN );
        }
        if ( ( pressed & ( WPAD_BUTTON_B | WPAD_BUTTON_1 ) ) || ( pad_pressed & PAD_BUTTON_B ) ) {
            push_key( SDLK_ESCAPE );
        }
    }
    prev_dir_x = dir_x;
    prev_dir_y = dir_y;
}

/* State is refreshed by wii_input_frame() every frame */
void update_joystick()
{
}

scalar_t get_joystick_x_axis()
{
    return axis_x;
}

scalar_t get_joystick_y_axis()
{
    return axis_y;
}

bool_t is_joystick_button_down( int button )
{
    if ( button < 0 || button >= LB_COUNT ) return False;
    return buttons[button];
}

bool_t is_joystick_continue_button_down()
{
    return continue_down;
}

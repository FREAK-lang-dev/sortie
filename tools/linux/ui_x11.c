/* Sortie's window on Linux: the freak_ui_* calls on plain Xlib.
 *
 * FREAK 0.16's runtime only has a Windows window, so on Linux the program is
 * built with the C backend and this file as a shared library:
 *   cc -shared -fPIC -O2 -I<freak>/runtime ui_x11.c -lX11 -o libfreakui_x11.so
 *   freak build src/main.fk --c --link=freakui_x11 --link=X11 --lib-dir=<dir>
 * The binary gets an rpath for --lib-dir and for its own folder, so the .so
 * can ship next to it.
 *
 * Drawing goes into one 32-bit buffer (0x00RRGGBB, which is what a 24-bit
 * TrueColor X server takes as ZPixmap). end_frame sends only the rectangle
 * that changed. poll_events paces the loop to about 60 frames a second and
 * sleeps on the X connection, so an idle window wakes on input.
 *
 * The clipboard (CLIPBOARD selection, UTF-8) lives here too, because only
 * the event loop can answer other programs asking for it. Sortie's host
 * reaches it with load="freakui_x11": freak_x11_clip_set / _request /
 * _state / _text.
 */
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <limits.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include "freak_runtime.h"

enum { EV_QUIT = 1, EV_KEY = 2, EV_CHAR = 3, EV_MOUSE = 4, EV_SCROLL = 5, EV_RESIZE = 6, EV_FOCUS = 7 };
/* Key codes cockpit knows (freak_ui_platform.h, plus 62-68 from Sortie's
   Windows patch: Home, End, Page Up, Page Down, and the /, + and - keys). */
enum { K_ENTER = 37, K_ESCAPE, K_SPACE, K_TAB, K_BACKSPACE, K_DELETE, K_UP, K_DOWN, K_LEFT, K_RIGHT,
       K_SHIFT, K_CTRL, K_ALT, K_F1, K_HOME = 62, K_END, K_PAGE_UP, K_PAGE_DOWN, K_SLASH, K_PLUS, K_MINUS };

typedef struct { int64_t kind, key, pressed, repeat, ch, x, y, button, dy, w, h, gained; } x_event;

#define X_MAX_EVENTS 256
/* Room one X event can need in evs: a key event plus up to 64 characters
   from the input method (on_key's buffer), with a little to spare. */
#define X_EVENT_RESERVE 72
/* About 60 frames a second: poll_events waits out the rest of this. */
#define X_FRAME_NS 16000000L

static Display* xd;
static Window xw;
static Visual* xv;                      /* a 24-bit TrueColor visual, 0xRRGGBB */
static GC xgc;
static XImage* xi;
static XIM xim;
static XIC xic;
static Atom a_delete, a_clip, a_utf8, a_targets, a_text, a_net_name, a_incr;
/* Each paste request gets its own property (four in turn), so a late
   answer to an older request can't touch the one a newer request reads. */
#define X_CLIP_PROPS 4
static Atom a_props[X_CLIP_PROPS];
static Atom clip_prop;
static Atom clip_target;                /* UTF8_STRING, or STRING after a refusal */
static unsigned clip_fresh_n = X_CLIP_PROPS; /* names past SORTIE_CLIP_3 */                  /* the current request's property */
static unsigned clip_req_n;
static uint32_t* px;
static int64_t pw, ph;
static int64_t cl, ct, cr, cb;          /* clip */
static int64_t dl, dt, dr, db;          /* changed since the last end_frame */
static int whole_dirty;
static x_event evs[X_MAX_EVENTS];
static int64_t evn;
static int quit_asked;
static Time last_time;
static struct timespec last_poll;
/* clipboard: what we offer, and what we asked another program for */
static char* clip_mine;
static size_t clip_mine_len;
static int clip_owned;
static char* clip_got;
static int clip_state;                  /* 0 idle, 1 waiting, 2 ready, -1 nothing */
static Time clip_req_time;              /* the request an answer must match */
static struct timespec clip_asked_at;   /* when it was asked (or last heard from) */
/* A paste that gets no answer for this long gives up, so a stuck owner
   can't block every later paste. */
#define X_CLIP_WAIT_MS 3000
/* Big pastes come in INCR chunks; this many bytes at most. */
#define X_CLIP_MAX (64u << 20)
static int clip_incr;                   /* 1 while INCR chunks arrive */
static char* clip_acc;
static size_t clip_acc_len;

static void reset_clip(void) { cl = 0; ct = 0; cr = pw; cb = ph; }

static void mark(int64_t l, int64_t t, int64_t r, int64_t b) {
    if (l < cl) l = cl;
    if (t < ct) t = ct;
    if (r > cr) r = cr;
    if (b > cb) b = cb;
    if (l >= r || t >= b) return;
    if (dl >= dr) { dl = l; dt = t; dr = r; db = b; return; }
    if (l < dl) dl = l;
    if (t < dt) dt = t;
    if (r > dr) dr = r;
    if (b > db) db = b;
}

static void push(x_event e) { if (evn < X_MAX_EVENTS) evs[evn++] = e; }

static XImage* make_image(void) {
    XImage* img = XCreateImage(xd, xv, 24, ZPixmap, 0, (char*)px, (unsigned)pw, (unsigned)ph, 32, (int)(pw * 4));
    /* The buffer holds one 32-bit pixel each; a server that packs depth 24
       into 24 bits per pixel would show it garbled. */
    if (img && img->bits_per_pixel != 32) {
        fprintf(stderr, "Sortie: the X server stores 24-bit color as %d bits per pixel; Sortie needs 32\n", img->bits_per_pixel);
        img->data = NULL; /* px stays ours */
        XDestroyImage(img);
        return NULL;
    }
    if (img) img->byte_order = LSBFirst;
    return img;
}

/* Grows or shrinks the buffer, keeping what overlaps. */
static int resize_to(int64_t w, int64_t h) {
    uint32_t* np = calloc((size_t)(w * h), 4);
    if (!np) return 0;
    for (int64_t row = 0; row < h && row < ph; ++row)
        memcpy(np + row * w, px + row * pw, (size_t)((w < pw ? w : pw) * 4));
    if (xi) { xi->data = NULL; XDestroyImage(xi); }
    free(px);
    px = np; pw = w; ph = h;
    xi = make_image();
    reset_clip();
    whole_dirty = 1;
    return xi != NULL;
}

int64_t freak_ui_create_window_word(freak_word title, int64_t w, int64_t h, int64_t flags) {
    (void)flags;
    if (xd || w <= 0 || h <= 0 || w > 16384 || h > 16384) return 0;
    setlocale(LC_CTYPE, "");
    XSetLocaleModifiers("");
    xd = XOpenDisplay(NULL);
    if (!xd) {
        fprintf(stderr, "Sortie: can't open the X display (is DISPLAY set? Wayland desktops need XWayland)\n");
        return 0;
    }
    int screen = DefaultScreen(xd);
    /* The pixel buffer is 0x00RRGGBB, so the window must use a 24-bit
       TrueColor visual with those masks, even on a 30-bit desktop. */
    XVisualInfo vi;
    if (!XMatchVisualInfo(xd, screen, 24, TrueColor, &vi) || vi.red_mask != 0xFF0000 || vi.green_mask != 0xFF00 ||
        vi.blue_mask != 0xFF) {
        fprintf(stderr, "Sortie: the X display has no 24-bit RGB TrueColor visual, which Sortie needs\n");
        XCloseDisplay(xd); xd = NULL;
        return 0;
    }
    xv = vi.visual;
    XSetWindowAttributes wa;
    wa.colormap = XCreateColormap(xd, RootWindow(xd, screen), xv, AllocNone);
    wa.background_pixel = 0x15161E;
    wa.border_pixel = 0;
    xw = XCreateWindow(xd, RootWindow(xd, screen), 0, 0, (unsigned)w, (unsigned)h, 0, 24, InputOutput, xv,
                       CWColormap | CWBackPixel | CWBorderPixel, &wa);
    char name[512];
    size_t n = title.length < sizeof name - 1 ? title.length : sizeof name - 1;
    memcpy(name, title.data, n);
    name[n] = 0;
    XStoreName(xd, xw, name);
    a_net_name = XInternAtom(xd, "_NET_WM_NAME", False);
    a_utf8 = XInternAtom(xd, "UTF8_STRING", False);
    XChangeProperty(xd, xw, a_net_name, a_utf8, 8, PropModeReplace, (unsigned char*)name, (int)n);
    XClassHint* hint = XAllocClassHint();
    if (hint) {
        hint->res_name = (char*)"sortie";
        hint->res_class = (char*)"Sortie";
        XSetClassHint(xd, xw, hint);
        XFree(hint);
    }
    a_delete = XInternAtom(xd, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(xd, xw, &a_delete, 1);
    a_clip = XInternAtom(xd, "CLIPBOARD", False);
    a_targets = XInternAtom(xd, "TARGETS", False);
    a_text = XInternAtom(xd, "TEXT", False);
    for (int i = 0; i < X_CLIP_PROPS; i++) {
        char name[32];
        snprintf(name, sizeof name, "SORTIE_CLIP_%d", i);
        a_props[i] = XInternAtom(xd, name, False);
    }
    clip_prop = a_props[0];
    a_incr = XInternAtom(xd, "INCR", False);
    long mask = KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
                StructureNotifyMask | ExposureMask | FocusChangeMask | PropertyChangeMask;
    xim = XOpenIM(xd, NULL, NULL, NULL);
    if (xim) {
        xic = XCreateIC(xim, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, xw,
                        XNFocusWindow, xw, NULL);
        if (xic) {
            long im_mask = 0;
            XGetICValues(xic, XNFilterEvents, &im_mask, NULL);
            mask |= im_mask;
        }
    }
    XSelectInput(xd, xw, mask);
    xgc = XCreateGC(xd, xw, 0, NULL);
    pw = 0; ph = 0;
    if (!resize_to(w, h)) return 0;
    XMapWindow(xd, xw);
    XFlush(xd);
    clock_gettime(CLOCK_MONOTONIC, &last_poll);
    return 1;
}

void freak_ui_destroy_window(int64_t handle) {
    (void)handle;
    if (!xd) return;
    if (xic) XDestroyIC(xic);
    if (xim) XCloseIM(xim);
    if (xi) { xi->data = NULL; XDestroyImage(xi); xi = NULL; }
    XFreeGC(xd, xgc);
    XDestroyWindow(xd, xw);
    XCloseDisplay(xd);
    xd = NULL;
    free(px); px = NULL;
}

static int64_t map_key(KeySym k) {
    if (k >= XK_a && k <= XK_z) return 1 + (int64_t)(k - XK_a);
    if (k >= XK_A && k <= XK_Z) return 1 + (int64_t)(k - XK_A);
    if (k >= XK_0 && k <= XK_9) return 27 + (int64_t)(k - XK_0);
    if (k >= XK_F1 && k <= XK_F12) return K_F1 + (int64_t)(k - XK_F1);
    switch (k) {
        case XK_Return: case XK_KP_Enter: return K_ENTER;
        case XK_Escape: return K_ESCAPE;
        case XK_space: return K_SPACE;
        case XK_Tab: case XK_ISO_Left_Tab: return K_TAB;
        case XK_BackSpace: return K_BACKSPACE;
        case XK_Delete: case XK_KP_Delete: return K_DELETE;
        case XK_Up: case XK_KP_Up: return K_UP;
        case XK_Down: case XK_KP_Down: return K_DOWN;
        case XK_Left: case XK_KP_Left: return K_LEFT;
        case XK_Right: case XK_KP_Right: return K_RIGHT;
        case XK_Shift_L: case XK_Shift_R: return K_SHIFT;
        case XK_Control_L: case XK_Control_R: return K_CTRL;
        case XK_Alt_L: case XK_Alt_R: case XK_Meta_L: case XK_Meta_R: return K_ALT;
        case XK_Home: case XK_KP_Home: return K_HOME;
        case XK_End: case XK_KP_End: return K_END;
        case XK_Prior: case XK_KP_Prior: return K_PAGE_UP;
        case XK_Next: case XK_KP_Next: return K_PAGE_DOWN;
        case XK_slash: return K_SLASH;
        case XK_equal: case XK_plus: case XK_KP_Add: return K_PLUS;
        case XK_minus: case XK_KP_Subtract: return K_MINUS;
        default: return 0;
    }
}

/* Typed text as CHAR events, one per code point (control characters
   dropped, like the Windows backend's WM_CHAR filter). */
static void push_text(const char* s, int n) {
    int i = 0;
    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        uint32_t cp = c;
        int len = 1;
        if (c >= 0xF0) { cp = c & 7; len = 4; }
        else if (c >= 0xE0) { cp = c & 15; len = 3; }
        else if (c >= 0xC0) { cp = c & 31; len = 2; }
        for (int k = 1; k < len && i + k < n; ++k) cp = (cp << 6) | ((unsigned char)s[i + k] & 63);
        i += len;
        if (cp >= 32 && cp != 127) {
            x_event e = {0};
            e.kind = EV_CHAR;
            e.ch = cp;
            push(e);
        }
    }
}

/* The key each keycode was pressed as, so its release reports the same key
   even when Shift was let go first. */
static int pressed_as[256];

/* Keys are named by their unshifted keysym. Slash is the exception: on
   layouts where it is Shift+7 (German, Nordic...) Ctrl+Shift+7 has to reach
   the comment command, so a shifted key whose shifted level is slash counts
   as slash. */
static int key_of(XKeyEvent* k) {
    KeySym sym = XLookupKeysym(k, 0);
    if (sym != XK_slash && (k->state & ShiftMask) && XLookupKeysym(k, 1) == XK_slash) return K_SLASH;
    return map_key(sym);
}

static void on_key(XKeyEvent* k, int pressed, int repeat) {
    KeySym sym = 0;
    x_event e = {0};
    e.kind = EV_KEY;
    unsigned code = k->keycode & 255;
    if (pressed) {
        e.key = key_of(k);
        pressed_as[code] = e.key;
    } else {
        e.key = pressed_as[code] ? pressed_as[code] : key_of(k);
        pressed_as[code] = 0;
    }
    e.pressed = pressed;
    e.repeat = repeat;
    if (e.key) push(e);
    if (!pressed) return;
    char buf[64];
    int n = 0;
    if (xic) {
        Status st;
        n = Xutf8LookupString(xic, k, buf, sizeof buf, &sym, &st);
        if (st != XLookupChars && st != XLookupBoth) n = 0;
    } else {
        n = XLookupString(k, buf, sizeof buf, &sym, NULL);
    }
    if (n > 0) push_text(buf, n);
}

/* Replies to another program's clipboard request go to a window that
   program owns and may already have destroyed. Xlib's default handler
   would end Sortie on that BadWindow, so those calls run inside a trap
   that notes the error and carries on. */
static int trapped_error;
static int (*default_error_handler)(Display*, XErrorEvent*);
static int trap_handler(Display* d, XErrorEvent* e) { (void)d; trapped_error = e->error_code; return 0; }
static void trap_begin(void) {
    XSync(xd, False);
    trapped_error = 0;
    default_error_handler = XSetErrorHandler(trap_handler);
}
static int trap_end(void) {
    XSync(xd, False);
    XSetErrorHandler(default_error_handler);
    return trapped_error;
}

/* STRING is ISO Latin-1 (ICCCM): characters past U+00FF become '?'.
   The caller frees the result. */
static unsigned char* to_latin1(const char* text, size_t len, size_t* out_len) {
    unsigned char* out = malloc(len + 1);
    if (!out) return NULL;
    size_t o = 0;
    for (size_t i = 0; i < len;) {
        unsigned char b = (unsigned char)text[i];
        unsigned cp;
        size_t width;
        if (b < 0x80) { cp = b; width = 1; }
        else if ((b & 0xE0) == 0xC0 && i + 1 < len) { cp = ((b & 0x1Fu) << 6) | (text[i + 1] & 0x3Fu); width = 2; }
        else if ((b & 0xF0) == 0xE0) { cp = 0x100; width = 3; }
        else if ((b & 0xF8) == 0xF0) { cp = 0x100; width = 4; }
        else { cp = '?'; width = 1; }
        out[o++] = cp < 0x100 ? (unsigned char)cp : '?';
        i += width;
    }
    *out_len = o;
    return out;
}

static void answer_selection(XSelectionRequestEvent* r) {
    XSelectionEvent s;
    memset(&s, 0, sizeof s);
    s.type = SelectionNotify;
    s.requestor = r->requestor;
    s.selection = r->selection;
    s.target = r->target;
    s.time = r->time;
    s.property = None;
    Atom prop = r->property != None ? r->property : r->target;
    if (r->target == a_targets) {
        Atom offer[4] = {a_targets, a_utf8, XA_STRING, a_text};
        XChangeProperty(xd, r->requestor, prop, XA_ATOM, 32, PropModeReplace, (unsigned char*)offer, 4);
        s.property = prop;
    } else if (clip_owned && (r->target == a_utf8 || r->target == XA_STRING || r->target == a_text)) {
        /* One request can carry only so much; bigger copies are refused
           (property None) instead of sent in INCR chunks. */
        long units = XExtendedMaxRequestSize(xd);
        if (!units) units = XMaxRequestSize(xd);
        size_t room = (size_t)units * 4 - 256;
        if (clip_mine_len <= room) {
            if (r->target == XA_STRING) {
                size_t n = 0;
                unsigned char* latin = to_latin1(clip_mine, clip_mine_len, &n);
                if (latin) {
                    XChangeProperty(xd, r->requestor, prop, XA_STRING, 8, PropModeReplace, latin, (int)n);
                    free(latin);
                    s.property = prop;
                }
            } else {
                XChangeProperty(xd, r->requestor, prop, a_utf8, 8, PropModeReplace, (unsigned char*)clip_mine,
                                (int)clip_mine_len);
                s.property = prop;
            }
        }
    }
    XSendEvent(xd, r->requestor, False, 0, (XEvent*)&s);
}

static void answer_selection_safely(XSelectionRequestEvent* r) {
    trap_begin();
    answer_selection(r);
    trap_end();
}

/* True once the waiting request has heard nothing for X_CLIP_WAIT_MS;
   it then gives up, here or in freak_x11_clip_state, whichever runs first. */
static int clip_expired(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    long ms = (now.tv_sec - clip_asked_at.tv_sec) * 1000L + (now.tv_nsec - clip_asked_at.tv_nsec) / 1000000L;
    return ms > X_CLIP_WAIT_MS;
}

/* A request that gave up (before its reply, or mid-INCR) leaves its owner
   able to write into the property later; later requests use a new atom in
   its place. */
static void retire_clip_prop(void) {
    for (int i = 0; i < X_CLIP_PROPS; i++) {
        if (a_props[i] != clip_prop) continue;
        char name[32];
        snprintf(name, sizeof name, "SORTIE_CLIP_%u", clip_fresh_n++);
        a_props[i] = XInternAtom(xd, name, False);
    }
}

/* Ends the waiting request without text. */
static void clip_abandon(void) {
    retire_clip_prop();
    free(clip_acc);
    clip_acc = NULL;
    clip_acc_len = 0;
    clip_incr = 0;
    clip_state = -1;
}

/* The pasted text as UTF-8: a STRING answer is Latin-1 (ICCCM). Takes
   ownership of bytes. */
static void clip_finish(char* bytes, size_t len) {
    if (bytes && clip_target == XA_STRING) {
        char* wide = malloc(len * 2 + 1);
        size_t n = 0;
        if (wide) {
            for (size_t i = 0; i < len; i++) {
                unsigned char b = (unsigned char)bytes[i];
                if (b == 0) continue;
                if (b < 0x80) wide[n++] = (char)b;
                else { wide[n++] = (char)(0xC0 | (b >> 6)); wide[n++] = (char)(0x80 | (b & 0x3F)); }
            }
            wide[n] = 0;
        }
        free(bytes);
        bytes = wide;
    }
    free(clip_got);
    clip_got = bytes;
    clip_state = clip_got ? 2 : -1;
}

static void got_selection(XSelectionEvent* s) {
    if (clip_state == 1 && clip_expired()) clip_abandon();
    /* an answer to a request that already gave up, or to an older one:
       its property is its own, so dropping it leaves the current one */
    if (clip_state != 1 || s->time != clip_req_time || (s->property != None && s->property != clip_prop)) {
        if (s->property != None && s->property != clip_prop) XDeleteProperty(xd, xw, s->property);
        return;
    }
    if (s->property == None) {
        /* refused UTF-8: older programs may still offer Latin-1 STRING */
        if (clip_target == a_utf8 && !clip_incr) {
            clip_target = XA_STRING;
            XConvertSelection(xd, a_clip, XA_STRING, clip_prop, xw, clip_req_time);
            XFlush(xd);
            clock_gettime(CLOCK_MONOTONIC, &clip_asked_at);
            return;
        }
        clip_abandon();
        return;
    }
    Atom type;
    int format;
    unsigned long count, after;
    unsigned char* data = NULL;
    if (XGetWindowProperty(xd, xw, clip_prop, 0, LONG_MAX / 4, True, AnyPropertyType, &type, &format, &count,
                           &after, &data) != Success || !data) {
        if (data) XFree(data);
        clip_state = -1;
        return;
    }
    if (type == a_incr) {
        /* Too big for one property: deleting it (done above) tells the
           owner to send chunks, which arrive as PropertyNotify. */
        XFree(data);
        clip_incr = 1;
        free(clip_acc);
        clip_acc = NULL;
        clip_acc_len = 0;
        clock_gettime(CLOCK_MONOTONIC, &clip_asked_at);
        return;
    }
    if (format != 8) {
        XFree(data);
        clip_state = -1;
        return;
    }
    char* text = malloc(count + 1);
    if (text) {
        memcpy(text, data, count);
        text[count] = 0;
    }
    XFree(data);
    clip_finish(text, count);
}

/* One INCR chunk; an empty one ends the transfer. */
static void got_chunk(void) {
    Atom type;
    int format;
    unsigned long count, after;
    unsigned char* data = NULL;
    if (clip_expired()) {
        clip_abandon();
        return;
    }
    if (XGetWindowProperty(xd, xw, clip_prop, 0, LONG_MAX / 4, True, AnyPropertyType, &type, &format, &count,
                           &after, &data) != Success) {
        clip_abandon();
        return;
    }
    clock_gettime(CLOCK_MONOTONIC, &clip_asked_at);
    if (count == 0) {
        if (data) XFree(data);
        clip_incr = 0;
        char* done = clip_acc ? clip_acc : calloc(1, 1);
        size_t len = clip_acc ? clip_acc_len : 0;
        clip_acc = NULL;
        clip_acc_len = 0;
        clip_finish(done, len);
        return;
    }
    char* grown = NULL;
    if (format == 8 && clip_acc_len + count <= X_CLIP_MAX) grown = realloc(clip_acc, clip_acc_len + count + 1);
    if (!grown) {
        if (data) XFree(data);
        clip_abandon();
        return;
    }
    memcpy(grown + clip_acc_len, data, count);
    clip_acc = grown;
    clip_acc_len += count;
    clip_acc[clip_acc_len] = 0;
    XFree(data);
}

static void on_event(XEvent* ev) {
    x_event e = {0};
    switch (ev->type) {
        case KeyPress:
            last_time = ev->xkey.time;
            on_key(&ev->xkey, 1, 0);
            break;
        case KeyRelease: {
            last_time = ev->xkey.time;
            /* X sends release+press for each auto-repeat: keep the press,
               flagged as a repeat, and drop the release. */
            if (XEventsQueued(xd, QueuedAfterReading)) {
                XEvent next;
                XPeekEvent(xd, &next);
                if (next.type == KeyPress && next.xkey.time == ev->xkey.time &&
                    next.xkey.keycode == ev->xkey.keycode) {
                    XNextEvent(xd, &next);
                    on_key(&next.xkey, 1, 1);
                    break;
                }
            }
            on_key(&ev->xkey, 0, 0);
            break;
        }
        case ButtonPress:
        case ButtonRelease: {
            last_time = ev->xbutton.time;
            unsigned b = ev->xbutton.button;
            e.x = ev->xbutton.x;
            e.y = ev->xbutton.y;
            if (b == Button4 || b == Button5) {
                if (ev->type == ButtonRelease) break;
                e.kind = EV_SCROLL;
                e.dy = b == Button4 ? 1 : -1;
                push(e);
                break;
            }
            if (b != Button1 && b != Button2 && b != Button3) break;
            e.kind = EV_MOUSE;
            e.button = b == Button1 ? 1 : b == Button3 ? 2 : 3;
            e.pressed = ev->type == ButtonPress;
            push(e);
            break;
        }
        case MotionNotify:
            e.kind = EV_MOUSE;
            e.x = ev->xmotion.x;
            e.y = ev->xmotion.y;
            push(e);
            break;
        case ConfigureNotify:
            if (ev->xconfigure.width != pw || ev->xconfigure.height != ph) {
                if (ev->xconfigure.width <= 0 || ev->xconfigure.height <= 0) break;
                if (!resize_to(ev->xconfigure.width, ev->xconfigure.height)) { quit_asked = 1; break; }
                e.kind = EV_RESIZE;
                e.w = pw;
                e.h = ph;
                push(e);
            }
            break;
        case Expose:
            whole_dirty = 1;
            break;
        case FocusIn:
        case FocusOut:
            if (xic) { if (ev->type == FocusIn) XSetICFocus(xic); else XUnsetICFocus(xic); }
            e.kind = EV_FOCUS;
            e.gained = ev->type == FocusIn;
            push(e);
            break;
        case ClientMessage:
            if ((Atom)ev->xclient.data.l[0] == a_delete) {
                e.kind = EV_QUIT;
                push(e);
                quit_asked = 1;
            }
            break;
        case SelectionRequest:
            answer_selection_safely(&ev->xselectionrequest);
            break;
        case SelectionClear:
            clip_owned = 0;
            break;
        case SelectionNotify:
            got_selection(&ev->xselection);
            break;
        case PropertyNotify:
            if (clip_incr && clip_state == 1 && ev->xproperty.window == xw && ev->xproperty.atom == clip_prop &&
                ev->xproperty.state == PropertyNewValue)
                got_chunk();
            break;
        default:
            break;
    }
}

int64_t freak_ui_poll_events(int64_t handle) {
    (void)handle;
    if (!xd) return -1;
    evn = 0;
    /* wait out the rest of the frame, waking early for input */
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    long spent = (now.tv_sec - last_poll.tv_sec) * 1000000000L + (now.tv_nsec - last_poll.tv_nsec);
    if (spent < X_FRAME_NS && !XPending(xd)) {
        int fd = ConnectionNumber(xd);
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(fd, &fds);
        struct timeval tv = {0, (X_FRAME_NS - spent) / 1000};
        select(fd + 1, &fds, NULL, NULL, &tv);
    }
    clock_gettime(CLOCK_MONOTONIC, &last_poll);
    /* Stop while there's still room for one more key's events; the rest
       stay queued for the next poll rather than being dropped (a lost
       Ctrl release would leave Ctrl held). */
    while (evn < X_MAX_EVENTS - X_EVENT_RESERVE && XPending(xd)) {
        XEvent ev;
        XNextEvent(xd, &ev);
        if (XFilterEvent(&ev, None)) continue;
        on_event(&ev);
    }
    if (quit_asked) return -1;
    return evn;
}

void freak_ui_begin_frame(int64_t handle) { (void)handle; reset_clip(); }

void freak_ui_end_frame(int64_t handle) {
    (void)handle;
    if (!xd || !xi) return;
    if (whole_dirty) {
        XPutImage(xd, xw, xgc, xi, 0, 0, 0, 0, (unsigned)pw, (unsigned)ph);
        whole_dirty = 0;
    } else if (dl < dr && dt < db) {
        XPutImage(xd, xw, xgc, xi, (int)dl, (int)dt, (int)dl, (int)dt, (unsigned)(dr - dl), (unsigned)(db - dt));
    }
    dl = dr = dt = db = 0;
    XFlush(xd);
}

void freak_ui_set_clip(int64_t handle, int64_t x, int64_t y, int64_t w, int64_t h) {
    (void)handle;
    cl = x < 0 ? 0 : x; ct = y < 0 ? 0 : y;
    cr = x + w > pw ? pw : x + w; cb = y + h > ph ? ph : y + h;
}
void freak_ui_reset_clip(int64_t handle) { (void)handle; reset_clip(); }

void freak_ui_draw_pixels_buffer(int64_t handle, int64_t x, int64_t y, int64_t w, int64_t h, int64_t pixels) {
    (void)handle;
    int64_t length = 0;
    const uint8_t* data = freak_byte_buffer_view(pixels, &length);
    if (!px || !data || w <= 0 || h <= 0 || length / 4 / w < h) return;
    int64_t l = x < cl ? cl : x, r = x + w > cr ? cr : x + w;
    int64_t t = y < ct ? ct : y, b = y + h > cb ? cb : y + h;
    if (l >= r || t >= b) return;
    for (int64_t row = t; row < b; ++row) {
        const uint8_t* s = data + ((row - y) * w + (l - x)) * 4;
        uint32_t* d = px + row * pw + l;
        for (int64_t col = l; col < r; ++col, s += 4)
            *d++ = ((uint32_t)s[0] << 16) | ((uint32_t)s[1] << 8) | s[2];
    }
    mark(l, t, r, b);
}

/* Same rules as the Win32 backend: source cut to the window, destination to
   the window and the clip, rows walked away from the destination. */
void freak_ui_move_pixels(int64_t handle, int64_t x, int64_t y, int64_t w, int64_t h, int64_t dx, int64_t dy) {
    (void)handle;
    if (!px || w <= 0 || h <= 0) return;
    if (dx <= -pw || dx >= pw || dy <= -ph || dy >= ph) return;
    int64_t sl = x < 0 ? 0 : x, st = y < 0 ? 0 : y;
    int64_t sr = x > pw - w ? pw : x + w, sb = y > ph - h ? ph : y + h;
    if (sl >= sr || st >= sb) return;
    int64_t l = sl + dx, t = st + dy, r = sr + dx, b = sb + dy;
    if (l < cl) l = cl;
    if (t < ct) t = ct;
    if (r > cr) r = cr;
    if (b > cb) b = cb;
    if (l >= r || t >= b) return;
    for (int64_t i = 0; i < b - t; ++i) {
        int64_t row = dy > 0 ? b - 1 - i : t + i;
        memmove(px + row * pw + l, px + (row - dy) * pw + (l - dx), (size_t)(r - l) * 4);
    }
    mark(l, t, r, b);
}

#define X_FIELD(name, field) \
    int64_t freak_ui_event_##name(int64_t i) { return i >= 0 && i < evn ? evs[i].field : 0; }
X_FIELD(kind, kind)
X_FIELD(key, key)
X_FIELD(pressed, pressed)
X_FIELD(repeat, repeat)
X_FIELD(character, ch)
X_FIELD(mouse_x, x)
X_FIELD(mouse_y, y)
X_FIELD(button, button)
X_FIELD(scroll_dy, dy)
X_FIELD(gained, gained)
int64_t freak_ui_event_width(int64_t i) { return i >= 0 && i < evn && evs[i].w ? evs[i].w : pw; }
int64_t freak_ui_event_height(int64_t i) { return i >= 0 && i < evn && evs[i].h ? evs[i].h : ph; }
int64_t freak_ui_get_width(int64_t handle) { (void)handle; return pw; }
int64_t freak_ui_get_height(int64_t handle) { (void)handle; return ph; }

void freak_ui_fill_rect(int64_t handle, int64_t x, int64_t y, int64_t w, int64_t h,
                        int64_t r, int64_t g, int64_t b, int64_t a) {
    (void)handle; (void)a;
    if (!px) return;
    uint32_t c = (uint32_t)(((r & 255) << 16) | ((g & 255) << 8) | (b & 255));
    int64_t l = x < cl ? cl : x, rr = x + w > cr ? cr : x + w;
    int64_t t = y < ct ? ct : y, bb = y + h > cb ? cb : y + h;
    if (l >= rr || t >= bb) return;
    for (int64_t row = t; row < bb; ++row)
        for (int64_t col = l; col < rr; ++col) px[row * pw + col] = c;
    mark(l, t, rr, bb);
}
void freak_ui_clear(int64_t handle, int64_t r, int64_t g, int64_t b, int64_t a) {
    freak_ui_fill_rect(handle, 0, 0, pw, ph, r, g, b, a);
}
void freak_ui_stroke_rect(int64_t handle, int64_t x, int64_t y, int64_t w, int64_t h,
                          int64_t r, int64_t g, int64_t b, int64_t a, int64_t t) {
    freak_ui_fill_rect(handle, x, y, w, t, r, g, b, a);
    freak_ui_fill_rect(handle, x, y + h - t, w, t, r, g, b, a);
    freak_ui_fill_rect(handle, x, y, t, h, r, g, b, a);
    freak_ui_fill_rect(handle, x + w - t, y, t, h, r, g, b, a);
}
void freak_ui_fill_circle(int64_t handle, int64_t cx, int64_t cy, int64_t radius,
                          int64_t r, int64_t g, int64_t b, int64_t a) {
    freak_ui_fill_rect(handle, cx - radius, cy - radius, radius * 2, radius * 2, r, g, b, a);
}
/* Sortie paints everything with sumi pixels; cockpit's own line and text
   calls are only stand-ins here. */
void freak_ui_draw_line(int64_t handle, int64_t x1, int64_t y1, int64_t x2, int64_t y2,
                        int64_t r, int64_t g, int64_t b, int64_t a, int64_t t) {
    (void)handle; (void)x1; (void)y1; (void)x2; (void)y2; (void)r; (void)g; (void)b; (void)a; (void)t;
}
int64_t freak_ui_draw_text_word(int64_t handle, freak_word text, int64_t x, int64_t y, int64_t r, int64_t g,
                                int64_t b, int64_t size, int64_t bold, int64_t italic) {
    (void)handle; (void)text; (void)x; (void)y; (void)r; (void)g; (void)b; (void)bold; (void)italic;
    return size / 2;
}
int64_t freak_ui_measure_text_word(freak_word text, int64_t size, int64_t bold, int64_t italic) {
    (void)text; (void)bold; (void)italic;
    return (size + 1) / 2;
}

/* ── clipboard, for the host program (load="freakui_x11") ─────────────── */

/* Offers text (NUL-terminated UTF-8) on the CLIPBOARD selection. */
int64_t freak_x11_clip_set(const char* text) {
    if (!xd || !text) return 0;
    size_t n = strlen(text);
    char* copy = malloc(n + 1);
    if (!copy) return 0;
    memcpy(copy, text, n + 1);
    free(clip_mine);
    clip_mine = copy;
    clip_mine_len = n;
    XSetSelectionOwner(xd, a_clip, xw, last_time ? last_time : CurrentTime);
    clip_owned = XGetSelectionOwner(xd, a_clip) == xw;
    XFlush(xd);
    return clip_owned;
}

/* Asks for the clipboard. The answer comes through later poll_events
   calls: watch freak_x11_clip_state (2 ready, -1 nothing, 1 waiting). */
int64_t freak_x11_clip_request(void) {
    if (!xd) return -1;
    if (clip_owned) {
        free(clip_got);
        clip_got = malloc(clip_mine_len + 1);
        if (!clip_got) { clip_state = -1; return clip_state; }
        memcpy(clip_got, clip_mine, clip_mine_len + 1);
        clip_state = 2;
        return clip_state;
    }
    if (XGetSelectionOwner(xd, a_clip) == None) { clip_state = -1; return clip_state; }
    clip_prop = a_props[++clip_req_n % X_CLIP_PROPS];
    XDeleteProperty(xd, xw, clip_prop);
    clip_incr = 0;
    clip_target = a_utf8;
    clip_req_time = last_time ? last_time : CurrentTime;
    XConvertSelection(xd, a_clip, a_utf8, clip_prop, xw, clip_req_time);
    XFlush(xd);
    clock_gettime(CLOCK_MONOTONIC, &clip_asked_at);
    clip_state = 1;
    return clip_state;
}

int64_t freak_x11_clip_state(void) {
    if (clip_state == 1 && clip_expired()) clip_abandon();
    return clip_state;
}

/* The text that arrived (borrowed; valid until the next request). */
const char* freak_x11_clip_text(void) {
    clip_state = 0;
    return clip_got ? clip_got : "";
}

/* fermi_viewer_x11.c - Native X11 XShm Automatic Fallback Presenter */
#include "fermi_viewer.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>

struct fv_win {
    Display         *dpy;
    Window           win;
    GC               gc;
    Atom             wm_del;
    XImage          *img;
    XShmSegmentInfo  shminfo;
    int              use_shm;
    uint32_t         w, h;
    int              closed;
};

fv_win_t *fv_x11_open(uint32_t width, uint32_t height, const char *title) {
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) return NULL;
    struct fv_win *w = (struct fv_win *)calloc(1, sizeof(*w));
    if (!w) { XCloseDisplay(dpy); return NULL; }
    int scr = DefaultScreen(dpy);
    Visual *vis = DefaultVisual(dpy, scr);
    unsigned int depth = (unsigned int)DefaultDepth(dpy, scr);
    w->dpy = dpy; w->w = width; w->h = height;
    w->win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 40, 40, width, height, 0, 0, 0);
    w->wm_del = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, w->win, &w->wm_del, 1);
    XSelectInput(dpy, w->win, StructureNotifyMask | KeyPressMask);
    XStoreName(dpy, w->win, title);
    XMapWindow(dpy, w->win);
    w->gc = XCreateGC(dpy, w->win, 0, NULL);

    if (XShmQueryExtension(dpy)) {
        w->img = XShmCreateImage(dpy, vis, depth, ZPixmap, NULL, &w->shminfo, width, height);
        if (w->img) {
            w->shminfo.shmid = shmget(IPC_PRIVATE, (size_t)w->img->bytes_per_line * height, IPC_CREAT | 0600);
            if (w->shminfo.shmid >= 0) {
                w->shminfo.shmaddr = w->img->data = (char *)shmat(w->shminfo.shmid, NULL, 0);
                w->shminfo.readOnly = False;
                if (w->shminfo.shmaddr != (char *)-1 && XShmAttach(dpy, &w->shminfo)) {
                    shmctl(w->shminfo.shmid, IPC_RMID, NULL);
                    w->use_shm = 1;
                }
            }
        }
    }
    if (!w->use_shm) {
        if (w->img) { XDestroyImage(w->img); w->img = NULL; }
        char *buf = (char *)calloc((size_t)width * height, 4U);
        w->img = XCreateImage(dpy, vis, depth, ZPixmap, 0, buf, width, height, 32, 0);
    }
    XFlush(dpy);
    return w;
}

void fv_x11_present_xrgb(fv_win_t *w, const uint32_t *xrgb, const char *title) {
    if (!w || w->closed || !w->img) return;
    memcpy(w->img->data, xrgb, (size_t)w->w * w->h * 4U);
    if (title) XStoreName(w->dpy, w->win, title);
    if (w->use_shm)
        XShmPutImage(w->dpy, w->win, w->gc, w->img, 0, 0, 0, 0, w->w, w->h, False);
    else
        XPutImage(w->dpy, w->win, w->gc, w->img, 0, 0, 0, 0, w->w, w->h);
    XFlush(w->dpy);
}

int fv_x11_poll_closed(fv_win_t *w) {
    if (!w) return 1;
    while (XPending(w->dpy)) {
        XEvent ev;
        XNextEvent(w->dpy, &ev);
        if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == w->wm_del) w->closed = 1;
        if (ev.type == KeyPress) w->closed = 1;
    }
    return w->closed;
}

void fv_x11_close(fv_win_t *w) {
    if (!w) return;
    if (w->use_shm) {
        XShmDetach(w->dpy, &w->shminfo);
        if (w->img) { w->img->data = NULL; XDestroyImage(w->img); }
        shmdt(w->shminfo.shmaddr);
    } else if (w->img) {
        XDestroyImage(w->img);
    }
    if (w->gc) XFreeGC(w->dpy, w->gc);
    if (w->win) XDestroyWindow(w->dpy, w->win);
    if (w->dpy) XCloseDisplay(w->dpy);
    free(w);
}

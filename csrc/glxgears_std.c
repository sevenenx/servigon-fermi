/* glxgears_std.c - Classic Standard Unmodified glxgears (0 fermi.h! -lGL -lX11 -lm) */
#define _POSIX_C_SOURCE 200809L
#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void gear(GLfloat inner_radius, GLfloat outer_radius, GLfloat width,
                 GLint teeth, GLfloat tooth_depth) {
    GLfloat r0 = inner_radius, r1 = outer_radius - tooth_depth / 2.0f;
    GLfloat r2 = outer_radius + tooth_depth / 2.0f;
    GLfloat da = 2.0f * (GLfloat)M_PI / (GLfloat)teeth / 4.0f;
    GLfloat hw = width * 0.5f;

    glShadeModel(GL_FLAT);
    glNormal3f(0.0f, 0.0f, 1.0f);

    /* Front face */
    glBegin(GL_QUAD_STRIP);
    for (GLint i = 0; i <= teeth; i++) {
        GLfloat a = (GLfloat)i * 2.0f * (GLfloat)M_PI / (GLfloat)teeth;
        glVertex3f(r0 * cosf(a), r0 * sinf(a), hw);
        glVertex3f(r1 * cosf(a), r1 * sinf(a), hw);
        if (i < teeth) {
            glVertex3f(r0 * cosf(a), r0 * sinf(a), hw);
            glVertex3f(r1 * cosf(a + 3.0f * da), r1 * sinf(a + 3.0f * da), hw);
        }
    }
    glEnd();

    /* Front sides of teeth */
    glBegin(GL_QUADS);
    for (GLint i = 0; i < teeth; i++) {
        GLfloat a = (GLfloat)i * 2.0f * (GLfloat)M_PI / (GLfloat)teeth;
        glVertex3f(r1 * cosf(a), r1 * sinf(a), hw);
        glVertex3f(r2 * cosf(a + da), r2 * sinf(a + da), hw);
        glVertex3f(r2 * cosf(a + 2.0f * da), r2 * sinf(a + 2.0f * da), hw);
        glVertex3f(r1 * cosf(a + 3.0f * da), r1 * sinf(a + 3.0f * da), hw);
    }
    glEnd();

    /* Back face */
    glNormal3f(0.0f, 0.0f, -1.0f);
    glBegin(GL_QUAD_STRIP);
    for (GLint i = 0; i <= teeth; i++) {
        GLfloat a = (GLfloat)i * 2.0f * (GLfloat)M_PI / (GLfloat)teeth;
        glVertex3f(r1 * cosf(a), r1 * sinf(a), -hw);
        glVertex3f(r0 * cosf(a), r0 * sinf(a), -hw);
        if (i < teeth) {
            glVertex3f(r1 * cosf(a + 3.0f * da), r1 * sinf(a + 3.0f * da), -hw);
            glVertex3f(r0 * cosf(a), r0 * sinf(a), -hw);
        }
    }
    glEnd();

    /* Back sides of teeth */
    glBegin(GL_QUADS);
    for (GLint i = 0; i < teeth; i++) {
        GLfloat a = (GLfloat)i * 2.0f * (GLfloat)M_PI / (GLfloat)teeth;
        glVertex3f(r1 * cosf(a + 3.0f * da), r1 * sinf(a + 3.0f * da), -hw);
        glVertex3f(r2 * cosf(a + 2.0f * da), r2 * sinf(a + 2.0f * da), -hw);
        glVertex3f(r2 * cosf(a + da), r2 * sinf(a + da), -hw);
        glVertex3f(r1 * cosf(a), r1 * sinf(a), -hw);
    }
    glEnd();

    /* Outward faces of teeth */
    glBegin(GL_QUADS);
    for (GLint i = 0; i < teeth; i++) {
        GLfloat a = (GLfloat)i * 2.0f * (GLfloat)M_PI / (GLfloat)teeth;
        GLfloat a1 = a + da, a2 = a + 2.0f * da, a3 = a + 3.0f * da, a4 = a + 4.0f * da;
        GLfloat u = r2 * cosf(a1) - r1 * cosf(a), v = r2 * sinf(a1) - r1 * sinf(a);
        GLfloat len = sqrtf(u * u + v * v);
        glNormal3f(v / len, -u / len, 0.0f);
        glVertex3f(r1 * cosf(a), r1 * sinf(a), hw);   glVertex3f(r1 * cosf(a), r1 * sinf(a), -hw);
        glVertex3f(r2 * cosf(a1), r2 * sinf(a1), -hw); glVertex3f(r2 * cosf(a1), r2 * sinf(a1), hw);

        glNormal3f(cosf(a1 + da * 0.5f), sinf(a1 + da * 0.5f), 0.0f);
        glVertex3f(r2 * cosf(a1), r2 * sinf(a1), hw); glVertex3f(r2 * cosf(a1), r2 * sinf(a1), -hw);
        glVertex3f(r2 * cosf(a2), r2 * sinf(a2), -hw); glVertex3f(r2 * cosf(a2), r2 * sinf(a2), hw);

        u = r1 * cosf(a3) - r2 * cosf(a2); v = r1 * sinf(a3) - r2 * sinf(a2);
        len = sqrtf(u * u + v * v);
        glNormal3f(v / len, -u / len, 0.0f);
        glVertex3f(r2 * cosf(a2), r2 * sinf(a2), hw); glVertex3f(r2 * cosf(a2), r2 * sinf(a2), -hw);
        glVertex3f(r1 * cosf(a3), r1 * sinf(a3), -hw); glVertex3f(r1 * cosf(a3), r1 * sinf(a3), hw);

        glNormal3f(cosf(a3 + da * 0.5f), sinf(a3 + da * 0.5f), 0.0f);
        glVertex3f(r1 * cosf(a3), r1 * sinf(a3), hw); glVertex3f(r1 * cosf(a3), r1 * sinf(a3), -hw);
        glVertex3f(r1 * cosf(a4), r1 * sinf(a4), -hw); glVertex3f(r1 * cosf(a4), r1 * sinf(a4), hw);
    }
    glEnd();

    /* Inside radius cylinder */
    glShadeModel(GL_SMOOTH);
    glBegin(GL_QUAD_STRIP);
    for (GLint i = 0; i <= teeth; i++) {
        GLfloat a = (GLfloat)i * 2.0f * (GLfloat)M_PI / (GLfloat)teeth;
        glNormal3f(-cosf(a), -sinf(a), 0.0f);
        glVertex3f(r0 * cosf(a), r0 * sinf(a), -hw);
        glVertex3f(r0 * cosf(a), r0 * sinf(a), hw);
    }
    glEnd();
}

int main(int argc, char **argv) {
    const int W = 300, H = 300, nframes = (argc > 2) ? atoi(argv[2]) : 80;
    Display *dpy = XOpenDisplay(NULL);
    if (!dpy) { fprintf(stderr, "XOpenDisplay failed\n"); return 1; }
    int attr[] = { GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None };
    XVisualInfo *vi = glXChooseVisual(dpy, DefaultScreen(dpy), attr);
    Window win = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy), 60, 60, W, H, 0, 0, 0);
    XStoreName(dpy, win, "glxgears — Fermi-Servigon GF108M Drop-in libGL.so.1");
    XMapWindow(dpy, win); XSync(dpy, False);

    GLXContext ctx = glXCreateContext(dpy, vi, NULL, True);
    glXMakeCurrent(dpy, win, ctx);
    printf("GLXGEARS_DEV=%s | %s | %s\n", glGetString(GL_VENDOR), glGetString(GL_RENDERER), glGetString(GL_VERSION));

    static const GLfloat pos[4]   = { 5.0f, 5.0f, 10.0f, 0.0f };
    static const GLfloat red[4]   = { 0.85f, 0.12f, 0.08f, 1.0f };
    static const GLfloat green[4] = { 0.08f, 0.85f, 0.22f, 1.0f };
    static const GLfloat blue[4]  = { 0.20f, 0.40f, 0.95f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, pos);
    glEnable(GL_CULL_FACE); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0); glEnable(GL_DEPTH_TEST);

    GLuint g1 = glGenLists(1); glNewList(g1, GL_COMPILE); glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, red);   gear(1.0f, 4.0f, 1.0f, 20, 0.7f); glEndList();
    GLuint g2 = glGenLists(1); glNewList(g2, GL_COMPILE); glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, green); gear(0.5f, 2.0f, 2.0f, 10, 0.7f); glEndList();
    GLuint g3 = glGenLists(1); glNewList(g3, GL_COMPILE); glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, blue);  gear(1.3f, 2.0f, 0.5f, 10, 0.7f); glEndList();

    glViewport(0, 0, W, H);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glFrustum(-1.0, 1.0, -1.0, 1.0, 5.0, 60.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glTranslatef(0.0f, 0.0f, -40.0f);

    struct timespec t0, t1, g0, g1t;
    double gpu_ms_sum = 0.0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int f = 0; f < nframes; f++) {
        float ang = 10.0f + (float)f * 3.0f;
        clock_gettime(CLOCK_MONOTONIC, &g0);
        glClearColor(0.02f, 0.03f, 0.07f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glPushMatrix();
        glRotatef(20.0f, 1, 0, 0); glRotatef(30.0f, 0, 1, 0);
        glPushMatrix(); glTranslatef(-3.0f, -2.0f, 0.0f); glRotatef(ang, 0, 0, 1); glCallList(g1); glPopMatrix();
        glPushMatrix(); glTranslatef( 3.1f, -2.0f, 0.0f); glRotatef(-2.0f * ang - 9.0f, 0, 0, 1); glCallList(g2); glPopMatrix();
        glPushMatrix(); glTranslatef(-3.1f,  4.2f, 0.0f); glRotatef(-2.0f * ang - 25.0f, 0, 0, 1); glCallList(g3); glPopMatrix();
        glPopMatrix();
        glFinish();
        clock_gettime(CLOCK_MONOTONIC, &g1t);
        gpu_ms_sum += (double)(g1t.tv_sec - g0.tv_sec) * 1e3 + (double)(g1t.tv_nsec - g0.tv_nsec) * 1e-6;
        glXSwapBuffers(dpy, win);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double wall_ms = (double)(t1.tv_sec - t0.tv_sec) * 1e3 + (double)(t1.tv_nsec - t0.tv_nsec) * 1e-6;
    printf("GLXGEARS_OK frames=%d gpu_fps=%.1f present_fps=%.1f wall_ms=%.2f\n",
           nframes, (double)nframes * 1e3 / gpu_ms_sum, (double)nframes * 1e3 / wall_ms, wall_ms);

    if (argc > 1) {
        uint8_t *fb = (uint8_t *)malloc((size_t)W * H * 4U);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, fb);
        FILE *fo = fopen(argv[1], "wb"); if (fo) { fwrite(fb, 1, (size_t)W * H * 4U, fo); fclose(fo); }
        free(fb);
    }
    glDeleteLists(g1, 1); glDeleteLists(g2, 1); glDeleteLists(g3, 1);
    glXMakeCurrent(dpy, None, NULL); glXDestroyContext(dpy, ctx);
    XFree(vi); XDestroyWindow(dpy, win); XCloseDisplay(dpy);
    return 0;
}

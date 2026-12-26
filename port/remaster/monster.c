/* A face for a creature of the game's whose own is painted on it (monster.h). The goo that's put all over Crash Dash's sludge monster hid its eyes and
 * its mouth, which are faces of their own on its model. They're made here in the round, no file's: two wet eyeballs with lids of goo that blink, and a
 * mouth with teeth, each placed by where the game's faces are this frame, so they go with it as it rears up. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "monster.h"

typedef struct {
    float at[3], x[3], up[3], out[3]; /* its middle and its axes: across, up it and out of it */
    float wide, high;                 /* half of how big it is each way */
    float proud;                      /* how far its furthest corner stands out of that */
    float bend;                       /* how much it falls away from flat, by the square of how far across */
} Patch;

static RemasterMesh *Into;
static int RoomV, RoomT;

static float dot3(const float *a, const float *b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static float unit(float *a) {
    float l = sqrtf(dot3(a, a));
    int k;

    for (k = 0; k < 3 && l > 1e-6f; k++) {
        a[k] /= l;
    }
    return l;
}

static int point(const float at[3], const float normal[3], const float colour[3], int gloss) {
    RemasterMesh *m = Into;
    int v = m->nvert, k;

    if (v == RoomV) {
        return 0;
    }
    memcpy(&m->pos[v * 3], at, sizeof(float) * 3);
    memcpy(&m->normal[v * 3], normal, sizeof(float) * 3);
    unit(&m->normal[v * 3]);
    m->uv[v * 2] = m->uv[v * 2 + 1] = 0;
    m->rgba[v] = 0xFF000000u;
    for (k = 0; k < 3; k++) {
        m->rgba[v] |= (uint32_t)(colour[k] < 0 ? 0 : colour[k] > 255 ? 255 : colour[k]) << (k * 8);
    }
    m->surface[v] = (uint32_t)gloss << 8;
    m->nvert++;
    return v;
}

/* A sheet of points across by down, from the first of them, facing the way its points do */
static void sheet(int first, int across, int down) {
    RemasterMesh *m = Into;
    int i, j, k, t;

    for (j = 0; j + 1 < down; j++) {
        for (i = 0; i + 1 < across; i++) {
            uint32_t a = (uint32_t)(first + j * across + i), quad[2][3] = { { a, a + 1, a + (uint32_t)across + 1 }, { a, a + (uint32_t)across + 1, a + (uint32_t)across } };

            for (t = 0; t < 2 && m->ntri < RoomT; t++) {
                const float *p = &m->pos[quad[t][0] * 3], *q = &m->pos[quad[t][1] * 3], *r = &m->pos[quad[t][2] * 3];
                float u[3], w[3], n[3], way[3];
                uint32_t *to = &m->tri[m->ntri * 3];

                for (k = 0; k < 3; k++) {
                    u[k] = q[k] - p[k], w[k] = r[k] - p[k];
                    way[k] = m->normal[quad[t][0] * 3 + (uint32_t)k] + m->normal[quad[t][1] * 3 + (uint32_t)k] + m->normal[quad[t][2] * 3 + (uint32_t)k];
                }
                n[0] = u[1] * w[2] - u[2] * w[1], n[1] = u[2] * w[0] - u[0] * w[2], n[2] = u[0] * w[1] - u[1] * w[0];
                if (dot3(n, n) < 1e-6f) {
                    continue;
                }
                to[0] = quad[t][0];
                to[1] = quad[t][dot3(n, way) >= 0 ? 1 : 2];
                to[2] = quad[t][dot3(n, way) >= 0 ? 2 : 1];
                m->ntri++;
            }
        }
    }
}

/* The part of a ball between two turns about its own line across (0 straight out, up from there), as a lid is */
static void lid(const Patch *p, const float mid[3], float r, float lean, float from, float to, const float goo[3]) {
    enum { ACROSS = 19, DOWN = 9 };
    int first = Into->nvert, i, j, k;

    for (j = 0; j < DOWN; j++) {
        float e = from + (to - from) * (float)j / (DOWN - 1), thick = j == 0 ? 0.93f : 1, shade = j < 2 ? 0.4f : 0.62f;

        for (i = 0; i < ACROSS; i++) {
            float a = 3.14159265f * (float)i / (ACROSS - 1), s = sinf(a), c = cosf(a), n[3], at[3], colour[3];
            float x = c * cosf(lean) - s * sinf(e) * sinf(lean), y = c * sinf(lean) + s * sinf(e) * cosf(lean), z = s * cosf(e);

            for (k = 0; k < 3; k++) {
                n[k] = p->x[k] * x + p->up[k] * y + p->out[k] * z;
                at[k] = mid[k] + n[k] * r * thick;
                colour[k] = goo[k] * shade;
            }
            point(at, n, colour, 225);
        }
    }
    sheet(first, ACROSS, DOWN);
}

static void eye(const Patch *p, float inward, float shut, const float look[2], const float goo[3]) {
    static const struct {
        float angle, colour[3];
    } Ring[] = { { 0, { 8, 8, 10 } }, { 12, { 8, 8, 10 } }, { 13.5f, { 200, 90, 10 } }, { 22, { 255, 170, 20 } }, { 31, { 255, 205, 40 } }, { 33, { 110, 60, 5 } },
                 { 35.5f, { 110, 60, 5 } }, { 37.5f, { 255, 240, 140 } }, { 60, { 250, 235, 150 } }, { 85, { 225, 205, 110 } }, { 115, { 170, 160, 60 } } };
    enum { ROUND = 25, RINGS = (int)(sizeof(Ring) / sizeof(Ring[0])) };
    float r = 0.85f * (p->wide > p->high ? p->wide : p->high), mid[3], way[3], one[3], two[3];
    int first = Into->nvert, i, j, k;

    for (k = 0; k < 3; k++) {
        mid[k] = p->at[k] - p->out[k] * r * 0.25f;
        way[k] = p->out[k] + p->x[k] * look[0] + p->up[k] * look[1];
    }
    unit(way);
    for (k = 0; k < 3; k++) {
        one[k] = p->up[k] - way[k] * dot3(p->up, way);
    }
    unit(one);
    two[0] = way[1] * one[2] - way[2] * one[1], two[1] = way[2] * one[0] - way[0] * one[2], two[2] = way[0] * one[1] - way[1] * one[0];
    for (j = 0; j < RINGS; j++) {
        float a = Ring[j].angle * 3.14159265f / 180;

        for (i = 0; i < ROUND; i++) {
            float t = 6.2831853f * (float)i / (ROUND - 1), n[3], at[3];

            for (k = 0; k < 3; k++) {
                n[k] = way[k] * cosf(a) + (one[k] * cosf(t) + two[k] * sinf(t)) * sinf(a);
                at[k] = mid[k] + n[k] * r;
            }
            point(at, n, Ring[j].colour, 250);
        }
    }
    sheet(first, ROUND, RINGS);
    /* angry: each lid's lower towards the nose */
    lid(p, mid, r * 1.13f, 0.26f * inward, (0.42f - 1.0f * shut), 2.3f, goo);
    lid(p, mid, r * 1.10f, 0, -0.62f, -2.3f, goo);
}

/* A place on the mouth's skin, that far out of it */
static void on_skin(const Patch *p, float x, float y, float lift, float at[3]) {
    int k;

    for (k = 0; k < 3; k++) {
        at[k] = p->at[k] + p->x[k] * x + p->up[k] * y + p->out[k] * (lift - p->bend * x * x);
    }
}

static void mouth(const Patch *flat, const float goo[3], float seconds) {
    enum { ROUND = 41, RINGS = 5, TUBE = 9, SIDES = 9 };
    static const float Deep[3] = { 22, 4, 12 }, Edge[3] = { 120, 14, 36 }, Tooth[3] = { 240, 236, 190 }, Root[3] = { 190, 175, 90 };
    Patch round = *flat;
    const Patch *p = &round;
    float w = p->wide * 0.9f, h = (p->high * 0.5f > w * 0.34f ? p->high * 0.5f : w * 0.34f) * (0.86f + 0.14f * sinf(seconds * 2.3f)), lip = w * 0.085f, off = w * 0.05f + fminf(p->proud, w * 0.3f);
    int first = Into->nvert, i, j, k, t;

    /* (round its jaw at least so far: the game's few faces there are nearly flat) */
    round.bend = fmaxf(round.bend, 0.38f / w);
    /* a wide grin, its corners up */
#define GRIN(x) (0.22f * w * ((x) / w) * ((x) / w) - 0.08f * w)
    for (j = 0; j < RINGS; j++) {
        float r = (float)j / (RINGS - 1);

        for (i = 0; i < ROUND; i++) {
            float a = 6.2831853f * (float)i / (ROUND - 1), x = w * r * cosf(a), at[3], c[3];

            on_skin(p, x, GRIN(x) + h * r * sinf(a), off, at);
            for (k = 0; k < 3; k++) {
                c[k] = Deep[k] + (Edge[k] - Deep[k]) * r * r;
            }
            point(at, p->out, c, 170);
        }
    }
    sheet(first, ROUND, RINGS);
    /* its lips */
    first = Into->nvert;
    for (j = 0; j < TUBE; j++) {
        float b = 6.2831853f * (float)j / (TUBE - 1);

        for (i = 0; i < ROUND; i++) {
            float a = 6.2831853f * (float)i / (ROUND - 1), x = w * cosf(a), y = GRIN(x) + h * sinf(a), at[3], n[3], c[3];
            float ex = cosf(a) * h, ey = sinf(a) * w, l = sqrtf(ex * ex + ey * ey);

            on_skin(p, x + ex / l * lip * cosf(b), y + ey / l * lip * cosf(b), off + lip * sinf(b), at);
            for (k = 0; k < 3; k++) {
                n[k] = (p->x[k] * ex / l + p->up[k] * ey / l) * cosf(b) + p->out[k] * sinf(b);
                c[k] = goo[k] * (0.6f + 0.2f * sinf(b));
            }
            point(at, n, c, 225);
        }
    }
    sheet(first, ROUND, TUBE);
    /* and the goo they're drawn out of, back into it all round */
    first = Into->nvert;
    for (j = 0; j < 6; j++) {
        float b = (float)j / 5, back = off - b * (off + w * 0.35f), flare = lip * 0.8f + w * 0.2f * b * b;

        for (i = 0; i < ROUND; i++) {
            float a = 6.2831853f * (float)i / (ROUND - 1), x = w * cosf(a), y = GRIN(x) + h * sinf(a), at[3], n[3], c[3];
            float ex = cosf(a) * h, ey = sinf(a) * w, l = sqrtf(ex * ex + ey * ey);

            on_skin(p, x + ex / l * flare, y + ey / l * flare, back, at);
            for (k = 0; k < 3; k++) {
                n[k] = (p->x[k] * ex / l + p->up[k] * ey / l) + p->out[k] * (0.3f + b);
                c[k] = goo[k] * (0.6f - 0.42f * b);
            }
            point(at, n, c, 225);
        }
    }
    sheet(first, ROUND, 6);
    /* its teeth, uneven, the lower ones between the upper */
    for (t = 0; t < 11; t++) {
        int top = t < 6;
        float x = w * (top ? -0.7f + 0.28f * (float)t : -0.56f + 0.28f * (float)(t - 6)), rim = h * sqrtf(1 - x * x / (w * w)), side = top ? 1 : -1;
        float size = w * 0.115f, len = h * (0.75f + 0.25f * sinf((float)t * 2.7f)) * (rim / h);

        first = Into->nvert;
        for (j = 0; j < 4; j++) {
            float down = (float)j / 3, r = size * (1 - down * down * 0.96f);

            for (i = 0; i < SIDES; i++) {
                float a = 6.2831853f * (float)i / (SIDES - 1), at[3], n[3], c[3];

                on_skin(p, x + r * cosf(a), GRIN(x) + side * (rim - len * down), off + size * 0.35f + r * 0.6f * sinf(a), at);
                for (k = 0; k < 3; k++) {
                    n[k] = p->x[k] * cosf(a) + p->out[k] * sinf(a) - p->up[k] * side * 0.35f;
                    c[k] = Root[k] + (Tooth[k] - Root[k]) * (down < 0.4f ? down / 0.4f : 1);
                }
                point(at, n, c, 200);
            }
        }
        sheet(first, SIDES, 4);
    }
#undef GRIN
}

static int like(const SkinFace *f, uint32_t colour) {
    int k;

    for (k = 0; k < 3 && abs((int)f->mean[k] - (int)(colour >> (16 - k * 8) & 0xFF)) <= 3; k++) {
    }
    return k == 3;
}

/* Where the faces are that `of` marks as that one: 0 if there's next to nothing of them */
static int patch(const SkinFace *faces, const signed char *of, int n, int one, Patch *p) {
    float all = 0, lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f }, up[3] = { 0, 1, 0 }, sq = 0, by = 0;
    int i, j, k;

    memset(p, 0, sizeof(*p));
    for (i = 0; i < n; i++) {
        const SkinFace *f = &faces[i];
        float u[3], w[3], c[3], a;

        if (of[i] != one) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            u[k] = f->at[1][k] - f->at[0][k], w[k] = f->at[2][k] - f->at[0][k];
        }
        c[0] = u[1] * w[2] - u[2] * w[1], c[1] = u[2] * w[0] - u[0] * w[2], c[2] = u[0] * w[1] - u[1] * w[0];
        a = sqrtf(dot3(c, c));
        all += a;
        for (k = 0; k < 3; k++) {
            p->out[k] += c[k];
            p->at[k] += (f->at[0][k] + f->at[1][k] + f->at[2][k]) / 3 * a;
        }
    }
    if (all < 2000 || unit(p->out) < all * 0.2f) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        p->at[k] /= all;
        p->up[k] = up[k] - p->out[k] * p->out[1];
    }
    if (unit(p->up) < 0.05f) {
        return 0;
    }
    p->x[0] = p->up[1] * p->out[2] - p->up[2] * p->out[1], p->x[1] = p->up[2] * p->out[0] - p->up[0] * p->out[2];
    p->x[2] = p->up[0] * p->out[1] - p->up[1] * p->out[0];
    for (i = 0; i < n; i++) {
        for (j = 0; j < 3 && of[i] == one; j++) {
            float d[3], x, y;

            for (k = 0; k < 3; k++) {
                d[k] = faces[i].at[j][k] - p->at[k];
            }
            x = dot3(d, p->x), y = dot3(d, p->up);
            lo[0] = fminf(lo[0], x), hi[0] = fmaxf(hi[0], x), lo[1] = fminf(lo[1], y), hi[1] = fmaxf(hi[1], y);
            sq += x * x * x * x, by -= dot3(d, p->out) * x * x;
        }
    }
    for (k = 0; k < 3; k++) {
        p->at[k] += p->x[k] * (lo[0] + hi[0]) / 2 + p->up[k] * (lo[1] + hi[1]) / 2;
    }
    p->wide = (hi[0] - lo[0]) / 2;
    p->high = (hi[1] - lo[1]) / 2;
    p->bend = sq > 0 ? by / sq : 0;
    p->bend = p->bend < 0 ? 0 : p->bend;
    for (i = 0; i < n; i++) {
        for (j = 0; j < 3 && of[i] == one; j++) {
            float d[3], x;

            for (k = 0; k < 3; k++) {
                d[k] = faces[i].at[j][k] - p->at[k];
            }
            x = dot3(d, p->x);
            p->proud = fmaxf(p->proud, dot3(d, p->out) + p->bend * x * x);
        }
    }
    return p->wide > 4 && p->high > 4;
}

int remaster_monster_face(RemasterMesh *m, const SkinFace *faces, int n, uint32_t eyes, uint32_t mouth_, const float goo[3], float seconds, const float seen[3]) {
    enum { VERTS = 2600, TRIS = 5200, MOST = 512 };
    signed char of[MOST];
    Patch p[2], jaw;
    int i, j, a, b, num = 0, found[2] = { 0, 0 }, more;
    float t = fmodf(seconds, 3.7f), shut = t < 0.09f ? t / 0.09f : t < 0.24f ? (0.24f - t) / 0.15f : 0, look[2];

    if (n > MOST) {
        return 0;
    }
    if (m->pos == NULL) {
        m->surface = calloc(VERTS, sizeof(*m->surface));
        if (m->surface == NULL || !remaster_mesh_reserve(m, VERTS, TRIS) || !remaster_mesh_add_part(m, 0, 0, -1)) {
            free(m->pos);
            m->pos = NULL;
            return 0;
        }
    }
    RoomV = VERTS, RoomT = TRIS;
    Into = m;
    m->nvert = m->ntri = 0;
    memset(of, -1, sizeof(of));
    /* its eyes apart: a face is of the one it shares a corner with */
    for (i = 0; i < n; i++) {
        of[i] = like(&faces[i], mouth_) ? 9 : like(&faces[i], eyes) ? 8 : -1;
    }
    for (i = 0; i < n && num < 2; i++) {
        if (of[i] != 8) {
            continue;
        }
        of[i] = (signed char)num;
        do {
            more = 0;
            for (a = 0; a < n; a++) {
                for (b = 0; b < n && of[a] == 8; b++) {
                    for (j = 0; j < 9 && of[b] == num && of[a] == 8; j++) {
                        if (memcmp(faces[a].at[j / 3], faces[b].at[j % 3], sizeof(float) * 3) == 0) {
                            of[a] = (signed char)num;
                            more = 1;
                        }
                    }
                }
            }
        } while (more);
        num++;
    }
    look[0] = 0.22f * sinf(seconds * 0.9f) * (sinf(seconds * 0.37f) > 0 ? 1 : 0.3f);
    look[1] = -0.12f;
    for (i = 0; i < num; i++) {
        found[i] = patch(faces, of, n, i, &p[i]);
    }
    for (i = 0; i < num; i++) {
        float d[3] = { 0, 0, 0 };

        if (!found[i] || dot3(p[i].out, seen) < -0.35f) {
            continue;
        }
        for (j = 0; j < 3 && num == 2 && found[1 - i]; j++) {
            d[j] = p[1 - i].at[j] - p[i].at[j];
        }
        a = dot3(d, p[i].x) > 0 ? 1 : -1;
        eye(&p[i], num == 2 && found[1 - i] ? (float)-a : 0, shut, look, goo);
    }
    if (patch(faces, of, n, 9, &jaw) && dot3(jaw.out, seen) > -0.1f) {
        mouth(&jaw, goo, seconds);
    }
    m->parts[0].count = m->ntri;
    m->changes++;
    return m->ntri > 0;
}

/* The remaster layer's models (model.h; docs/REMASTER.md). A hero's is remaster/NAME.glb if the player has one there, or else read
 * from their own copy of Crash Team Racing Nitro-Fueled (nitro.c), as the port ships no art: a model from another game they own, or
 * made by them. Only its rest pose is read, as
 * this is a proof of concept: no skin is played, so it stands as it was exported. With none, a stand-in is made here: a body, a
 * head and a nose to show which way it faces, in the hero's own colours. */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#include "cgltf.h"
#include "../platform/folders.h"
#include "model.h"
#include "nitro.h"
#include "prepared.h"
#include "props.h"

#define MAX_HEROES REMASTER_FIGURES
#define MAX_IMAGE_SIDE 512

static const char *const HeroFiles[MAX_HEROES] = { "crash", "coco", "cortex", "brio", "tiny", "kong", "dingodile", "kanga",
                                                  "papu", "komodojoe", "komodomoe", "oxide", "polarbear", "ripperroo" };
/* the stand-ins' body and head colours, 0xRRGGBB */
static const uint32_t HeroColours[MAX_HEROES][2] = {
    { 0xE8701C, 0xE8701C }, { 0xF0A0C0, 0xF2C49A }, { 0xF0D040, 0xF2D0A8 }, { 0xE8E8E0, 0x88C060 },
    { 0xC89048, 0xD8A858 }, { 0x9090A0, 0xA8A8B8 }, { 0x6A8A3A, 0x8AA04A }, { 0xC86428, 0xD88040 },
    { 0xE0A050, 0xE0A050 }, { 0x60A040, 0x60A040 }, { 0x909030, 0x909030 }, { 0x50A050, 0x50A050 }, { 0xF0F0E8, 0xF0F0E8 }, { 0x3060E0, 0x3060E0 },
};

static RemasterMesh Meshes[MAX_HEROES];
static const char *Source[MAX_HEROES];

static uint32_t rgba_of(uint32_t rrggbb) {
    return ((rrggbb >> 16) & 0xFF) | (rrggbb & 0xFF00) | ((rrggbb & 0xFF) << 16) | 0xFF000000u;
}

/* --- growing the arrays --- */

int remaster_mesh_reserve(RemasterMesh *m, int nvert, int ntri) {
    float *pos = realloc(m->pos, sizeof(float) * 3 * (size_t)nvert);
    float *normal = pos != NULL ? realloc(m->normal, sizeof(float) * 3 * (size_t)nvert) : NULL;
    float *uv = normal != NULL ? realloc(m->uv, sizeof(float) * 2 * (size_t)nvert) : NULL;
    uint32_t *rgba = uv != NULL ? realloc(m->rgba, sizeof(uint32_t) * (size_t)nvert) : NULL;
    uint32_t *tri = rgba != NULL ? realloc(m->tri, sizeof(uint32_t) * 3 * (size_t)ntri) : NULL;

    if (pos != NULL) {
        m->pos = pos;
    }
    if (normal != NULL) {
        m->normal = normal;
    }
    if (uv != NULL) {
        m->uv = uv;
    }
    if (rgba != NULL) {
        m->rgba = rgba;
    }
    if (tri != NULL) {
        m->tri = tri;
    }
    /* a model with a skeleton: each point's bones too, none until they're read */
    if (tri != NULL && m->nbones > 0 && nvert > m->nvert) {
        unsigned char *bone = realloc(m->skin_bone, 4 * (size_t)nvert);
        unsigned char *share = bone != NULL ? realloc(m->skin_share, 4 * (size_t)nvert) : NULL;

        if (bone != NULL) {
            m->skin_bone = bone;
        }
        if (share == NULL) {
            return 0;
        }
        m->skin_share = share;
        memset(m->skin_bone + 4 * (size_t)m->nvert, 0, 4 * (size_t)(nvert - m->nvert));
        memset(m->skin_share + 4 * (size_t)m->nvert, 0, 4 * (size_t)(nvert - m->nvert));
    }
    return tri != NULL;
}

int remaster_mesh_add_part(RemasterMesh *m, int first, int count, int image) {
    RemasterPart *p = realloc(m->parts, sizeof(*p) * (size_t)(m->nparts + 1));

    if (p == NULL) {
        return 0;
    }
    m->parts = p;
    p[m->nparts].first = first;
    p[m->nparts].count = count;
    p[m->nparts].image = image;
    m->nparts++;
    return 1;
}

static void bounds(RemasterMesh *m) {
    int v, k;

    for (k = 0; k < 3; k++) {
        m->min[k] = m->nvert > 0 ? m->pos[k] : 0;
        m->max[k] = m->min[k];
    }
    for (v = 0; v < m->nvert; v++) {
        for (k = 0; k < 3; k++) {
            float c = m->pos[v * 3 + k];

            m->min[k] = c < m->min[k] ? c : m->min[k];
            m->max[k] = c > m->max[k] ? c : m->max[k];
        }
    }
}

/* Normals from the faces, for a file that has none */
void remaster_mesh_face_normals(RemasterMesh *m, int from_vert) {
    int t, v, k;

    for (v = from_vert; v < m->nvert; v++) {
        m->normal[v * 3] = m->normal[v * 3 + 1] = m->normal[v * 3 + 2] = 0;
    }
    for (t = 0; t < m->ntri; t++) {
        const uint32_t *i = &m->tri[t * 3];
        const float *a = &m->pos[i[0] * 3], *b = &m->pos[i[1] * 3], *c = &m->pos[i[2] * 3];
        float e1[3], e2[3], n[3];

        if ((int)i[0] < from_vert && (int)i[1] < from_vert && (int)i[2] < from_vert) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            e1[k] = b[k] - a[k];
            e2[k] = c[k] - a[k];
        }
        n[0] = e1[1] * e2[2] - e1[2] * e2[1];
        n[1] = e1[2] * e2[0] - e1[0] * e2[2];
        n[2] = e1[0] * e2[1] - e1[1] * e2[0];
        for (v = 0; v < 3; v++) {
            if ((int)i[v] >= from_vert) {
                for (k = 0; k < 3; k++) {
                    m->normal[i[v] * 3 + k] += n[k];
                }
            }
        }
    }
    for (v = from_vert; v < m->nvert; v++) {
        float *n = &m->normal[v * 3], l = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);

        if (l > 0) {
            n[0] /= l;
            n[1] /= l;
            n[2] /= l;
        } else {
            n[1] = 1;
        }
    }
}

/* --- the stand-in --- */

/* A surface turned round the y axis, moved forward by cz: each ring a height and a radius, `sides` points round */
static void lathe(RemasterMesh *m, const float (*rings)[2], int nrings, int sides, float cz, uint32_t colour) {
    int base = m->nvert, r, s;

    if (!remaster_mesh_reserve(m, m->nvert + nrings * sides, m->ntri + (nrings - 1) * sides * 2)) {
        return;
    }
    for (r = 0; r < nrings; r++) {
        for (s = 0; s < sides; s++) {
            float a = 2 * (float)M_PI * (float)s / (float)sides;
            int v = m->nvert++;

            m->pos[v * 3] = rings[r][1] * sinf(a);
            m->pos[v * 3 + 1] = rings[r][0];
            m->pos[v * 3 + 2] = rings[r][1] * cosf(a) + cz;
            m->uv[v * 2] = 0;
            m->uv[v * 2 + 1] = 0;
            m->rgba[v] = rgba_of(colour);
        }
    }
    for (r = 0; r + 1 < nrings; r++) {
        for (s = 0; s < sides; s++) {
            uint32_t a = (uint32_t)(base + r * sides + s), b = (uint32_t)(base + r * sides + (s + 1) % sides);
            uint32_t c = a + (uint32_t)sides, d = b + (uint32_t)sides;
            uint32_t *t = &m->tri[m->ntri * 3];

            t[0] = a, t[1] = c, t[2] = b;
            t[3] = b, t[4] = c, t[5] = d;
            m->ntri += 2;
        }
    }
}

/* A sphere's rings, from its foot to its top, about height y0 */
static int sphere_rings(float (*out)[2], int n, float y0, float radius, float squash) {
    int i;

    for (i = 0; i < n; i++) {
        float a = (float)M_PI * (float)i / (float)(n - 1);

        out[i][0] = y0 - cosf(a) * radius * squash;
        out[i][1] = sinf(a) * radius;
    }
    return n;
}

static void make_standin(RemasterMesh *m, int hero) {
    float rings[16][2];
    int n, first = 0;

    memset(m, 0, sizeof(*m));
    /* a body 0.62 tall, a head on it, and a nose forward (+z) on the head: 1 tall in all */
    n = sphere_rings(rings, 14, 0.33f, 0.26f, 1.25f);
    lathe(m, (const float(*)[2])rings, n, 16, 0, HeroColours[hero][0]);
    n = sphere_rings(rings, 12, 0.80f, 0.20f, 1.0f);
    lathe(m, (const float(*)[2])rings, n, 16, 0, HeroColours[hero][1]);
    n = sphere_rings(rings, 8, 0.78f, 0.06f, 1.0f);
    lathe(m, (const float(*)[2])rings, n, 10, 0.21f, 0x202020);
    remaster_mesh_face_normals(m, 0);
    remaster_mesh_add_part(m, first, m->ntri, -1);
    bounds(m);
    m->standin = 1;
}

/* --- pictures --- */

/* A picture halved until it's small enough to share the atlas with the game's own textures, each texel the mean of those it covers */
static RemasterImage shrink(const uint32_t *px, int w, int h, int pitch, int side) {
    RemasterImage out = { 0 };
    int step = 1, x, y, i, j, k;

    side = side > 0 ? side : MAX_IMAGE_SIDE;
    while (w / step > side || h / step > side) {
        step *= 2;
    }
    out.w = w / step > 0 ? w / step : 1;
    out.h = h / step > 0 ? h / step : 1;
    out.rgba = malloc(sizeof(uint32_t) * (size_t)out.w * (size_t)out.h);
    for (y = 0; out.rgba != NULL && y < out.h; y++) {
        for (x = 0; x < out.w; x++) {
            uint32_t sum[4] = { 0, 0, 0, 0 }, n = 0, c = 0, a;
            uint64_t seen[3] = { 0, 0, 0 };

            for (j = 0; j < step && y * step + j < h; j++) {
                for (i = 0; i < step && x * step + i < w; i++) {
                    uint32_t p = px[(size_t)(y * step + j) * (size_t)pitch + (size_t)(x * step + i)];

                    for (k = 0; k < 4; k++) {
                        sum[k] += (p >> (k * 8)) & 0xFF;
                    }
                    /* the colour by how much each texel shows: a see-through texel's colour (a decal's red behind its letters) isn't
                       seen, so isn't averaged in */
                    for (k = 0; k < 3; k++) {
                        seen[k] += (uint64_t)((p >> (k * 8)) & 0xFF) * (p >> 24);
                    }
                    n++;
                }
            }
            a = sum[3];
            for (k = 0; k < 4 && n > 0; k++) {
                c |= (k < 3 && a > 0 ? (uint32_t)(seen[k] / a) : sum[k] / n) << (k * 8);
            }
            out.rgba[(size_t)y * out.w + x] = c;
        }
    }
    return out;
}

/* A decal's see-through texels given the colour of the ones that show beside them, a few texels out: filtered, a letter's edge then
   fades to nothing rather than to the colour behind it in the picture (a red fringe) */
static void bleed(RemasterImage *im) {
    int pass, x, y, d;
    uint8_t *done = calloc((size_t)im->w * (size_t)im->h, 1);

    if (done == NULL) {
        return;
    }
    for (y = 0; y < im->h; y++) {
        for (x = 0; x < im->w; x++) {
            done[(size_t)y * im->w + x] = (im->rgba[(size_t)y * im->w + x] >> 24) >= 128;
        }
    }
    for (pass = 0; pass < 4; pass++) {
        for (y = 0; y < im->h; y++) {
            for (x = 0; x < im->w; x++) {
                uint32_t sum[3] = { 0, 0, 0 }, n = 0, *p = &im->rgba[(size_t)y * im->w + x];

                if (done[(size_t)y * im->w + x] & 1) {
                    continue;
                }
                for (d = 0; d < 4; d++) {
                    int nx = x + (d == 0) - (d == 1), ny = y + (d == 2) - (d == 3);

                    if (nx >= 0 && ny >= 0 && nx < im->w && ny < im->h && (done[(size_t)ny * im->w + nx] & 1)) {
                        uint32_t q = im->rgba[(size_t)ny * im->w + nx];

                        sum[0] += q & 0xFF, sum[1] += (q >> 8) & 0xFF, sum[2] += (q >> 16) & 0xFF;
                        n++;
                    }
                }
                if (n > 0) {
                    *p = (*p & 0xFF000000u) | (sum[0] / n) | (sum[1] / n) << 8 | (sum[2] / n) << 16;
                    done[(size_t)y * im->w + x] = 2; /* coloured this pass: a source from the next */
                }
            }
        }
        for (x = 0; x < im->w * im->h; x++) {
            done[x] = done[x] != 0;
        }
    }
    free(done);
}

int remaster_mesh_add_image(RemasterMesh *m, const uint32_t *rgba, int w, int h) {
    RemasterImage *grown;

    if (rgba == NULL || w <= 0 || h <= 0) {
        return -1;
    }
    grown = realloc(m->images, sizeof(*grown) * (size_t)(m->nimages + 1));
    if (grown == NULL) {
        return -1;
    }
    m->images = grown;
    m->images[m->nimages] = shrink(rgba, w, h, w, m->max_side);
    if (m->images[m->nimages].rgba == NULL) {
        return -1;
    }
    {
        const RemasterImage *im = &m->images[m->nimages];
        size_t i, n = (size_t)im->w * (size_t)im->h;

        m->images[m->nimages].cutout = 0;
        for (i = 0; i < n; i++) {
            if ((im->rgba[i] >> 24) < 128) {
                m->images[m->nimages].cutout = 1;
                break;
            }
        }
        if (m->images[m->nimages].cutout) {
            bleed(&m->images[m->nimages]);
        }
    }
    return m->nimages++;
}

/* The mean of a picture's texels under one of a smaller picture's (x, y of tw by th), each channel */
static void mean_under(const uint32_t *px, int w, int h, int x, int y, int tw, int th, uint32_t out[4]) {
    int x0 = x * w / tw, x1 = (x + 1) * w / tw, y0 = y * h / th, y1 = (y + 1) * h / th, i, j, c;
    uint32_t n;

    x1 = x1 > x0 ? x1 : x0 + 1;
    y1 = y1 > y0 ? y1 : y0 + 1;
    x1 = x1 > w ? w : x1;
    y1 = y1 > h ? h : y1;
    out[0] = out[1] = out[2] = out[3] = 0;
    for (j = y0; j < y1; j++) {
        for (i = x0; i < x1; i++) {
            uint32_t p = px[(size_t)j * (size_t)w + (size_t)i];

            for (c = 0; c < 4; c++) {
                out[c] += (p >> (c * 8)) & 0xFF;
            }
        }
    }
    n = (uint32_t)((x1 - x0) * (y1 - y0));
    for (c = 0; c < 4 && n > 0; c++) {
        out[c] = (out[c] + n / 2) / n;
    }
}

void remaster_mesh_image_surface(RemasterMesh *m, int image, const uint32_t *normal, int nw, int nh, const uint32_t *gloss, int gw,
                                 int gh) {
    RemasterImage *im;
    int tw, th, x, y;
    uint32_t *s;

    if (image < 0 || image >= m->nimages || (normal == NULL && gloss == NULL)) {
        return;
    }
    im = &m->images[image];
    tw = im->w / 2 > 0 ? im->w / 2 : 1;
    th = im->h / 2 > 0 ? im->h / 2 : 1;
    s = malloc(sizeof(uint32_t) * (size_t)tw * (size_t)th);
    if (s == NULL) {
        return;
    }
    for (y = 0; y < th; y++) {
        for (x = 0; x < tw; x++) {
            uint32_t n[4] = { 128, 128, 0, 0 }, g[4] = { 0, 0, 0, 0 };

            if (normal != NULL && nw > 0 && nh > 0) {
                mean_under(normal, nw, nh, x, y, tw, th, n);
            }
            if (gloss != NULL && gw > 0 && gh > 0) {
                mean_under(gloss, gw, gh, x, y, tw, th, g);
            }
            s[(size_t)y * (size_t)tw + (size_t)x] = n[0] | n[1] << 8 | g[1] << 16 | g[2] << 24;
        }
    }
    free(im->surface);
    im->surface = s;
    im->sw = tw;
    im->sh = th;
}

int remaster_mesh_finish(RemasterMesh *m) {
    bounds(m);
    return m->ntri > 0 && m->max[1] > m->min[1];
}

void remaster_mesh_free(RemasterMesh *m) {
    int i;

    for (i = 0; i < m->nimages; i++) {
        free(m->images[i].rgba);
        free(m->images[i].surface);
    }
    free(m->images);
    free(m->pos);
    free(m->normal);
    free(m->uv);
    free(m->rgba);
    free(m->surface);
    free(m->tri);
    free(m->parts);
    free(m->bone_name);
    free(m->bone_parent);
    free(m->bone_at);
    free(m->bone_order);
    free(m->bone_back);
    free(m->skin_bone);
    free(m->skin_share);
    memset(m, 0, sizeof(*m));
}

/* --- a glTF --- */

static int read_image(const cgltf_image *img, RemasterImage *out) {
    const cgltf_buffer_view *bv = img->buffer_view;
    SDL_Surface *loaded, *rgba;
    SDL_IOStream *io;

    memset(out, 0, sizeof(*out));
    if (bv == NULL || bv->buffer == NULL || bv->buffer->data == NULL) {
        return 0;
    }
    io = SDL_IOFromConstMem((const uint8_t *)bv->buffer->data + bv->offset, bv->size);
    loaded = io != NULL ? SDL_LoadPNG_IO(io, true) : NULL;
    if (loaded == NULL) {
        return 0;
    }
    rgba = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(loaded);
    if (rgba == NULL) {
        return 0;
    }
    {
        RemasterImage made = shrink((const uint32_t *)rgba->pixels, rgba->w, rgba->h, rgba->pitch / 4, 0);

        *out = made;
    }
    SDL_DestroySurface(rgba);
    return out->rgba != NULL;
}

static int image_of(RemasterMesh *m, const cgltf_data *d, const cgltf_image *img, int *seen) {
    int i = (int)(img - d->images);
    RemasterImage *grown;

    if (seen[i] != -2) {
        return seen[i];
    }
    seen[i] = -1;
    grown = realloc(m->images, sizeof(*grown) * (size_t)(m->nimages + 1));
    if (grown == NULL) {
        return -1;
    }
    m->images = grown;
    if (read_image(img, &m->images[m->nimages])) {
        seen[i] = m->nimages++;
    }
    return seen[i];
}

static void add_primitive(RemasterMesh *m, const cgltf_data *d, const cgltf_node *node, const cgltf_primitive *prim, int *seen) {
    const cgltf_accessor *pos = NULL, *nrm = NULL, *uv = NULL, *col = NULL;
    float world[16], factor[4] = { 1, 1, 1, 1 };
    int base = m->nvert, first = m->ntri, image = -1, n, nidx, v, k;
    size_t a;

    if (prim->type != cgltf_primitive_type_triangles) {
        return;
    }
    for (a = 0; a < prim->attributes_count; a++) {
        const cgltf_attribute *at = &prim->attributes[a];

        if (at->type == cgltf_attribute_type_position) {
            pos = at->data;
        } else if (at->type == cgltf_attribute_type_normal) {
            nrm = at->data;
        } else if (at->type == cgltf_attribute_type_texcoord && at->index == 0) {
            uv = at->data;
        } else if (at->type == cgltf_attribute_type_color && at->index == 0) {
            col = at->data;
        }
    }
    if (pos == NULL) {
        return;
    }
    n = (int)pos->count;
    nidx = prim->indices != NULL ? (int)prim->indices->count : n;
    if (m->ntri + nidx / 3 > REMASTER_MAX_TRIS || !remaster_mesh_reserve(m, m->nvert + n, m->ntri + nidx / 3)) {
        return;
    }
    if (prim->material != NULL) {
        const cgltf_material *mat = prim->material;

        if (mat->has_pbr_metallic_roughness) {
            memcpy(factor, mat->pbr_metallic_roughness.base_color_factor, sizeof(factor));
            if (mat->pbr_metallic_roughness.base_color_texture.texture != NULL &&
                mat->pbr_metallic_roughness.base_color_texture.texture->image != NULL) {
                image = image_of(m, d, mat->pbr_metallic_roughness.base_color_texture.texture->image, seen);
            }
        }
    }
    /* a skinned mesh is in its skin's space: only a plain one goes where its node puts it */
    if (node->skin == NULL) {
        cgltf_node_transform_world(node, world);
    } else {
        memset(world, 0, sizeof(world));
        world[0] = world[5] = world[10] = world[15] = 1;
    }
    for (v = 0; v < n; v++) {
        float p[3], q[4] = { 1, 1, 1, 1 }, t[2] = { 0, 0 };

        cgltf_accessor_read_float(pos, (cgltf_size)v, p, 3);
        for (k = 0; k < 3; k++) {
            m->pos[(base + v) * 3 + k] = world[k] * p[0] + world[4 + k] * p[1] + world[8 + k] * p[2] + world[12 + k];
        }
        if (nrm != NULL) {
            float r[3], l;

            cgltf_accessor_read_float(nrm, (cgltf_size)v, r, 3);
            for (k = 0; k < 3; k++) {
                m->normal[(base + v) * 3 + k] = world[k] * r[0] + world[4 + k] * r[1] + world[8 + k] * r[2];
            }
            l = sqrtf(m->normal[(base + v) * 3] * m->normal[(base + v) * 3] + m->normal[(base + v) * 3 + 1] * m->normal[(base + v) * 3 + 1] +
                      m->normal[(base + v) * 3 + 2] * m->normal[(base + v) * 3 + 2]);
            for (k = 0; k < 3 && l > 0; k++) {
                m->normal[(base + v) * 3 + k] /= l;
            }
        }
        if (uv != NULL) {
            cgltf_accessor_read_float(uv, (cgltf_size)v, t, 2);
        }
        m->uv[(base + v) * 2] = t[0];
        m->uv[(base + v) * 2 + 1] = t[1];
        if (col != NULL) {
            cgltf_accessor_read_float(col, (cgltf_size)v, q, cgltf_num_components(col->type));
        }
        for (k = 0; k < 4; k++) {
            float c = q[k] * factor[k];

            q[k] = c < 0 ? 0 : c > 1 ? 1 : c;
        }
        m->rgba[base + v] = (uint32_t)(q[0] * 255) | (uint32_t)(q[1] * 255) << 8 | (uint32_t)(q[2] * 255) << 16 | 0xFF000000u;
    }
    m->nvert += n;
    for (v = 0; v + 2 < nidx; v += 3) {
        for (k = 0; k < 3; k++) {
            size_t i = prim->indices != NULL ? cgltf_accessor_read_index(prim->indices, (cgltf_size)(v + k)) : (size_t)(v + k);

            m->tri[m->ntri * 3 + k] = (uint32_t)(base + (int)(i < (size_t)n ? i : 0));
        }
        m->ntri++;
    }
    if (nrm == NULL) {
        remaster_mesh_face_normals(m, base);
    }
    remaster_mesh_add_part(m, first, m->ntri - first, image);
}

static int read_glb(RemasterMesh *m, const void *glb, size_t size) {
    cgltf_options opts;
    cgltf_data *d = NULL;
    int *seen;
    size_t i, p;

    memset(m, 0, sizeof(*m));
    memset(&opts, 0, sizeof(opts));
    if (cgltf_parse(&opts, glb, size, &d) != cgltf_result_success || cgltf_load_buffers(&opts, d, NULL) != cgltf_result_success) {
        cgltf_free(d);
        return 0;
    }
    seen = malloc(sizeof(int) * (d->images_count + 1));
    if (seen == NULL) {
        cgltf_free(d);
        return 0;
    }
    for (i = 0; i < d->images_count; i++) {
        seen[i] = -2;
    }
    for (i = 0; i < d->nodes_count; i++) {
        if (d->nodes[i].mesh != NULL) {
            for (p = 0; p < d->nodes[i].mesh->primitives_count; p++) {
                add_primitive(m, d, &d->nodes[i], &d->nodes[i].mesh->primitives[p], seen);
            }
        }
    }
    free(seen);
    cgltf_free(d);
    return remaster_mesh_finish(m);
}

static void *load_from(const char *dir, const char *name, size_t *size) {
    char path[1024];

    if (dir == NULL) {
        return NULL;
    }
    SDL_snprintf(path, sizeof(path), "%sremaster/%s.glb", dir, name);
    return SDL_LoadFile(path, size);
}

/* The Bearminator's: no racer, but Crash 2's giant polar bear, in the levels he sits in */
static int read_bear(RemasterMesh *m) {
    static const char *const In[] = { "h100_hub_chunk_glacier_park.pak", "t143_polar_pass.pak" };
    int i;

    for (i = 0; i < (int)SDL_arraysize(In); i++) {
        if (nitro_read_figure(m, In[i], "actors/Octane/Levels/Global/Props/GiantPolarBear.igz", nitro_folder(), 1)) {
            return 1;
        }
        remaster_mesh_free(m);
    }
    return 0;
}

#define HERO_TRIS 7000 /* the most a hero or a boss has */

static void load_hero(int i) {
    size_t size = 0;
    void *glb;

    glb = load_from(SDL_GetBasePath(), HeroFiles[i], &size);
    if (glb == NULL) {
        glb = load_from(folders_user(), HeroFiles[i], &size);
    }
    if (glb != NULL && read_glb(&Meshes[i], glb, size)) {
        Source[i] = "file";
    } else {
        if (glb != NULL) {
            remaster_note("remaster: remaster/%s.glb isn't a glTF with triangles", HeroFiles[i]);
        }
        char key[32];

        SDL_snprintf(key, sizeof(key), "hero %d", i + 1);
        remaster_mesh_free(&Meshes[i]);
        if (prepared_mesh(key, &Meshes[i], NULL, 0)) {
            Source[i] = "Nitro-Fueled";
        } else if (i + 1 == REMASTER_BEAR ? read_bear(&Meshes[i]) : nitro_read_hero(&Meshes[i], i + 1, nitro_folder())) {
            Source[i] = "Nitro-Fueled";
            /* (13,600 of them for a figure two hundred pixels tall, four at a time, was a quarter of what a frame had to draw) */
            remaster_mesh_simplify(&Meshes[i], HERO_TRIS);
            prepared_mesh_keep(key, &Meshes[i], NULL, 0);
        } else if (getenv("CRASHBASH_REMASTER_STANDINS") != NULL) {
            /* a stand-in only when asked for, to see the layer working without any art */
            remaster_mesh_free(&Meshes[i]);
            make_standin(&Meshes[i], i);
            Source[i] = Meshes[i].ntri > 0 ? "stand-in" : "none";
        } else {
            /* none: the game's own model stays */
            remaster_mesh_free(&Meshes[i]);
            Source[i] = "none (the game's own)";
        }
    }
    SDL_free(glb);
    prepared_mesh_sums(&Meshes[i]);
    remaster_note("remaster: %s's model: %s (%d triangles, %d pictures)", HeroFiles[i], Source[i], Meshes[i].ntri, Meshes[i].nimages);
}

/* All eight are read at once, on a thread of their own, the first time they're wanted: reading them takes a second or two, which in
   the game's step would stop it. Until they're all read, every hero is the game's own. */
static SDL_AtomicInt Phase; /* 0 not started, 1 reading, 2 read */
static char Notes[262144];
static size_t NotesUsed, NotesShown; /* (shown: by the game's thread, up to what the reader has said is whole) */
static SDL_AtomicInt NotesReady;

void remaster_note(const char *format, ...) {
    va_list ap;
    int n;

    va_start(ap, format);
    n = SDL_vsnprintf(Notes + NotesUsed, sizeof(Notes) - NotesUsed, format, ap);
    va_end(ap);
    if (n >= 0 && NotesUsed + (size_t)n + 1 < sizeof(Notes)) {
        NotesUsed += (size_t)n;
        Notes[NotesUsed++] = '\n';
        Notes[NotesUsed] = 0;
    }
}

/* The game's other models swapped too (the props: crates, fruit, an arena's plants): a model of the bank, one entity of it, a run
   of them (FIRST-LAST) or all (*), and the Nitro-Fueled archive and file of the model drawn instead. From remaster/props.txt in
   the user's folder, then the built-in ones, a line each: BANK ENTITY ARCHIVE FILE, then any of the words of RemasterFit (model.h)
   and turn=DEGREES; # for a note. The first that matches is drawn. */
#define MAX_PROPS REMASTER_MAX_PROPS
typedef struct {
    int bank, entity, last; /* entity -1: all of them */
    char archive[64], file[192];
    float turn;        /* turned about its upright by this, in degrees, as it's read (a placed piece's is its fit's, as it's drawn) */
    float crop[4];     /* "crop=X0,X1,Z0,Z1": only that rectangle of its plan, in its own units, is read (crops: there is one) */
    int crops;
    int fringe;        /* "fringe=N": the piece is made a strip of grass with a ragged edge, its picture N times along, the edge the
                          other one for N less than 0 (fringe_mesh) */
    float wander;      /* "wander=A": a fringe's ragged edge wanders, over that much of its width (fringe_mesh) */
    float bend;        /* "bend=B": a fringe lies down a bank, to B of its width, and flat from its foot */
    float ground;      /* "ground=N": the file is a ground's picture, and the piece a floor of it, N copies across, with a rim "rim=W"
                          wide, coloured "tint=R,G,B" (ground_mesh) */
    float rim, tint[3];
    int pane;          /* "pane": a ground's picture whole, once across and once down (a view behind a little scene) */
    char acts[160];    /* "act=": its moves' names */
    int most;          /* "most=N": drawn with so many triangles at most (0: REMASTER_SCENERY_TRIS), for one put in many places or far off */
    int built_in;      /* one of the built-in lines, not the player's: a model's placed pieces are all of the one or of the other */
    int pics;          /* the line whose pictures its are (same's, or for a bar, the first of its picture) */
    int group;         /* the arena it's for (line_group), or 0 */
    int off;           /* a placed piece of a model one of whose pieces wasn't read: none is drawn, and the model stays the game's */
    RemasterFit fit;
    int same;          /* the prop whose model it is: its own index, or an earlier one's of the same file and turn */
    RemasterMesh mesh;
} Prop;
static Prop Props[MAX_PROPS];
static int NumProps;
/* The props are read in turns (load_all): the heroes, the player's own lines and the built-in ones every game shares at the start,
   then each arena's pieces, the arena the game is drawing first. The game reads only as many as the reader has finished (Ready),
   which the reader never changes again. */
static SDL_AtomicInt Ready;
/* The models whose lines are another's (model.h, remaster_like) */
static struct {
    int bank, first, last, to, as;
    unsigned parts;
} Likes[400];
static int NumLikes;

static unsigned LikeParts; /* the parts of the last model asked for that it has ("shot=") */

int remaster_like(int bank, int *entity) {
    int i, to = bank;

    LikeParts = ~0u;
    for (i = 0; i < NumLikes; i++) {
        if (Likes[i].bank == bank) {
            to = Likes[i].to;
            if (entity == NULL) {
                break;
            }
            if (*entity >= Likes[i].first && *entity <= Likes[i].last) {
                *entity = Likes[i].as;
                LikeParts = Likes[i].parts;
                return to;
            }
        }
    }
    return entity == NULL ? to : bank;
}

/* The arenas: each a model bank with a light of its own, named by a "look" line (add_look), the built-in lines' and then the
   player's. They're set before the game is told the models are ready, and not changed after. An arena's pieces are read when
   the game first loads or draws it (WantBank: the latest asked for first), not before: there are dozens. */
#define MAX_ARENAS 128
static RemasterLook Arenas[MAX_ARENAS];
static int NumArenas;
static SDL_AtomicInt ArenaRead[MAX_ARENAS], WantBank[256], WantTick;
/* And the banks whose built-in lines are for what a hero rides or holds, or the tanks, the airboats and Ballistix's cars, read the same way
   (each line's group is its bank) */
static short Late[96];
static int NumLate;
static SDL_AtomicInt LateRead[96];
/* The arenas read ahead, asked for or not, in this order: the menus' (DB_MainmenuModels), the level select's little scenes, and the
   cutscenes' places, that the opening and the masks' speeches need as they start. PLAY waits for them (remaster_models_ahead) */
static const short Ahead[] = { 199, 230, 229, 222, 201, 200 };
static SDL_AtomicInt HeroesRead; /* of the first part of that wait, for its bar */
/* A level's being played that isn't one of those: nothing's read then but what it asks for */
static SDL_AtomicInt Playing;
/* The banks asked for by the last level that was loaded (remaster_arenas_wait) */
static uint8_t Fresh[256];

static int AddingGroup = -1; /* the lines being added: an arena's bank, 0 for those that are no arena's, -1 for all */

/* The arena a line is for: its model's bank, or the one it's drawn with ("with="), if that's an arena's; or 0 */
static int line_group(int bank, int with) {
    int i;

    for (i = 0; i < NumArenas; i++) {
        if (bank == Arenas[i].bank || with == Arenas[i].bank) {
            return Arenas[i].bank;
        }
    }
    for (i = 0; i < NumLate; i++) {
        if (bank == Late[i]) {
            return bank;
        }
    }
    return 0;
}

static void add_late(const char *line) {
    /* the tanks, the airboats, the ball cars, and the banks of things only some games have */
    static const short Things[] = { 25, 27, 45, 55, 56, 57, 60, 61, 79, 80, 83, 97, 122, 123, 124, 128, 130, 133, 145, 170, 196 };
    int bank = atoi(line), i, thing = 0;

    for (i = 0; i < (int)SDL_arraysize(Things); i++) {
        thing |= Things[i] == bank;
    }

    if (bank <= 0 || bank >= (int)SDL_arraysize(WantBank) ||
        (strstr(line, " ride ") == NULL && !thing)) {
        return;
    }
    for (i = 0; i < NumLate && Late[i] != bank; i++) {
    }
    if (i == NumLate && NumLate < (int)SDL_arraysize(Late)) {
        Late[NumLate++] = (short)bank;
    }
}

/* "look BANK UP ROUND R,G,B FROM TO MUCH R,G,B R,G,B R,G,B [R,G,B]": an arena, and its light (RemasterLook): where the sun
   stands and what it adds, the haze's start, end, strength and colour, the empty picture's colour (of 255), what a figure's
   light is multiplied by and, if given, what a placed piece's is. The sky's and the ground's light are every arena's the same:
   the arenas' pieces were chosen and tinted by eye under them, and an arena's mood is its sun, haze, lamps and tints. A second
   line for a bank takes the first's place (a player's, to try a light). Returns whether the line was a look's. */
static int add_look(const char *line) {
    RemasterLook l = { 0, { 0.74f, 0.80f, 0.90f }, { 0.52f, 0.47f, 0.38f }, { 1.55f, 1.5f, 1.35f }, { 0.75f, 0.85f, 0.6f },
                       { 0.32f, 0.26f, 0.18f }, 0, 0, { 0, 0, 0 }, 0, 0, 0, { 0, 0, 0 }, { 0, 0, 0 }, { 1, 1, 1 }, { 0, 0, 0 }, { 0, 0, 0 }, 0, 0, { 1, 1, 1 } };
    int clear[3] = { 0, 0, 0 }, i, n;

    if (strncmp(line, "air ", 4) == 0) {
        /* what an arena's liquids show of its sky, at the horizon and above, and the light under water: after its look */
        n = sscanf(line + 4, "%d %f,%f,%f %f,%f,%f %f", &l.bank, &l.level[0], &l.level[1], &l.level[2], &l.high[0], &l.high[1], &l.high[2], &l.play);
        for (i = 0; n >= 7 && i < NumArenas; i++) {
            if (Arenas[i].bank == l.bank) {
                memcpy(Arenas[i].level, l.level, sizeof(l.level));
                memcpy(Arenas[i].high, l.high, sizeof(l.high));
                Arenas[i].play = l.play;
            }
        }
        return 1;
    }
    if (strncmp(line, "like ", 5) == 0) {
        char which[32];
        int from, to, as, first;
        unsigned parts = ~0u;

        if (sscanf(line + 5, "%d %31s %d %d %x", &from, which, &to, &as, &parts) >= 4 && NumLikes < (int)SDL_arraysize(Likes)) {
            first = atoi(which);
            Likes[NumLikes].bank = from;
            Likes[NumLikes].first = first;
            Likes[NumLikes].last = strchr(which, '-') != NULL ? atoi(strchr(which, '-') + 1) : first;
            Likes[NumLikes].to = to;
            Likes[NumLikes].parts = parts;
            Likes[NumLikes++].as = as;
        }
        return 1;
    }
    if (strncmp(line, "turns ", 6) == 0) {
        /* an arena whose camera turns about in it: after its look */
        for (i = 0; i < NumArenas; i++) {
            Arenas[i].turns |= Arenas[i].bank == atoi(line + 6);
        }
        return 1;
    }
    if (strncmp(line, "look ", 5) != 0) {
        return 0;
    }
    n = sscanf(line + 5, "%d %f %f %f,%f,%f %f %f %f %f,%f,%f %d,%d,%d %f,%f,%f %f,%f,%f", &l.bank, &l.sun_up, &l.sun_round, &l.sun[0],
               &l.sun[1], &l.sun[2], &l.haze_from, &l.haze_to, &l.haze_much, &l.haze[0], &l.haze[1], &l.haze[2], &clear[0], &clear[1],
               &clear[2], &l.figure[0], &l.figure[1], &l.figure[2], &l.piece[0], &l.piece[1], &l.piece[2]);
    if (n < 18 || l.bank <= 0 || l.bank >= (int)SDL_arraysize(WantBank)) {
        remaster_note("remaster: a look's line isn't as expected: %s", line);
        return 1;
    }
    if (n < 21) {
        l.piece[0] = l.piece[1] = l.piece[2] = 1;
    }
    for (i = 0; i < 3; i++) {
        l.clear[i] = (uint8_t)SDL_clamp(clear[i], 0, 255);
        l.level[i] = l.haze_much > 0 ? l.haze[i] : (float)l.clear[i] / 255;
        l.high[i] = (float)l.clear[i] / 255;
    }
    for (i = 0; i < NumArenas && Arenas[i].bank != l.bank; i++) {
    }
    if (i < MAX_ARENAS) {
        Arenas[i] = l;
        NumArenas += i == NumArenas;
    }
    return 1;
}

/* The built-in ones, after the player's, which come first, are props.c's (RemasterBuiltIn): apart from this file, so that a changed line
   makes its own model again and not every one that's kept (prepared.c). */

/* Turned about its upright, as a prop's line asks: its points and normals, and its extent after */
static void turn_mesh(RemasterMesh *m, float degrees) {
    float c = cosf(degrees * 3.14159265f / 180), sn = sinf(degrees * 3.14159265f / 180);
    int v;

    for (v = 0; v < m->nvert; v++) {
        float *q = &m->pos[v * 3], *n = &m->normal[v * 3], x = q[0], nx = n[0];

        q[0] = x * c + q[2] * sn;
        q[2] = -x * sn + q[2] * c;
        n[0] = nx * c + n[2] * sn;
        n[2] = -nx * sn + n[2] * c;
    }
    bounds(m);
}

/* A triangle's corner as it's cut */
typedef struct {
    float pos[3], normal[3], uv[2], rgba[4];
} Corner;

/* The part of a polygon on one side of a line of the plan (axis 0 is x, 2 is z; keep the side from `at` up, or down): its corners
   in and out, the new ones made where its edges cross */
static int cut(const Corner *in, int n, Corner *out, int axis, float at, int up) {
    int i, k, count = 0;

    for (i = 0; i < n; i++) {
        const Corner *a = &in[i], *b = &in[(i + 1) % n];
        float da = up ? a->pos[axis] - at : at - a->pos[axis], db = up ? b->pos[axis] - at : at - b->pos[axis];

        if (da >= 0) {
            out[count++] = *a;
        }
        if ((da >= 0) != (db >= 0)) {
            float t = da / (da - db);
            Corner *c = &out[count++];

            for (k = 0; k < 3; k++) {
                c->pos[k] = a->pos[k] + (b->pos[k] - a->pos[k]) * t;
                c->normal[k] = a->normal[k] + (b->normal[k] - a->normal[k]) * t;
            }
            for (k = 0; k < 2; k++) {
                c->uv[k] = a->uv[k] + (b->uv[k] - a->uv[k]) * t;
            }
            for (k = 0; k < 4; k++) {
                c->rgba[k] = a->rgba[k] + (b->rgba[k] - a->rgba[k]) * t;
            }
        }
    }
    return count;
}

/* Only a rectangle of its plan kept, x from r[0] to r[1] and z from r[2] to r[3] in its own units: a piece of another game's
   ground, a level's of which is one model far wider than an arena. The faces across its edge are cut there, so the piece's edges
   are straight. The piece is a model of its own, to, with only the pictures its faces use; 0 if nothing is in the rectangle, or
   there's no memory */
static int crop_mesh(const RemasterMesh *m, RemasterMesh *to, const float r[4]) {
    RemasterMesh out;
    int kept[64]; /* the whole model's picture that each of the piece's parts has */
    int p, t, k, j, room_v = 0, room_t = 0, ok = 1;

    memset(&out, 0, sizeof(out));
    for (p = 0; ok && p < m->nparts; p++) {
        int first = out.ntri;

        for (t = m->parts[p].first; ok && t < m->parts[p].first + m->parts[p].count; t++) {
            Corner a[10], b[10];
            int n = 3;

            for (j = 0; j < 3; j++) {
                uint32_t v = m->tri[t * 3 + j];

                memcpy(a[j].pos, &m->pos[v * 3], sizeof(float) * 3);
                memcpy(a[j].normal, &m->normal[v * 3], sizeof(float) * 3);
                memcpy(a[j].uv, &m->uv[v * 2], sizeof(float) * 2);
                for (k = 0; k < 4; k++) {
                    a[j].rgba[k] = (float)((m->rgba[v] >> (k * 8)) & 0xFF);
                }
            }
            n = cut(a, n, b, 0, r[0], 1);
            n = cut(b, n, a, 0, r[1], 0);
            n = cut(a, n, b, 2, r[2], 1);
            n = cut(b, n, a, 2, r[3], 0);
            if (n < 3) {
                continue;
            }
            if (out.nvert + n > room_v || out.ntri + n - 2 > room_t) {
                room_v = (out.nvert + n) * 2 + 1024;
                room_t = (out.ntri + n) * 2 + 1024;
                ok = remaster_mesh_reserve(&out, room_v, room_t);
            }
            for (j = 0; ok && j < n; j++) {
                int v = out.nvert + j;

                memcpy(&out.pos[v * 3], a[j].pos, sizeof(float) * 3);
                memcpy(&out.normal[v * 3], a[j].normal, sizeof(float) * 3);
                memcpy(&out.uv[v * 2], a[j].uv, sizeof(float) * 2);
                out.rgba[v] = 0;
                for (k = 0; k < 4; k++) {
                    out.rgba[v] |= (uint32_t)(a[j].rgba[k] + 0.5f) << (k * 8);
                }
            }
            for (j = 1; ok && j + 1 < n; j++) {
                uint32_t *i = &out.tri[out.ntri++ * 3];

                i[0] = (uint32_t)out.nvert;
                i[1] = (uint32_t)(out.nvert + j);
                i[2] = (uint32_t)(out.nvert + j + 1);
            }
            out.nvert += ok ? n : 0;
        }
        if (ok && out.ntri > first) {
            int image = m->parts[p].image, mine = -1;

            /* the part's picture, the piece's own copy of it: the same one for the parts that share it */
            for (j = 0; image >= 0 && j < out.nparts && j < (int)SDL_arraysize(kept); j++) {
                if (kept[j] == image) {
                    mine = out.parts[j].image;
                }
            }
            if (image >= 0 && mine < 0) {
                mine = remaster_mesh_add_image(&out, m->images[image].rgba, m->images[image].w, m->images[image].h);
                /* and of what its surface is like */
                if (mine >= 0 && m->images[image].surface != NULL) {
                    const RemasterImage *from = &m->images[image];
                    size_t n = sizeof(uint32_t) * (size_t)from->sw * (size_t)from->sh;
                    uint32_t *s = malloc(n);

                    if (s != NULL) {
                        memcpy(s, from->surface, n);
                        out.images[mine].surface = s;
                        out.images[mine].sw = from->sw;
                        out.images[mine].sh = from->sh;
                    }
                }
            }
            if (out.nparts < (int)SDL_arraysize(kept)) {
                kept[out.nparts] = image;
            }
            ok = remaster_mesh_add_part(&out, first, out.ntri - first, mine);
        }
    }
    if (!ok || out.ntri == 0) {
        remaster_mesh_free(&out);
        return 0;
    }
    bounds(&out);
    *to = out;
    return 1;
}

/* "fringe=N": a piece cut from another game's grass made a strip with one long edge ragged, for where grass meets bare ground.
   Nitro-Fueled joins the two with a strip of the grass's picture laid over the join and cut by the blades' height (its Grass_Edge
   material, a decal that this layer can't fade in); here the cut is in a picture made of the piece's own: whole along the side
   where x is least, then blades in tufts, each leaning its own way, out to the side where x is most (n less than 0: the other
   way about, so a strip needn't be turned and keeps the normals of the grass beside it, to be lit as that is). The strip is the
   piece's rectangle, flat, with the picture n times along its z, every other one the other way round so no two tufts side by
   side are the same. 0 if there's no picture or no memory, and the piece is left as it was */
static float fringe_rand(uint32_t *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return (float)((*seed >> 8) & 0xFFFF) / 65536.0f;
}

float remaster_noise(float x, float z);

/* "wander=A": the strip's ragged edge wanders, as a border of grass and earth does, and isn't ruled along the piece: it's
   out at the strip's far side at one place and that much of the strip short of it at another (0: straight). Its whole side
   stays where it was, along the grass, and the picture moves out and back across the strip with the edge, at one size: the
   picture is twice as tall for it, with as much whole grass again behind its blades, and is the strip's whole width.
   "bend=B": the strip isn't flat but lies on a bank and the flat at its foot: from its whole side at the box's top down to
   the box's floor at B of its width, and flat from there (rise: the box's height over its width, for how long the bank is).
   So grass comes down a bowl's side and out over its floor, here a little and there a lot.
   where: any number, for one strip's wander not to be another's. */
static int fringe_mesh(RemasterMesh *m, int n, float wander, float where, float bend, float rise) {
    /* (the blades are worked out 256 across, U, and the picture made twice as fine along the strip, where it's stretched
       furthest, with each texel's share of a blade for its alpha, FINE points each way: an edge that isn't in steps) */
    enum { U = 256, W = 512, FINE = 3, CLUMPS = 10, EACH = 7, LOOSE = 16, BLADES = CLUMPS * EACH + LOOSE, SUB = 6, MOST = 32 };
    const int tall = wander > 0 || bend > 0, H = tall ? 256 : 128, cols = bend > 0 ? 3 : 2;
    /* along the strip's surface, of its width: its bank, and all of it */
    const float bank = bend > 0 ? sqrtf(bend * bend + rise * rise) : 0, all = bank + 1 - bend;
    float off[MOST * SUB + 1], thick, lean[3];
    int parts = tall ? SUB : 1, quads, j;
    struct {
        float c, half, len, lean, tint;
    } blade[BLADES];
    const RemasterImage *src = m->nimages > 0 ? &m->images[0] : NULL;
    RemasterMesh out;
    uint32_t *px, seed = 0x4A554E47u, mean[3] = { 0, 0, 0 };
    float base[U], x0 = m->min[0], x1 = m->max[0], z0 = m->min[2], z1 = m->max[2], up[3] = { 0, 0, 0 }, l;
    int i, k, x, row, image, nb = 0, other = n < 0;

    n = n < 0 ? -n : n;
    if (src == NULL || src->rgba == NULL || m->nvert == 0 || n < 1 || n > MOST || wander < 0 || wander > 0.9f || bend < 0 || bend > 1) {
        return 0;
    }
    quads = n * parts;
    px = malloc(sizeof(uint32_t) * W * (size_t)H);
    if (px == NULL) {
        return 0;
    }
    /* the way the grass faces, all in all: the strip's own, so the sun's on it as on the grass beside it */
    for (i = 0; i < m->nvert; i++) {
        for (k = 0; k < 3; k++) {
            up[k] += m->normal[i * 3 + k];
        }
    }
    l = sqrtf(up[0] * up[0] + up[1] * up[1] + up[2] * up[2]);
    for (k = 0; k < 3; k++) {
        up[k] = l > 0 ? up[k] / l : k == 1;
    }
    for (i = 0; i < src->w * src->h; i++) {
        for (k = 0; k < 3; k++) {
            mean[k] += (src->rgba[i] >> (k * 8)) & 0xFF;
        }
    }
    for (k = 0; k < 3; k++) {
        mean[k] /= (uint32_t)(src->w * src->h);
    }
    /* how far the grass is whole, at each texel along: a slow wander and a little roughness */
    for (x = 0; x < U; x++) {
        float a = (float)x * (6.2831853f / U);

        base[x] = 0.24f + 0.07f * sinf(a + 1.3f) + 0.04f * sinf(a * 3 + 4.1f) + 0.03f * (fringe_rand(&seed) - 0.5f);
    }
    /* the tufts: each a fan of blades, the middle ones the longest, and a few blades on their own between them */
    for (i = 0; i < CLUMPS; i++) {
        float at = ((float)i + 0.2f + 0.6f * fringe_rand(&seed)) * U / CLUMPS, tall = 0.45f + 0.55f * fringe_rand(&seed);

        for (k = 0; k < EACH; k++, nb++) {
            float off = ((float)k - (EACH - 1) * 0.5f) / ((EACH - 1) * 0.5f);

            blade[nb].c = at + off * (8 + 5 * fringe_rand(&seed)) + (fringe_rand(&seed) - 0.5f) * 4;
            blade[nb].len = 0.74f * tall * (1 - 0.55f * off * off) * (0.75f + 0.25f * fringe_rand(&seed));
            blade[nb].half = 3.0f + 3.6f * fringe_rand(&seed);
            blade[nb].lean = off * 0.9f + (fringe_rand(&seed) - 0.5f) * 0.8f;
            blade[nb].tint = 0.88f + 0.24f * fringe_rand(&seed);
        }
    }
    for (i = 0; i < LOOSE; i++, nb++) {
        blade[nb].c = fringe_rand(&seed) * U;
        blade[nb].len = 0.1f + 0.16f * fringe_rand(&seed);
        blade[nb].half = 2.2f + 2 * fringe_rand(&seed);
        blade[nb].lean = (fringe_rand(&seed) - 0.5f) * 1.6f;
        blade[nb].tint = 0.88f + 0.24f * fringe_rand(&seed);
    }
    for (row = 0; row < H; row++) {
        for (x = 0; x < W; x++) {
            uint32_t from = src->rgba[(size_t)(row * src->h / H) * (size_t)src->w + (size_t)(x * src->w / W)], c[3];
            float tint = 0;
            int in = 0, sx, sy;

            for (sy = 0; sy < FINE; sy++) {
                /* (a wandering strip's picture: its first half all whole, the picture as it was in its second) */
                float v = ((float)row + ((float)sy + 0.5f) / FINE) / (float)H;

                v = tall ? v * 2 - 1 : v;
                for (sx = 0; sx < FINE; sx++) {
                    float at = ((float)x + ((float)sx + 0.5f) / FINE) * U / W, best = -1, shade = 1;

                    if (v < base[(int)at & (U - 1)]) {
                        in++;
                        tint += 1;
                        continue;
                    }
                    for (i = 0; i < nb; i++) {
                        float foot = base[(int)blade[i].c & (U - 1)] - 0.05f, rel = (v - foot) / blade[i].len, d;

                        if (rel < 0 || rel >= 1 || blade[i].len < best) {
                            continue;
                        }
                        d = at - (blade[i].c + blade[i].lean * rel * rel * blade[i].len * (128 * 0.6f));
                        d -= U * (float)(int)(d / U + (d < 0 ? -0.5f : 0.5f)); /* the picture's two ends meet */
                        d = d < 0 ? -d : d;
                        if (d < blade[i].half * (1 - rel) * (1.6f - 0.6f * (1 - rel))) {
                            best = blade[i].len;
                            shade = blade[i].tint * (0.9f + 0.3f * rel);
                        }
                    }
                    if (best >= 0) {
                        in++;
                        tint += shade;
                    }
                }
            }
            tint = in ? tint / (float)in : 1;
            for (k = 0; k < 3; k++) {
                /* the grass's own picture, half way to its mean colour: the strip lies against grass drawn far coarser */
                float t = ((float)((from >> (k * 8)) & 0xFF) + (float)mean[k]) * 0.5f * tint;

                c[k] = in ? (uint32_t)(t > 255 ? 255 : t) : mean[k];
            }
            px[row * W + x] = c[0] | c[1] << 8 | c[2] << 16 | (uint32_t)(in * 255 / (FINE * FINE)) << 24;
        }
    }
    memset(&out, 0, sizeof(out));
    out.max_side = W;
    image = remaster_mesh_reserve(&out, (quads + 1) * cols, quads * (cols - 1) * 2) ? remaster_mesh_add_image(&out, px, W, H) : -1;
    free(px);
    if (image < 0) {
        remaster_mesh_free(&out);
        return 0;
    }
    /* how far out the edge is at each joint along the strip, of its wander: slow turns and a little quicker ones together, from
       none at one place to all of it at another, so the strip's as wide as the piece was */
    {
        float lo = 1e9f, hi = -1e9f;

        for (i = 0; i <= quads; i++) {
            off[i] = 0.75f * remaster_noise((float)i * 0.2f + where, where * 0.37f + 2.7f) +
                     0.25f * remaster_noise((float)i * 0.55f + 9.4f, where + 5.3f);
            lo = off[i] < lo ? off[i] : lo;
            hi = off[i] > hi ? off[i] : hi;
        }
        for (i = 0; i <= quads; i++) {
            off[i] = hi > lo ? (off[i] - lo) / (hi - lo) : 1;
        }
    }
    /* as thick as the piece was, from one long edge to the other: a piece is fitted to its box each way, and one with no
       thickness at all has no way up left once it's fitted (light_point) */
    thick = m->max[1] - m->min[1];
    thick = thick > (x1 - x0) * 1e-3f ? thick : (x1 - x0) * 0.05f;
    /* the way a bank faces, in the piece's own units (they're fitted to the box, and the normal with them): as one half as
       steep does, which is about how the grass above a bowl's rim lies, so the sun's on the strip as on the grass it comes from */
    lean[0] = (other ? -thick : thick) * 0.5f;
    lean[1] = (x1 - x0) * bend;
    lean[2] = 0;
    l = sqrtf(lean[0] * lean[0] + lean[1] * lean[1]);
    lean[0] = l > 0 ? lean[0] / l : 0;
    lean[1] = l > 0 ? lean[1] / l : 1;
    for (i = 0; i <= quads; i++) {
        int pic = i / parts;
        float along = (float)(i % parts) / (float)parts; /* of its picture: every other one the other way round */
        float reach = all * (1 - wander * (1 - off[i]));  /* the edge, along the surface from the whole side */

        for (k = 0; k < cols; k++) {
            int v = i * cols + k;
            /* (a bent strip's middle line: at the bank's foot, or at the edge where that's still on the bank) */
            float at = k == 0 ? 0 : k == cols - 1 || reach < bank ? reach : bank, g, h, c;

            if (bend > 0) {
                g = at < bank ? bend * at / bank : bend + at - bank;
                h = at < bank ? 1 - at / bank : 0;
                if (at >= bank) {
                    out.normal[v * 3] = k == 1 && reach > bank ? lean[0] * 0.5f : 0;
                    out.normal[v * 3 + 1] = 1;
                    out.normal[v * 3 + 2] = 0;
                } else {
                    memcpy(&out.normal[v * 3], lean, sizeof(lean));
                }
                c = other ? 1 - g : g;
            } else {
                g = at;
                c = other ? 1 - g : g;
                h = c;
                memcpy(&out.normal[v * 3], up, sizeof(float) * 3);
            }
            out.pos[v * 3] = x0 + (x1 - x0) * c;
            out.pos[v * 3 + 1] = m->min[1] + thick * h;
            out.pos[v * 3 + 2] = z0 + (z1 - z0) * (float)i / (float)quads;
            out.uv[v * 2] = (pic & 1) ? 1 - along : along;
            out.uv[v * 2 + 1] = tall ? 1 - (reach - at) / all : (float)k;
            out.rgba[v] = m->rgba[0];
        }
        for (j = 0; i < quads && j < cols - 1; j++) {
            uint32_t *t = &out.tri[(i * (cols - 1) + j) * 6], a = (uint32_t)(i * cols + j);

            t[0] = a;
            t[1] = a + 1;
            t[2] = a + (uint32_t)cols + 1;
            t[3] = a;
            t[4] = a + (uint32_t)cols + 1;
            t[5] = a + (uint32_t)cols;
        }
    }
    out.nvert = (quads + 1) * cols;
    out.ntri = quads * (cols - 1) * 2;
    if (!remaster_mesh_add_part(&out, 0, out.ntri, image)) {
        remaster_mesh_free(&out);
        return 0;
    }
    bounds(&out);
    remaster_mesh_free(m);
    *m = out;
    return 1;
}

/* A fringe's box: how high it is for how wide across the strip (which is along the box's z if the strip's turned a quarter) */
static float fringe_rise(const RemasterFit *f) {
    int turned = (int)(f->turn < 0 ? -f->turn : f->turn) % 180 == 90;
    float across = turned ? f->box[5] - f->box[4] : f->box[1] - f->box[0];

    return across > 0 ? (f->box[3] - f->box[2]) / across : 0;
}

/* "ground=N": the line's file is a picture, not a model (a ground's: dirt, sand; Nitro-Fueled's levels lay theirs over a track's
   own shape, which is no use here), and the piece is a floor of it with a rim, made here: flat over the line's box but for "rim=W"
   at its left, right and far sides, where it rises to the box's top, so the floor and its rim are one sheet with no join. The
   picture lies N times across the flat part and as often along as fits, at one size both ways, with its relief (its normal
   map, the file's name with NormalMap for ColorMap and _N for _C). A picture that's a ground's own is grey, for its level to
   colour: "tint=R,G,B" is that colour (255 as it is), and the sheet's points vary it, patch by patch, darker and damper
   towards the rim and up it, so no two parts of the floor are alike though the picture's the same.
   The sheet's in the box's own units, x across and its far side at the least z (a model's front is towards the eye). */
static float ground_hash(int x, int z) {
    uint32_t h = (uint32_t)x * 0x9E3779B1u ^ (uint32_t)z * 0x85EBCA77u;

    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    return (float)(h & 0xFFFF) / 65535.0f;
}

static struct {
    char archive[64], file[192];
    uint32_t *rgba, *normal;
    int w, h, nw, nh;
} Sheets[4];
static int NumSheets;

static void sheets_free(void) {
    int i;

    for (i = 0; i < (int)SDL_arraysize(Sheets); i++) {
        free(Sheets[i].rgba);
        free(Sheets[i].normal);
    }
    memset(Sheets, 0, sizeof(Sheets));
}

/* A sheet's picture, with its relief, as m's only one, and room for that many points and triangles: its number, or -1 and m freed */
static int sheet_picture(RemasterMesh *m, const char *archive, const char *file, int nvert, int ntri) {
    /* the last few read are kept, till a group of lines is done (sheets_free): a hero's hammer is ten bars of one metal */
    const int slot = NumSheets % (int)SDL_arraysize(Sheets);
    char other[192];
    uint32_t *rgba, *normal = NULL;
    const char *at;
    int w = 0, h = 0, nw = 0, nh = 0, i, image;

    for (i = 0; i < (int)SDL_arraysize(Sheets); i++) {
        if (Sheets[i].rgba != NULL && SDL_strcasecmp(Sheets[i].file, file) == 0 && SDL_strcasecmp(Sheets[i].archive, archive) == 0) {
            m->max_side = 256;
            image = remaster_mesh_reserve(m, nvert, ntri) ? remaster_mesh_add_image(m, Sheets[i].rgba, Sheets[i].w, Sheets[i].h) : -1;
            if (image < 0) {
                remaster_mesh_free(m);
                return -1;
            }
            remaster_mesh_image_surface(m, image, Sheets[i].normal, Sheets[i].nw, Sheets[i].nh, NULL, 0, 0);
            return image;
        }
    }
    rgba = nitro_read_picture(archive, file, nitro_folder(), &w, &h, 0);
    if (rgba == NULL) {
        return -1;
    }
    /* its relief, by its name */
    SDL_strlcpy(other, file, sizeof(other));
    at = strstr(file, "_C`");
    if (SDL_strncasecmp(file, "ColorMap,", 9) == 0 && at != NULL) {
        SDL_snprintf(other, sizeof(other), "NormalMap,%.*s_N`%s", (int)(at - file - 9), file + 9, at + 3);
        normal = nitro_read_picture(archive, other, nitro_folder(), &nw, &nh, 1);
    }
    for (i = 0; i < w * h; i++) {
        rgba[i] |= 0xFF000000u; /* (its alpha is how high it stands, for that game to mix it with another) */
    }
    m->max_side = 256;
    image = remaster_mesh_reserve(m, nvert, ntri) ? remaster_mesh_add_image(m, rgba, w, h) : -1;
    if (image < 0) {
        free(rgba);
        free(normal);
        remaster_mesh_free(m);
        return -1;
    }
    remaster_mesh_image_surface(m, image, normal, nw, nh, NULL, 0, 0);
    free(Sheets[slot].rgba);
    free(Sheets[slot].normal);
    SDL_strlcpy(Sheets[slot].archive, archive, sizeof(Sheets[slot].archive));
    SDL_strlcpy(Sheets[slot].file, file, sizeof(Sheets[slot].file));
    Sheets[slot].rgba = rgba, Sheets[slot].w = w, Sheets[slot].h = h;
    Sheets[slot].normal = normal, Sheets[slot].nw = nw, Sheets[slot].nh = nh;
    NumSheets++;
    return image;
}

/* The line "along=" gives, in the new models' axes (their front +z is the game's -z): its two ends, its way and two across it, the
   three as a right-handed set. How long it is */
static float along_axes(const float a[7], float from[3], float way[3], float one[3], float two[3]) {
    float to[3] = { a[3], a[4], -a[5] }, l, d;
    int k;

    from[0] = a[0], from[1] = a[1], from[2] = -a[2];
    for (k = 0; k < 3; k++) {
        way[k] = to[k] - from[k];
    }
    l = sqrtf(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]);
    if (l < 1e-3f) {
        return 0;
    }
    for (k = 0; k < 3; k++) {
        way[k] /= l;
    }
    /* its front stays as near the model's as it can, or its top where it points there */
    one[0] = 0, one[1] = fabsf(way[2]) > 0.8f, one[2] = fabsf(way[2]) <= 0.8f;
    d = one[0] * way[0] + one[1] * way[1] + one[2] * way[2];
    for (k = 0; k < 3; k++) {
        one[k] -= way[k] * d;
    }
    d = sqrtf(one[0] * one[0] + one[1] * one[1] + one[2] * one[2]);
    for (k = 0; k < 3; k++) {
        one[k] /= d;
    }
    two[0] = way[1] * one[2] - way[2] * one[1];
    two[1] = way[2] * one[0] - way[0] * one[2];
    two[2] = way[0] * one[1] - way[1] * one[0];
    return l;
}

/* "tube=" */
static int tube_mesh(RemasterMesh *m, const char *archive, const char *file, const RemasterFit *fit) {
    enum { SIDES = 16, CAP = 5, EACH = 8, MOST = 160 };
    static const float COPY = 110; /* the game's units to a copy of the picture */
    float from[3], way[3], one[3], two[3], at[MOST], out[MOST];
    float len = fit->arcs ? fit->arc[3] * fabsf(fit->arc[5] - fit->arc[4]) * 3.14159265f / 180 : along_axes(fit->along, from, way, one, two);
    int ribs = (int)fit->tube[2], body = ribs > 0 ? ribs * EACH : fit->arcs ? 48 : 1, rings = 0, i, j, k, image, round;
    float widest = fit->tube[0] > fit->tube[1] ? fit->tube[0] : fit->tube[1];

    memset(m, 0, sizeof(*m));
    if (len <= 0 || widest <= 0 || body + 1 + CAP * 2 > MOST) {
        return 0;
    }
    /* its outline: an end rounded off, the body with its ribs, the other end */
    for (i = 0; i < CAP; i++) {
        float a = (float)i / CAP * 1.5707963f, r = fit->tube[0], c = r * 0.4f < len * 0.2f ? r * 0.4f : len * 0.2f;

        at[rings] = c * (1 - cosf(a));
        out[rings++] = r * sinf(a);
    }
    for (i = 0; i <= body; i++) {
        float t = (float)i / (float)body, c0 = fit->tube[0] * 0.4f, c1 = fit->tube[1] * 0.4f;

        c0 = c0 < len * 0.2f ? c0 : len * 0.2f;
        c1 = c1 < len * 0.2f ? c1 : len * 0.2f;
        at[rings] = c0 + (len - c0 - c1) * t;
        out[rings++] = fit->tube[0] + (fit->tube[1] - fit->tube[0]) * t - (ribs > 0 ? fit->tube[3] * (0.5f + 0.5f * cosf(t * (float)ribs * 6.2831853f)) : 0);
    }
    for (i = CAP - 1; i >= 0; i--) {
        float a = (float)i / CAP * 1.5707963f, r = fit->tube[1], c = r * 0.4f < len * 0.2f ? r * 0.4f : len * 0.2f;

        at[rings] = len - c * (1 - cosf(a));
        out[rings++] = r * sinf(a);
    }
    image = sheet_picture(m, archive, file, rings * (SIDES + 1), (rings - 1) * SIDES * 2);
    if (image < 0) {
        return 0;
    }
    round = (int)(widest * 6.2831853f / COPY + 0.5f);
    round = round < 1 ? 1 : round;
    for (i = 0; i < rings; i++) {
        int a = i > 0 ? i - 1 : 0, b = i < rings - 1 ? i + 1 : i;
        float da = at[b] - at[a], dr = out[b] - out[a], l = sqrtf(da * da + dr * dr);

        l = l > 1e-6f ? l : 1;
        if (fit->arcs) {
            /* (this ring's own place and way round the bend) */
            const float *c = fit->arc;
            float t = (c[4] + (c[5] - c[4]) * at[i] / len) * 3.14159265f / 180, s = c[5] >= c[4] ? 1 : -1;
            float lift = sinf(c[6] * 3.14159265f / 180), flat = cosf(c[6] * 3.14159265f / 180);

            way[0] = cosf(t) * s, way[1] = -sinf(t) * s * lift, way[2] = -sinf(t) * s * flat;
            one[0] = 0, one[1] = flat, one[2] = -lift;
            two[0] = way[1] * one[2] - way[2] * one[1], two[1] = way[2] * one[0] - way[0] * one[2], two[2] = way[0] * one[1] - way[1] * one[0];
            from[0] = c[0] + sinf(t) * c[3] - way[0] * at[i], from[1] = c[1] + cosf(t) * c[3] * lift - way[1] * at[i];
            from[2] = -c[2] + cosf(t) * c[3] * flat - way[2] * at[i];
        }
        for (j = 0; j <= SIDES; j++) {
            float t = (float)j / SIDES * 6.2831853f, c = cosf(t), sn = sinf(t);
            int v = i * (SIDES + 1) + j;

            for (k = 0; k < 3; k++) {
                float o = one[k] * c + two[k] * sn;

                m->pos[v * 3 + k] = from[k] + way[k] * at[i] + o * out[i];
                m->normal[v * 3 + k] = i == 0 ? -way[k] : i == rings - 1 ? way[k] : (o * da - way[k] * dr) / l;
            }
            m->uv[v * 2] = (float)j / SIDES * (float)round;
            m->uv[v * 2 + 1] = at[i] / COPY;
            m->rgba[v] = 0xFFFFFFFFu;
        }
    }
    for (i = 0; i < rings - 1; i++) {
        for (j = 0; j < SIDES; j++) {
            uint32_t *t = &m->tri[(i * SIDES + j) * 6], a = (uint32_t)(i * (SIDES + 1) + j), b = a + SIDES + 1;

            t[0] = a, t[1] = a + 1, t[2] = b + 1;
            t[3] = a, t[4] = b + 1, t[5] = b;
        }
    }
    m->nvert = rings * (SIDES + 1);
    m->ntri = (rings - 1) * SIDES * 2;
    if (!remaster_mesh_add_part(m, 0, m->ntri, image)) {
        remaster_mesh_free(m);
        return 0;
    }
    bounds(m);
    return 1;
}

/* A piece stood along its line ("along="), its foot at the first end */
static void along_mesh(RemasterMesh *m, const float a[7]) {
    float from[3], way[3], one[3], two[3], len = along_axes(a, from, way, one, two), up, out, wide;
    float mx = (m->min[0] + m->max[0]) / 2, mz = (m->min[2] + m->max[2]) / 2;
    int v, k;

    bounds(m);
    mx = (m->min[0] + m->max[0]) / 2, mz = (m->min[2] + m->max[2]) / 2;
    up = len / fmaxf(m->max[1] - m->min[1], 1e-6f);
    wide = fmaxf(m->max[0] - m->min[0], m->max[2] - m->min[2]);
    out = a[6] > 0 ? a[6] * 2 / fmaxf(wide, 1e-6f) : up;
    for (v = 0; v < m->nvert && len > 0; v++) {
        float *q = &m->pos[v * 3], *n = &m->normal[v * 3], p[3], w[3], l = 0;

        for (k = 0; k < 3; k++) {
            p[k] = from[k] + two[k] * (q[0] - mx) * out + way[k] * (q[1] - m->min[1]) * up + one[k] * (q[2] - mz) * out;
            w[k] = two[k] * n[0] / out + way[k] * n[1] / up + one[k] * n[2] / out;
            l += w[k] * w[k];
        }
        l = sqrtf(l);
        for (k = 0; k < 3; k++) {
            q[k] = p[k];
            n[k] = l > 0 ? w[k] / l : n[k];
        }
    }
    bounds(m);
}

/* Between 0 and 1, changing slowly: a lattice's numbers, eased between */
float remaster_noise(float x, float z) {
    int xi = (int)floorf(x), zi = (int)floorf(z);
    float fx = x - (float)xi, fz = z - (float)zi, a, b;

    fx = fx * fx * (3 - 2 * fx);
    fz = fz * fz * (3 - 2 * fz);
    a = ground_hash(xi, zi) + (ground_hash(xi + 1, zi) - ground_hash(xi, zi)) * fx;
    b = ground_hash(xi, zi + 1) + (ground_hash(xi + 1, zi + 1) - ground_hash(xi, zi + 1)) * fx;
    return a + (b - a) * fz;
}

static int ground_mesh(RemasterMesh *m, const char *archive, const char *file, float n, float rim, const float box[6], const float tint[3]) {
    enum { EACH = 2, MOST = 96 };
    static const float WANDER = 0.25f; /* how much of the rim's width its foot wanders */
    float xs[MOST], zs[MOST], us[MOST], vs[MOST];
    float wide = box[1] - box[0], deep = box[5] - box[4], tall = box[3] - box[2], tile, slope, step;
    int nx = 0, nz = 0, i, j, k, image;
    /* with no rim it's a plain sheet (a bank of grass): N needn't be whole, the last copy across is cut where the sheet ends;
       its edge is still turned up by the box's height, as a rim's top is, so the sheet has some thickness (a piece with none
       has no way up left once it's fitted), but nothing's worn or darker there */
    const int flat = rim <= 0;

    memset(m, 0, sizeof(*m));
    if (n <= 0 || rim < 0 || tall <= 0 || wide <= rim * 2 || deep <= rim || (!flat && n != (float)(int)n)) {
        return 0;
    }
    tile = (wide - rim * 2) / n;
    slope = sqrtf(rim * rim + tall * tall); /* how far it is up the rim */
    step = tile / EACH;
    if (slope >= tile / 2 || rim >= step * 1.5f) {
        return 0;
    }
    /* the lines across: the rim's top, its foot, then every part of a picture to the other foot, and that rim's top; along, from
       the far rim's top to its foot and on to the near edge. No face crosses from one copy of the picture to the next. */
    /* (the picture starts half a copy out from the rim's foot, so the rim and the foot's wander are within one copy) */
    xs[nx] = 0;
    us[nx++] = flat ? 0.5f : 0.5f - slope / tile;
    for (i = 0; nx < MOST - 2 && rim + step * (float)i < wide - rim - step * 0.01f; i++) {
        xs[nx] = rim + step * (float)i;
        us[nx++] = 0.5f + (float)i / EACH;
    }
    xs[nx] = wide - rim;
    us[nx++] = 0.5f + n;
    xs[nx] = wide;
    us[nx++] = flat ? 0.5f + n : 0.5f + n + slope / tile;
    zs[nz] = 0;
    vs[nz++] = flat ? 0.5f : 0.5f - slope / tile;
    for (i = 0; nz < MOST - 1; i++) {
        float z = rim + step * (float)i;

        zs[nz] = z < deep ? z : deep;
        /* (a line's share of a picture is its number's, exactly: worked out from its place it can fall a hair short of a
           whole one, and its faces would then take the copy before) */
        vs[nz] = z < deep ? 0.5f + (float)i / EACH : 0.5f + (deep - rim) / tile;
        nz++;
        if (z >= deep) {
            break;
        }
    }
    if (nx > MOST || xs[nx - 3] >= wide - rim || zs[nz - 1] < deep) {
        return 0;
    }
    image = sheet_picture(m, archive, file, nx * nz, (nx - 1) * (nz - 1) * 2);
    if (image < 0) {
        return 0;
    }
    for (j = 0; j < nz; j++) {
        for (i = 0; i < nx; i++) {
            int v = j * nx + i, left = i == 0, right = i == nx - 1, far = j == 0;
            float x = xs[i], z = zs[j], nrm[3] = { 0, 1, 0 }, l, in, patch, warm, wear, c[3];

            /* the rim's foot wanders, out from the floor only (what stands at the floor's edge stays on the flat): no ruled line */
            if (!left && !right && !far) {
                float out = WANDER * rim * remaster_noise((float)(i + j) * 0.83f + 1.7f, (float)(i - j) * 0.61f + 4.2f);

                if (i == 1) {
                    x -= out;
                } else if (i == nx - 2) {
                    x += out;
                }
                if (j == 1) {
                    z -= out;
                }
            }
            m->pos[v * 3] = x;
            m->pos[v * 3 + 1] = left || right || far ? tall : 0;
            m->pos[v * 3 + 2] = z;
            /* the rim leans in over the floor: its points' way up leans in with it (its foot's is the floor's, so it curves) */
            if (!flat && (left || right || far)) {
                nrm[0] = left ? tall : right ? -tall : 0;
                nrm[1] = rim;
                nrm[2] = far ? tall : 0;
            }
            l = sqrtf(nrm[0] * nrm[0] + nrm[1] * nrm[1] + nrm[2] * nrm[2]);
            for (k = 0; k < 3; k++) {
                m->normal[v * 3 + k] = nrm[k] / l;
            }
            m->uv[v * 2] = us[i] + (x - xs[i]) / tile;
            m->uv[v * 2 + 1] = vs[j] + (z - zs[j]) / tile;
            /* how far in from the rim's foot it is, at the nearest side that has one */
            in = x - rim;
            in = wide - rim - x < in ? wide - rim - x : in;
            in = z - rim < in ? z - rim : in;
            /* patches: some a little darker, some warmer; worn dark and damp by the rim, and up it under the grass */
            patch = remaster_noise(x / (tile * 1.7f) + 3.1f, z / (tile * 1.7f) + 7.3f) * 0.7f + remaster_noise(x / (tile * 0.6f), z / (tile * 0.6f)) * 0.3f;
            warm = remaster_noise(x / (tile * 2.3f) + 11.7f, z / (tile * 2.3f) + 5.9f);
            wear = flat ? 0 : in <= 0 ? 1 : in < tile * 0.75f ? 1 - in / (tile * 0.75f) : 0;
            wear *= wear;
            c[0] = tint[0] * (0.84f + 0.26f * patch) * (0.97f + 0.08f * warm) * (1 - 0.30f * wear);
            c[1] = tint[1] * (0.84f + 0.26f * patch) * (1.03f - 0.08f * warm) * (1 - 0.24f * wear);
            c[2] = tint[2] * (0.84f + 0.26f * patch) * (1.05f - 0.12f * warm) * (1 - 0.20f * wear);
            if (in < 0 && !flat) {
                c[0] *= 0.78f;
                c[1] *= 0.80f;
                c[2] *= 0.82f;
            }
            m->rgba[v] = 0xFF000000u;
            for (k = 0; k < 3; k++) {
                m->rgba[v] |= (uint32_t)(c[k] < 0 ? 0 : c[k] > 255 ? 255 : c[k]) << (k * 8);
            }
        }
    }
    for (j = 0; j < nz - 1; j++) {
        for (i = 0; i < nx - 1; i++) {
            uint32_t *t = &m->tri[(j * (nx - 1) + i) * 6], a = (uint32_t)(j * nx + i);

            /* (wound to face up: a solid picture's faces show from one side; at the far corners the fold runs from the corner in) */
            if (j == 0 && i == nx - 2) {
                t[0] = a;
                t[1] = a + (uint32_t)nx;
                t[2] = a + 1;
                t[3] = a + 1;
                t[4] = a + (uint32_t)nx;
                t[5] = a + (uint32_t)nx + 1;
            } else {
                t[0] = a;
                t[1] = a + (uint32_t)nx + 1;
                t[2] = a + 1;
                t[3] = a;
                t[4] = a + (uint32_t)nx;
                t[5] = a + (uint32_t)nx + 1;
            }
        }
    }
    m->nvert = nx * nz;
    m->ntri = (nx - 1) * (nz - 1) * 2;
    if (!remaster_mesh_add_part(m, 0, m->ntri, image)) {
        remaster_mesh_free(m);
        return 0;
    }
    bounds(m);
    return 1;
}

/* The whole models that pieces are cut from, kept while the list is read: a level's ground is read once for all its pieces */
#define MAX_WHOLE 8
static struct {
    char archive[64], file[192];
    RemasterMesh mesh;
    int read;
} Whole[MAX_WHOLE];
static int NumWhole;

static const RemasterMesh *whole_model(const char *archive, const char *file) {
    int i;

    for (i = 0; i < NumWhole; i++) {
        if (SDL_strcasecmp(Whole[i].archive, archive) == 0 && SDL_strcasecmp(Whole[i].file, file) == 0) {
            return Whole[i].read ? &Whole[i].mesh : NULL;
        }
    }
    if (NumWhole == MAX_WHOLE) {
        remaster_mesh_free(&Whole[0].mesh);
        memmove(&Whole[0], &Whole[1], sizeof(Whole[0]) * (MAX_WHOLE - 1));
        NumWhole--;
    }
    i = NumWhole++;
    SDL_strlcpy(Whole[i].archive, archive, sizeof(Whole[i].archive));
    SDL_strlcpy(Whole[i].file, file, sizeof(Whole[i].file));
    Whole[i].read = nitro_read_model(&Whole[i].mesh, archive, file, nitro_folder());
    if (!Whole[i].read) {
        remaster_mesh_free(&Whole[i].mesh);
    }
    return Whole[i].read ? &Whole[i].mesh : NULL;
}

static void whole_models_free(void) {
    int i;

    for (i = 0; i < NumWhole; i++) {
        if (Whole[i].read) {
            remaster_mesh_free(&Whole[i].mesh);
        }
    }
    NumWhole = 0;
}

/* A placed piece's model's extent once it's turned about its upright */
static void turned_extent(const RemasterMesh *m, RemasterFit *fit) {
    float c = cosf(fit->turn * 3.14159265f / 180), sn = sinf(fit->turn * 3.14159265f / 180);
    int v, k;

    for (v = 0; v < m->nvert; v++) {
        const float *q = &m->pos[v * 3];
        float at[3] = { q[0] * c + q[2] * sn, q[1], -q[0] * sn + q[2] * c };

        for (k = 0; k < 3; k++) {
            fit->min[k] = v == 0 || at[k] < fit->min[k] ? at[k] : fit->min[k];
            fit->max[k] = v == 0 || at[k] > fit->max[k] ? at[k] : fit->max[k];
        }
    }
}

void remaster_mesh_coat(const RemasterMesh *m, const float paint[3], uint32_t *to) {
    int p, t, k, c;

    memcpy(to, m->rgba, sizeof(*to) * (size_t)m->nvert);
    for (p = 0; p < m->nparts; p++) {
        const RemasterImage *im = m->parts[p].image >= 0 ? &m->images[m->parts[p].image] : NULL;

        if (im == NULL || im->rgba == NULL || im->w < 32) {
            continue; /* (a small one's a plain colour: a tyre, a light) */
        }
        for (t = m->parts[p].first * 3; t < (m->parts[p].first + m->parts[p].count) * 3; t++) {
            int v = (int)m->tri[t], x, y, lo = 255, hi = 0;
            float u = m->uv[v * 2] - floorf(m->uv[v * 2]), w = m->uv[v * 2 + 1] - floorf(m->uv[v * 2 + 1]), white;
            uint32_t q, was = m->rgba[v], now = was & 0xFF000000;

            x = (int)(u * (float)im->w), y = (int)(w * (float)im->h);
            q = im->rgba[(y < im->h ? y : im->h - 1) * im->w + (x < im->w ? x : im->w - 1)];
            for (c = 0; c < 3; c++) {
                k = (int)(q >> (c * 8) & 255);
                lo = k < lo ? k : lo;
                hi = k > hi ? k : hi;
            }
            white = hi < 60 ? 0 : 1 - (float)(hi - lo) / (float)hi * 4;
            white = white < 0 ? 0 : white;
            for (c = 0; c < 3; c++) {
                now |= (uint32_t)((float)(was >> (c * 8) & 255) * (1 + (paint[c] / 255 - 1) * white)) << (c * 8);
            }
            to[v] = now;
        }
    }
}

/* "coat=hero": its pictures in greys, as light as each other all together, for a paint to take evenly (rust, old paint). A small one's a
   plain colour (an eye, a light) and stays */
static void greyed(RemasterMesh *m) {
    int i, k;

    for (i = 0; i < m->nimages; i++) {
        RemasterImage *im = &m->images[i];
        double sum = 0;
        float by;

        if (im->rgba == NULL || im->w < 32) {
            continue;
        }
        for (k = 0; k < im->w * im->h; k++) {
            uint32_t q = im->rgba[k];

            sum += (q & 255) * 0.4 + (q >> 8 & 255) * 0.45 + (q >> 16 & 255) * 0.15;
        }
        by = (float)(165 / fmax(sum / (im->w * im->h), 20));
        for (k = 0; k < im->w * im->h; k++) {
            uint32_t q = im->rgba[k];
            float light = ((float)(q & 255) * 0.4f + (float)(q >> 8 & 255) * 0.45f + (float)(q >> 16 & 255) * 0.15f) * by;

            im->rgba[k] = (q & 0xFF000000u) | (uint32_t)fminf(light, 255) * 0x010101u;
        }
    }
}

/* "dye=": its pictures' browns and oranges in that colour, as light or dark as they were; what's yellow, red or grey stays. With a 1 after the
   colour the yellows too: a gold cup made silver */
static void dye(RemasterMesh *m, const float to[3], int yellows) {
    int i, k;

    for (i = 0; i < m->nimages; i++) {
        RemasterImage *im = &m->images[i];

        for (k = 0; im->rgba != NULL && k < im->w * im->h; k++) {
            uint32_t q = im->rgba[k];
            float r = (float)(q & 255), g = (float)(q >> 8 & 255), b = (float)(q >> 16 & 255), span = r - b, warm = span > 1 ? (g - b) / span : 0, wood, light;

            /* (red over green over blue: orange is about half way from red, 0, to yellow, 1) */
            wood = r >= g && g >= b && span > r * 0.25f ? 1 - fabsf(warm - 0.42f) / 0.3f : 0;
            wood = wood < 0 ? 0 : wood > 0.5f ? 1 : wood * 2;
            if (yellows && r >= b && g >= b && span > r * 0.15f) {
                wood = 1;
            }
            light = (r * 0.5f + g * 0.4f + b * 0.1f) / 120;
            r += (fminf(to[0] * light, 255) - r) * wood;
            g += (fminf(to[1] * light, 255) - g) * wood;
            b += (fminf(to[2] * light, 255) - b) * wood;
            im->rgba[k] = (q & 0xFF000000u) | (uint32_t)r | (uint32_t)g << 8 | (uint32_t)b << 16;
        }
    }
}

/* "cut=": the loose parts of the model (pieces that share no corner with the rest) that are wholly in one of those boxes left out;
   or with only, everything but them */
static void cut_out(RemasterMesh *m, const float (*box)[6], int boxes, int only) {
    int *of = malloc(sizeof(int) * (size_t)(m->nvert + 1)), p, t, k, v, n = 0;
    uint8_t *in = calloc((size_t)m->nvert + 1, 1); /* by its piece's first point: a bit for each box it's been out of */

    if (of == NULL || in == NULL) {
        free(of);
        free(in);
        return;
    }
    remaster_mesh_pieces(m, of);
    for (v = 0; v < m->nvert; v++) {
        const float *q = &m->pos[v * 3];

        for (k = 0; k < boxes; k++) {
            const float *b = box[k];

            if (!(q[0] >= b[0] && q[0] <= b[1] && q[1] >= b[2] && q[1] <= b[3] && q[2] >= b[4] && q[2] <= b[5])) {
                in[of[v]] |= (uint8_t)(1 << k);
            }
        }
    }
    for (p = 0; p < m->nparts; p++) {
        int first = n;

        for (t = m->parts[p].first; t < m->parts[p].first + m->parts[p].count; t++) {
            if ((in[of[m->tri[t * 3]]] == (1 << boxes) - 1) == !only) {
                memmove(&m->tri[n * 3], &m->tri[t * 3], sizeof(uint32_t) * 3);
                n++;
            }
        }
        m->parts[p].first = first;
        m->parts[p].count = n - first;
    }
    m->ntri = n;
    /* (what's gone is no part of its size) */
    for (v = 0; v < m->nvert && n > 0; v++) {
        if ((in[of[v]] != (1 << boxes) - 1) == !only) {
            memcpy(&m->pos[v * 3], &m->pos[m->tri[0] * 3], sizeof(float) * 3);
        }
    }
    free(of);
    free(in);
}

/* How many triangles a placed piece is worth: by how big it is on the screen, which its box says and how far away that is (the eye's about
   5,500 before an arena's middle, wherever its model has that; a piece nearer than 4,000 counts as there). In halves of the most a piece
   has, so that the many pieces of one model share a few copies of it. A barrel at the back had 3,600, and a far tower 10,000. */
static int detail_for(const RemasterFit *f) {
    float size = 0, away = (f->box[4] + f->box[5]) / 2 + 5500, want;
    int k, most = REMASTER_SCENERY_TRIS;

    for (k = 0; k < 3; k++) {
        float e = f->box[k * 2 + 1] - f->box[k * 2];

        size = e > size ? e : size;
    }
    want = 8000 * size / (away < 4000 ? 4000 : away);
    if (f->acts > 0) {
        want = want < 900 ? 900 : want > 1500 ? 1500 : want; /* (a creature's bends) */
    }
    while (most > 700 && (float)most * 0.75f > want) {
        most /= 2;
    }
    return most;
}

/* The creatures' moves read so far, each once ("act=") */
static struct {
    char file[192], name[32];
    RemasterMove move;
} Moves[256];
static int NumMoves;

/* The moves named, one after another with a / between, of the creature in that file: its animations' is beside it, of its name */
static void read_acts(RemasterFit *fit, const char *archive, const char *file, const char *names) {
    char path[192], name[32], key[320];
    const char *at = names;
    size_t n = strlen(file);
    int i;

    if (SDL_strncasecmp(file, "actors/", 7) != 0 || n < 12) {
        return;
    }
    SDL_snprintf(path, sizeof(path), "anims/%.*s.hka", (int)(n - 7 - 4), file + 7);
    while (at != NULL && *at && fit->acts < REMASTER_ACTS) {
        size_t l = strcspn(at, "/");

        SDL_snprintf(name, sizeof(name), "%.*s", (int)(l < 31 ? l : 31), at);
        for (i = 0; i < NumMoves && (strcmp(Moves[i].name, name) != 0 || SDL_strcasecmp(Moves[i].file, path) != 0); i++) {
        }
        SDL_snprintf(key, sizeof(key), "%s %s %s", archive, path, name);
        if (i < NumMoves) {
            prepared_move_keep(key, &Moves[i].move); /* (read for another arena: this one's file has it too) */
        } else if (NumMoves < (int)SDL_arraysize(Moves) &&
                   (prepared_move(key, &Moves[i].move) || nitro_read_move(&Moves[i].move, archive, path, name, nitro_folder()))) {
            prepared_move_keep(key, &Moves[i].move);
            SDL_strlcpy(Moves[i].file, path, sizeof(Moves[i].file));
            SDL_strlcpy(Moves[i].name, name, sizeof(Moves[i].name));
            NumMoves++;
        }
        if (i < NumMoves && (fit->acts == 0 || fit->act[0]->tracks == Moves[i].move.tracks)) {
            fit->act[fit->acts++] = &Moves[i].move;
        }
        at = at[l] ? at + l + 1 : NULL;
    }
}

/* One line of props.txt, or of the built-in ones (AddingBuiltIn) */
static int AddingBuiltIn;
/* The placed lines that weren't read */
static struct {
    int bank, entity, last, built_in;
} Broken[64];
static int NumBroken;

static void add_prop(const char *line) {
    char entity[32], archive[64], file[192], words[400] = "", *word, *next;
    int sway;
    int bank, first, last, i, kept, made;
    Prop *p;
    /* what the making of its model says of how it's put in place */
    struct {
        int placed, whole;
        float box[6], min[3], max[3];
    } fit;

    if (NumProps >= MAX_PROPS) {
        static int said;

        if (!said) {
            said = 1;
            SDL_Log("remaster: the props' table is full (%d): the lines after it aren't read", MAX_PROPS);
        }
        return;
    }
    if (line[0] == '#' || sscanf(line, "%d %31s %63s %191s %399[^\r\n]", &bank, entity, archive, file, words) < 4) {
        return;
    }
    first = last = entity[0] == '*' ? -1 : atoi(entity);
    if (first >= 0 && strchr(entity, '-') != NULL) {
        last = atoi(strchr(entity, '-') + 1);
    }
    p = &Props[NumProps];
    memset(p, 0, sizeof(*p));
    p->bank = bank;
    p->entity = first;
    p->last = last;
    SDL_strlcpy(p->archive, archive, sizeof(p->archive));
    SDL_strlcpy(p->file, file, sizeof(p->file));
    p->fit.size = 1;
    p->fit.shade = 1;
    p->fit.pace = 1;
    p->fit.with = -1;
    p->fit.first = first;
    p->tint[0] = p->tint[1] = p->tint[2] = 255;
    sway = 0;
    for (word = words; word != NULL && *word; word = next) {
        next = strchr(word, ' ');
        if (next != NULL) {
            *next++ = 0;
        }
        if (strcmp(word, "whole") == 0) {
            p->fit.whole = 1;
        } else if (strcmp(word, "leaves") == 0) {
            p->fit.leaves = 1;
        } else if (strcmp(word, "fire") == 0) {
            p->fit.fire = 1;
        } else if (strncmp(word, "fire=", 5) == 0) {
            p->fit.fire = (float)atof(word + 5);
        } else if (strncmp(word, "trail=", 6) == 0) {
            float *l = p->fit.trail_at;
            int got = sscanf(word + 6, "%f,%f,%f,%f,%f,%f,%f,%f,%f,%f", &l[0], &l[1], &l[2], &l[3], &l[4], &l[5], &l[6], &l[7], &l[8], &l[9]);

            p->fit.trail = got >= 7;
            if (got < 10) {
                l[7] = 130;
                l[8] = 80;
                l[9] = 50;
            }
        } else if (strncmp(word, "lamp=", 5) == 0) {
            float *l = p->fit.lamp_at;

            l[3] = 0.85f, l[4] = 3, l[5] = l[6] = 0, l[7] = 150;
            p->fit.lamp = sscanf(word + 5, "%f,%f,%f,%f,%f,%f,%f,%f", &l[0], &l[1], &l[2], &l[3], &l[4], &l[5], &l[6], &l[7]) >= 3;
        } else if (strcmp(word, "spin") == 0) {
            p->fit.spin = last - first + 1;
        } else if (strncmp(word, "size=", 5) == 0) {
            p->fit.size = (float)atof(word + 5);
        } else if (strncmp(word, "paint=", 6) == 0) {
            p->fit.paint_strength = 1;
            p->fit.paint_from[0] = -1;
            sscanf(word + 6, "%f,%f,%f,%f,%f", &p->fit.paint, &p->fit.paint_strength, &p->fit.paint_from[0], &p->fit.paint_from[1],
                   &p->fit.paint_from[2]);
        } else if (strncmp(word, "shade=", 6) == 0) {
            p->fit.shade = (float)atof(word + 6);
        } else if (strncmp(word, "with=", 5) == 0) {
            p->fit.with = atoi(word + 5);
        } else if (strncmp(word, "turn=", 5) == 0) {
            p->turn = (float)atof(word + 5);
        } else if (strncmp(word, "tilt=", 5) == 0) {
            p->fit.tilt = (float)atof(word + 5);
        } else if (strncmp(word, "roll=", 5) == 0) {
            p->fit.roll = (float)atof(word + 5);
        } else if (strncmp(word, "box=", 4) == 0) {
            p->fit.placed = sscanf(word + 4, "%f,%f,%f,%f,%f,%f", &p->fit.box[0], &p->fit.box[1], &p->fit.box[2], &p->fit.box[3], &p->fit.box[4],
                                   &p->fit.box[5]) == 6;
        } else if (strncmp(word, "crop=", 5) == 0) {
            p->crops = sscanf(word + 5, "%f,%f,%f,%f", &p->crop[0], &p->crop[1], &p->crop[2], &p->crop[3]) == 4;
        } else if (strncmp(word, "fringe=", 7) == 0) {
            p->fringe = atoi(word + 7);
        } else if (strncmp(word, "most=", 5) == 0) {
            p->most = atoi(word + 5);
        } else if (strncmp(word, "skin=", 5) == 0) {
            p->fit.skin = (float)atof(word + 5);
        } else if (strncmp(word, "keep=", 5) == 0) {
            p->fit.keep = (float)atof(word + 5);
        } else if (strncmp(word, "like=", 5) == 0) {
            const char *at = word + 5;

            while (at != NULL && p->fit.likes < (int)SDL_arraysize(p->fit.like)) {
                p->fit.like[p->fit.likes++] = (uint32_t)strtoul(at, NULL, 16);
                at = strchr(at, ',');
                at = at != NULL ? at + 1 : NULL;
            }
        } else if (strncmp(word, "own=", 4) == 0) {
            float *o = p->fit.own;

            sscanf(word + 4, "%f,%f,%f,%f,%f", &o[0], &o[1], &o[2], &o[3], &o[4]);
        } else if (strncmp(word, "round=", 6) == 0) {
            p->fit.round = (float)atof(word + 6);
        } else if (strncmp(word, "ring=", 5) == 0) {
            sscanf(word + 5, "%f,%f,%f", &p->fit.ring[0], &p->fit.ring[1], &p->fit.ring[2]);
        } else if (strncmp(word, "edge=", 5) == 0) {
            sscanf(word + 5, "%f,%f,%f", &p->fit.edge[0], &p->fit.edge[1], &p->fit.edge[2]);
        } else if (strncmp(word, "spots=", 6) == 0) {
            sscanf(word + 6, "%f,%f,%f", &p->fit.spots[0], &p->fit.spots[1], &p->fit.spots[2]);
        } else if (strncmp(word, "patch=", 6) == 0) {
            p->fit.patch = (float)atof(word + 6);
        } else if (strncmp(word, "worn=", 5) == 0) {
            sscanf(word + 5, "%f,%f", &p->fit.worn[0], &p->fit.worn[1]);
        } else if (strncmp(word, "raise=", 6) == 0) {
            p->fit.raise = (float)atof(word + 6);
        } else if (strncmp(word, "faces=", 6) == 0) {
            p->fit.skin_faces = strcmp(word + 6, "up") == 0 ? 1 : strcmp(word + 6, "sides") == 0 ? 2
                                : strcmp(word + 6, "warm") == 0 ? 3 : strcmp(word + 6, "cool") == 0 ? 4 : 0; /* (skin.h) */
        } else if (strncmp(word, "sky=", 4) == 0) {
            p->fit.sky = (float)atoi(word + 4);
        } else if (strncmp(word, "act=", 4) == 0) {
            SDL_strlcpy(p->acts, word + 4, sizeof(p->acts));
        } else if (strcmp(word, "when=strong") == 0) {
            p->fit.whens = 2;
        } else if (strncmp(word, "when=", 5) == 0) {
            p->fit.whens = sscanf(word + 5, "%x", &p->fit.when) == 1;
        } else if (strncmp(word, "features=", 9) == 0) {
            sscanf(word + 9, "%x,%x", &p->fit.features[0], &p->fit.features[1]);
        } else if (strncmp(word, "motes=", 6) == 0) {
            static const char *const Kinds[] = { "snow", "embers", "fireflies", "bubbles", "dust" };
            static const float Size[] = { 16, 13, 26, 24, 9 };
            const char *at = strchr(word, ',');

            for (i = 0; i < (int)SDL_arraysize(Kinds) && at != NULL; i++) {
                if (strncmp(word + 6, Kinds[i], strlen(Kinds[i])) == 0) {
                    p->fit.mote_kind = i;
                    p->fit.mote[3] = Size[i];
                    sscanf(at + 1, "%d,%f,%f,%f,%f", &p->fit.motes, &p->fit.mote[0], &p->fit.mote[1], &p->fit.mote[2], &p->fit.mote[3]);
                    p->fit.motes = SDL_clamp(p->fit.motes, 0, 400);
                }
            }
        } else if (strncmp(word, "face=", 5) == 0) {
            static const char *const Sides[] = { "front", "right", "back", "left", "up", "down" };

            for (i = 0; i < (int)SDL_arraysize(Sides); i++) {
                p->fit.face = strcmp(word + 5, Sides[i]) == 0 ? i + 1 : p->fit.face;
            }
        } else if (strncmp(word, "swing=", 6) == 0) {
            p->fit.swing = (float)atof(word + 6);
        } else if (strcmp(word, "pane") == 0) {
            p->pane = 1;
        } else if (strncmp(word, "shot=", 5) == 0) {
            p->fit.shot = atoi(word + 5) & 31;
        } else if (strncmp(word, "mask=", 5) == 0) {
            p->fit.mask = atoi(word + 5);
        } else if (strcmp(word, "once") == 0) {
            p->fit.once = 1;
        } else if (strcmp(word, "ride") == 0) {
            p->fit.ride = 1;
        } else if (strncmp(word, "cut=", 4) == 0) {
            float *b = p->fit.cut[p->fit.cuts < REMASTER_CUTS ? p->fit.cuts : REMASTER_CUTS - 1];

            if (sscanf(word + 4, "%f,%f,%f,%f,%f,%f", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) == 6 && p->fit.cuts < REMASTER_CUTS) {
                p->fit.cuts++;
            }
        } else if (strncmp(word, "only=", 5) == 0) {
            float *b = p->fit.only;

            p->fit.onlys = sscanf(word + 5, "%f,%f,%f,%f,%f,%f", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) == 6;
        } else if (strncmp(word, "along=", 6) == 0) {
            float *a = p->fit.along;

            p->fit.alongs = sscanf(word + 6, "%f,%f,%f,%f,%f,%f,%f", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6]) >= 6;
        } else if (strncmp(word, "shot=", 5) == 0) {
            p->fit.part = atoi(word + 5);
        } else if (strcmp(word, "held") == 0) {
            p->fit.held = 1;
        } else if (strcmp(word, "onend") == 0) {
            p->fit.on_end = 1;
        } else if (strcmp(word, "onend=z") == 0) {
            p->fit.on_end = 2;
        } else if (strcmp(word, "still") == 0) {
            p->fit.still = 1;
        } else if (strncmp(word, "arc=", 4) == 0) {
            float *a = p->fit.arc;

            p->fit.arcs = p->fit.alongs = sscanf(word + 4, "%f,%f,%f,%f,%f,%f,%f", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &a[6]) >= 6;
        } else if (strncmp(word, "whirl=", 6) == 0) {
            p->fit.whirl = (float)atof(word + 6);
        } else if (strcmp(word, "steer") == 0) {
            p->fit.steer = 1;
        } else if (strncmp(word, "kick=", 5) == 0) {
            p->fit.kick = (float)atof(word + 5);
        } else if (strncmp(word, "tube=", 5) == 0) {
            float *t = p->fit.tube;

            p->fit.tubes = sscanf(word + 5, "%f,%f,%f,%f", &t[0], &t[1], &t[2], &t[3]) >= 2;
        } else if (strncmp(word, "dye=", 4) == 0) {
            int yellows = 0, n = sscanf(word + 4, "%f,%f,%f,%d", &p->fit.dyed[0], &p->fit.dyed[1], &p->fit.dyed[2], &yellows);

            p->fit.dye = n < 3 ? 0 : yellows ? 2 : 1;
        } else if (strncmp(word, "coat=", 5) == 0) {
            p->fit.coat = strcmp(word + 5, "hero") == 0 ? 2 : sscanf(word + 5, "%f,%f,%f", &p->fit.coated[0], &p->fit.coated[1], &p->fit.coated[2]) == 3;
        } else if (strncmp(word, "pace=", 5) == 0) {
            p->fit.pace = (float)atof(word + 5);
        } else if (strncmp(word, "go=", 3) == 0) {
            static const char *const Ways[] = { "round", "there", "past", "leap", "float", "fall" };
            const char *at = strchr(word, ',');
            float *g = p->fit.go;

            for (i = 0; i < (int)SDL_arraysize(Ways) && at != NULL; i++) {
                if (strncmp(word + 3, Ways[i], strlen(Ways[i])) == 0) {
                    p->fit.goes = i + 1;
                }
            }
            if (at != NULL) {
                sscanf(at + 1, "%f,%f,%f,%f,%f,%f", &g[0], &g[1], &g[2], &g[3], &g[4], &g[5]);
            }
        } else if (strncmp(word, "liquid=", 7) == 0) {
            static const char *const Kinds[] = { "water", "goo", "lava", "whirl", "pond" };

            for (i = 0; i < (int)SDL_arraysize(Kinds); i++) {
                p->fit.liquid = strcmp(word + 7, Kinds[i]) == 0 ? i + 1 : p->fit.liquid;
            }
        } else if (strncmp(word, "bob=", 4) == 0) {
            p->fit.bob = (float)atof(word + 4);
        } else if (strcmp(word, "back") == 0) {
            p->fit.back = 1;
        } else if (strncmp(word, "sway=", 5) == 0) {
            p->fit.sway = (float)atof(word + 5);
            sway = 1;
        } else if (strncmp(word, "wander=", 7) == 0) {
            p->wander = (float)atof(word + 7);
        } else if (strncmp(word, "bend=", 5) == 0) {
            p->bend = (float)atof(word + 5);
        } else if (strncmp(word, "ground=", 7) == 0) {
            p->ground = (float)atof(word + 7);
        } else if (strncmp(word, "rim=", 4) == 0) {
            p->rim = (float)atof(word + 4);
        } else if (strncmp(word, "tint=", 5) == 0) {
            sscanf(word + 5, "%f,%f,%f", &p->tint[0], &p->tint[1], &p->tint[2]);
        }
    }
    /* a plant sways in the wind unless the line says how much itself: whatever has leaves, but a strip of grass */
    if (!sway) {
        p->fit.sway = p->fit.leaves && p->fringe == 0 && !p->ground ? 1 : 0;
    }
    /* (a ground's tint is in its points' colours already: ground_mesh) */
    for (i = 0; i < 3; i++) {
        p->fit.wet[i] = p->tint[i] / 255 * p->fit.shade;
        p->fit.tint[i] = p->ground && p->fit.sky <= 0 && p->fit.skin <= 0 ? 1 : p->tint[i] / 255;
    }
    p->group = line_group(bank, p->fit.with);
    if (AddingGroup >= 0 && p->group != AddingGroup) {
        return;
    }
    if (p->fit.placed) {
        /* turned as it's drawn, so every place a piece is put shares the one model */
        p->fit.turn = p->turn;
        p->turn = 0;
    }
    p->built_in = AddingBuiltIn;
    p->same = p->pics = NumProps;
    if (strcmp(archive, "-") == 0) {
        /* no model: the game's isn't drawn either (model.h, hides) */
        p->fit.hides = p->fit.motes == 0 && p->fit.features[0] == 0;
        NumProps++;
        return;
    }
    if (p->acts[0]) {
        read_acts(&p->fit, archive, file, p->acts);
        if (p->fit.acts == 0) {
            return; /* (a creature with no move that can be read is left out, not stood stiff) */
        }
    }
    if (p->most == 0 && p->fit.placed && !p->ground && !p->crops) {
        p->most = detail_for(&p->fit);
    }
    if (p->most == 0 && !p->fit.placed) {
        p->most = 2000; /* (a crate, a fruit: small, and there are dozens) */
    }
    /* (a ground is made for its own box: no other line's is the same) */
    for (i = 0; i < NumProps && !p->ground && !p->fit.alongs && !p->fit.dye && (p->fit.coat != 1 || p->fit.ride) && p->wander == 0 && p->bend == 0; i++) {
        if (!Props[i].ground && !Props[i].fit.alongs && !Props[i].fit.dye && (Props[i].fit.coat != 1 || Props[i].fit.ride) && SDL_strcasecmp(Props[i].archive, archive) == 0 && SDL_strcasecmp(Props[i].file, file) == 0 && Props[i].turn == p->turn &&
            Props[i].crops == p->crops && memcmp(Props[i].crop, p->crop, sizeof(p->crop)) == 0 && Props[i].fringe == p->fringe &&
            Props[i].wander == p->wander && Props[i].bend == p->bend && Props[i].most == p->most && !Props[i].acts[0] == !p->acts[0] &&
            memcmp(Props[i].fit.cut, p->fit.cut, sizeof(p->fit.cut)) == 0 &&
            (Props[i].fit.coat == 2) == (p->fit.coat == 2) && memcmp(Props[i].fit.only, p->fit.only, sizeof(p->fit.only)) == 0 && Props[i].fit.on_end == p->fit.on_end) {
            p->same = Props[i].same;
            turned_extent(&Props[p->same].mesh, &p->fit);
            prepared_want(AddingBuiltIn ? line : NULL);
            NumProps++;
            return;
        }
    }
    /* (but a plain sheet of the same picture and size, as the bank across the arena is) */
    for (i = 0; i < NumProps && p->ground && p->rim <= 0 && p->wander == 0 && p->bend == 0 && p->fit.placed; i++) {
        const Prop *o = &Props[i];

        if (o->same == i && o->ground == p->ground && o->rim <= 0 && o->fringe == p->fringe && o->wander == 0 && o->bend == 0 && o->fit.placed &&
            SDL_strcasecmp(o->archive, archive) == 0 && SDL_strcasecmp(o->file, file) == 0 && memcmp(o->tint, p->tint, sizeof(p->tint)) == 0 &&
            o->fit.box[1] - o->fit.box[0] == p->fit.box[1] - p->fit.box[0] && o->fit.box[3] - o->fit.box[2] == p->fit.box[3] - p->fit.box[2] &&
            o->fit.box[5] - o->fit.box[4] == p->fit.box[5] - p->fit.box[4]) {
            p->same = o->same;
            turned_extent(&Props[p->same].mesh, &p->fit);
            prepared_want(AddingBuiltIn ? line : NULL);
            NumProps++;
            return;
        }
    }
    /* (and of a surface only the picture's wanted, whatever its colour and the box it's for) */
    for (i = 0; i < NumProps && p->ground && p->fit.skin > 0; i++) {
        if (Props[i].same == i && Props[i].ground == p->ground && Props[i].fit.skin > 0 && SDL_strcasecmp(Props[i].archive, archive) == 0 &&
            SDL_strcasecmp(Props[i].file, file) == 0) {
            p->same = i;
            turned_extent(&Props[i].mesh, &p->fit);
            prepared_want(AddingBuiltIn ? line : NULL);
            NumProps++;
            return;
        }
    }
    /* (the player's own lines, which they may be trying one after another, aren't kept) */
    kept = AddingBuiltIn && prepared_mesh(line, &p->mesh, &fit, sizeof(fit));
    if (kept) {
        p->fit.placed = fit.placed;
        p->fit.whole = fit.whole;
        memcpy(p->fit.box, fit.box, sizeof(fit.box));
        memcpy(p->fit.min, fit.min, sizeof(fit.min));
        memcpy(p->fit.max, fit.max, sizeof(fit.max));
        i = 1;
    } else if (p->fit.tubes) {
        i = p->fit.alongs && tube_mesh(&p->mesh, archive, file, &p->fit);
    } else if (p->ground) {
        /* (a sky's, or a surface for the game's own shape: only its picture's wanted) */
        static const float Any[6] = { 0, 1000, 0, 10, 0, 1000 };
        const float *box = p->fit.skin > 0 || p->fit.sky > 0 ? Any : p->fit.box;

        i = p->fit.placed && ground_mesh(&p->mesh, archive, file, p->ground, p->rim, box, p->tint);
        if (i && p->pane) {
            int v, c;

            for (v = 0; v < p->mesh.nvert; v++) {
                p->mesh.uv[v * 2] = p->mesh.pos[v * 3] / (box[1] - box[0]);
                p->mesh.uv[v * 2 + 1] = p->mesh.pos[v * 3 + 2] / (box[5] - box[4]);
                p->mesh.rgba[v] = 0xFF000000u;
                for (c = 0; c < 3; c++) {
                    p->mesh.rgba[v] |= (uint32_t)(p->tint[c] > 255 ? 255 : p->tint[c]) << (c * 8);
                }
            }
        }
        /* (a strip of grass can be cut from a sheet of it, as from a piece of a model) */
        if (i && p->fringe != 0 && !fringe_mesh(&p->mesh, p->fringe, p->wander, p->fit.box[0] * 0.013f + p->fit.box[4] * 0.007f, p->bend, fringe_rise(&p->fit))) {
            remaster_note("remaster: model %d entity %s: no fringe made of %s's %s", bank, entity, archive, file);
        }
    } else if (p->crops) {
        const RemasterMesh *whole = whole_model(archive, file);

        i = whole != NULL && crop_mesh(whole, &p->mesh, p->crop);
        if (i && p->fringe != 0 && !fringe_mesh(&p->mesh, p->fringe, p->wander, p->fit.box[0] * 0.013f + p->fit.box[4] * 0.007f, p->bend, fringe_rise(&p->fit))) {
            remaster_note("remaster: model %d entity %s: no fringe made of %s's %s", bank, entity, archive, file);
        }
    } else {
        i = nitro_read_figure(&p->mesh, archive, file, nitro_folder(), p->fit.acts > 0);
    }
    made = i && !kept;
    /* (every bar of one metal has the one picture) */
    for (first = 0; i && p->fit.tubes && first < NumProps; first++) {
        if (Props[first].fit.tubes && Props[first].same == first && SDL_strcasecmp(Props[first].file, file) == 0 &&
            SDL_strcasecmp(Props[first].archive, archive) == 0) {
            p->pics = Props[first].pics;
            break;
        }
    }
    if (i && p->fit.alongs && !p->fit.tubes && !p->fit.dye && p->fit.coat != 2) {
        /* (every rod and post made from one of its models has that model's pictures, once) */
        for (first = 0; first < NumProps; first++) {
            if (Props[first].fit.alongs && !Props[first].fit.tubes && !Props[first].fit.dye && Props[first].fit.coat != 2 && Props[first].same == first &&
                Props[first].pics == first && SDL_strcasecmp(Props[first].file, file) == 0 && SDL_strcasecmp(Props[first].archive, archive) == 0) {
                p->pics = first;
                break;
            }
        }
    }
    if (made && p->fit.onlys) {
        cut_out(&p->mesh, &p->fit.only, 1, 1);
        bounds(&p->mesh);
    }
    if (made && p->fit.on_end) {
        int v;

        for (v = 0; v < p->mesh.nvert * 2; v++) {
            float *q = v & 1 ? &p->mesh.normal[v / 2 * 3] : &p->mesh.pos[v / 2 * 3], x = q[0];

            if (p->fit.on_end == 2) {
                x = q[2];
                q[2] = -q[1], q[1] = x;
            } else {
                q[0] = -q[1], q[1] = x;
            }
        }
        bounds(&p->mesh);
    }
    if (made && p->fit.cuts) {
        cut_out(&p->mesh, p->fit.cut, p->fit.cuts, 0);
        bounds(&p->mesh);
    }
    if (made) {
        int whole = p->mesh.ntri, most = p->most > 0 ? p->most : REMASTER_SCENERY_TRIS;

        if (whole > most) {
            Uint64 from = SDL_GetTicks();

            remaster_mesh_simplify(&p->mesh, most);
            remaster_note("remaster: %s simplified from %d triangles to %d in %d ms", file, whole, p->mesh.ntri, (int)(SDL_GetTicks() - from));
        }
        if (p->turn != 0) {
            turn_mesh(&p->mesh, p->turn);
        }
        if (p->fit.alongs) {
            const float *lo = p->mesh.min, *hi = p->mesh.max;
            float box[6];

            if (!p->fit.tubes) {
                along_mesh(&p->mesh, p->fit.along);
            }
            box[0] = lo[0], box[1] = hi[0], box[2] = lo[1], box[3] = hi[1], box[4] = -hi[2], box[5] = -lo[2];
            memcpy(p->fit.box, box, sizeof(box));
            p->fit.placed = 1;
            p->fit.whole = 0;
        }
        if (p->fit.dye) {
            dye(&p->mesh, p->fit.dyed, p->fit.dye == 2);
        }
        if (p->fit.coat == 2) {
            greyed(&p->mesh);
        }
        if (p->fit.coat == 1 && !p->fit.ride) {
            /* (a ride's is put on as it's drawn: the eight heroes' are one model in eight colours) */
            uint32_t *painted = malloc(sizeof(*painted) * (size_t)p->mesh.nvert);

            if (painted != NULL) {
                remaster_mesh_coat(&p->mesh, p->fit.coated, painted);
                memcpy(p->mesh.rgba, painted, sizeof(*painted) * (size_t)p->mesh.nvert);
                free(painted);
            }
        }
        turned_extent(&p->mesh, &p->fit);
        if (AddingBuiltIn) {
            memset(&fit, 0, sizeof(fit));
            fit.placed = p->fit.placed;
            fit.whole = p->fit.whole;
            memcpy(fit.box, p->fit.box, sizeof(fit.box));
            memcpy(fit.min, p->fit.min, sizeof(fit.min));
            memcpy(fit.max, p->fit.max, sizeof(fit.max));
            prepared_mesh_keep(line, &p->mesh, &fit, sizeof(fit));
        }
    }
    if (i) {
        prepared_mesh_sums(&p->mesh);
        remaster_note("remaster: model %d entity %s as %s's %s (%d triangles, %d pictures)", bank, entity, archive, file, p->mesh.ntri,
                      p->mesh.nimages);
        NumProps++;
    } else {
        remaster_note("remaster: model %d entity %s: %s's %s isn't read", bank, entity, archive, file);
        remaster_mesh_free(&p->mesh);
        if (p->fit.placed && p->fit.acts == 0 && p->fit.goes == 0 && !p->fit.ride && NumBroken < (int)SDL_arraysize(Broken)) {
            /* an arena with a piece missing has a hole in it: none of that model's pieces is drawn (pieces_off) */
            Broken[NumBroken].bank = bank;
            Broken[NumBroken].entity = first;
            Broken[NumBroken].last = last;
            Broken[NumBroken++].built_in = AddingBuiltIn;
        }
    }
}

/* The pieces of each model that has one that wasn't read are left out, so the model stays the game's: a player with only some
   of Nitro-Fueled's archives has the game's arena whole, not the new one with holes */
static void pieces_off(void) {
    int b, i;

    for (b = 0; b < NumBroken; b++) {
        int any = 0;

        for (i = 0; i < NumProps; i++) {
            Prop *p = &Props[i];

            if ((p->fit.placed || p->fit.hides) && p->built_in == Broken[b].built_in && p->bank == Broken[b].bank &&
                (p->fit.hides || p->entity < 0 || Broken[b].entity < 0 || (p->entity <= Broken[b].last && p->last >= Broken[b].entity))) {
                any += !p->off;
                p->off = 1;
            }
        }
        if (any) {
            remaster_note("remaster: model %d entity %d stays the game's: a piece of it isn't read", Broken[b].bank, Broken[b].entity);
        }
    }
    NumBroken = 0;
}

/* The fire's pictures (model.h): from a level of Nitro-Fueled's that has fires, read only if a piece burns */
static RemasterImage FireImages[2];

static void load_fire(void) {
    static const char *const In[] = { "t132_tiger_temple.pak", "h100_hub_chunk_lost_ruins.pak" };
    static const char *const File[2] = { "ColorMap,textures@!VFX!Fire!FXT_ANIM_flameBodyLarge02ADD`tga,111.igz",
                                         "ColorMap,textures@!VFX!CTR!fxt_anim_fire_add`tga,111.igz" };
    int i, k;

    for (k = 0; k < 2; k++) {
        uint32_t *rgba = NULL;
        int w = 0, h = 0;

        if (prepared_image(File[k], &FireImages[k])) {
            continue;
        }
        for (i = 0; i < (int)SDL_arraysize(In) && rgba == NULL; i++) {
            rgba = nitro_read_image(In[i], File[k], nitro_folder(), &w, &h);
        }
        if (rgba == NULL || w != h || w % REMASTER_FIRE_FRAMES != 0 || w > 2048) {
            remaster_note("remaster: no picture of a fire is read (%s): the torches aren't lit", File[k]);
            free(rgba);
            return;
        }
        /* its alpha is the fire's shape: its colours dimmed by it, as it's added whole to what's behind it */
        for (i = 0; i < w * h; i++) {
            uint32_t c = rgba[i], a = c >> 24;

            rgba[i] = 0xFF000000u | ((c & 0xFF) * a / 255) | ((c >> 8 & 0xFF) * a / 255) << 8 | ((c >> 16 & 0xFF) * a / 255) << 16;
        }
        /* a frame 128 texels a side is as much as a torch's fire shows of it, and the atlas is shared */
        while (w / REMASTER_FIRE_FRAMES > 128 && w % 2 == 0) {
            int x, y, j;

            for (y = 0; y < h / 2; y++) {
                for (x = 0; x < w / 2; x++) {
                    const uint32_t *q = &rgba[(size_t)y * 2 * w + x * 2];
                    uint32_t out = 0xFF000000u;

                    for (j = 0; j < 24; j += 8) {
                        out |= (((q[0] >> j & 0xFF) + (q[1] >> j & 0xFF) + (q[w] >> j & 0xFF) + (q[w + 1] >> j & 0xFF) + 2) / 4) << j;
                    }
                    rgba[(size_t)y * (w / 2) + x] = out;
                }
            }
            w /= 2;
            h /= 2;
        }
        FireImages[k].rgba = rgba;
        FireImages[k].w = w;
        FireImages[k].h = h;
        prepared_image_keep(File[k], &FireImages[k]);
    }
    remaster_note("remaster: a fire's pictures read, %d and %d a side", FireImages[0].w, FireImages[1].w);
}

/* A burst's pictures (model.h), from the archive every level of Nitro-Fueled's has */
static RemasterImage BurstImages[REMASTER_BURSTS];

/* (each from the first archive given that has it: permanent.pak's are always there; the most it's kept across) */
static const struct {
    const char *archive, *file;
    short across, down, most, own, soot; /* own: keeps its own colours; soot: half see-through, for the renderer's taking away */
} Bursts[REMASTER_BURSTS] = {
    { "permanent.pak", "Fire!FXT_RAND_Master_CloudFire_Crown`tga", 2, 2, 256, 0, 0 },
    { "permanent.pak", "Atmosphere!FXT_ANIM_Master_Smoke`tga", 4, 4, 256, 0, 0 },
    { "permanent.pak", "Flares!FXT_largeSoftGlow`tga", 1, 1, 128, 0, 0 },
    { "permanent.pak", "CTR!fxt_rand_flare_01`png", 1, 1, 256, 0, 0 },
    { "a115_skull_rock.pak", "Flares!FXT_HitFlash_06_C`tga", 1, 1, 256, 0, 0 },
    { "t151_ngin_labs.pak", "Flares!FXT_ring5`tga", 1, 1, 256, 0, 0 },
    { "a115_skull_rock.pak", "Flares!FXT_RAND_MagicStarYellow`tga", 2, 2, 256, 0, 0 },
    { "t151_ngin_labs.pak", "Electricity!FXT_double_lightning`tga", 1, 2, 256, 0, 0 },
    { "a192_the_north_bowl.pak", "Liquid!FXT_BubbleBoilling`tga", 2, 2, 256, 0, 0 },
    { "permanent.pak", "Flares!FXT_centerbeam`tif", 1, 1, 128, 0, 0 },
    { "t213_tiny_temple.pak", "Fire!FXT_ANIM_depthChargeExplode02`tga", 8, 4, 512, 1, 0 },
    { "basedriver.pak", "CTR!fxt_smk_dissipate_dense`tga", 8, 8, 1024, 0, 0 },
    { "permanent.pak", "Atmosphere!FXT_ANIM_Master_Smoke`tga", 4, 4, 256, 0, 1 },
    { "t114_sewer_speedway.pak", "Liquid!FXT_Bubble_V2`tga", 1, 1, 128, 1, 0 },
};

void remaster_burst_shapes(int which, int *across, int *down) {
    *across = Bursts[which].across;
    *down = Bursts[which].down;
}

static void load_burst(void) {
    int i, k, got = 0;

    for (k = 0; k < REMASTER_BURSTS; k++) {
        char file[128], key[32];
        uint32_t *rgba;
        int w, h;

        snprintf(file, sizeof(file), "ColorMap,textures@!VFX!%s,111.igz", Bursts[k].file);
        /* (two of them are one file, each made its own way) */
        SDL_snprintf(key, sizeof(key), "burst %d", k);
        if (prepared_image(key, &BurstImages[k])) {
            got++;
            continue;
        }
        rgba = nitro_read_image(Bursts[k].archive, file, nitro_folder(), &BurstImages[k].w, &BurstImages[k].h);
        w = BurstImages[k].w;
        h = BurstImages[k].h;
        if (rgba == NULL || w > 2048 || h > 2048 || w % (Bursts[k].across * 2) != 0 || h % (Bursts[k].down * 2) != 0) {
            remaster_note("remaster: an effect's picture isn't read (%s): the game's own stays", file);
            free(rgba);
            memset(&BurstImages[k], 0, sizeof(BurstImages[k]));
            continue;
        }
        /* its alpha is its shape, and its brightness is all that's kept of its colours (the game's effect gives its own): as
           it's added whole to what's behind it */
        for (i = 0; i < w * h; i++) {
            uint32_t c = rgba[i], a = c >> 24, l = (c & 0xFF) > (c >> 8 & 0xFF) ? c & 0xFF : c >> 8 & 0xFF;

            if (Bursts[k].own) {
                rgba[i] = 0xFF000000u | (c & 0xFF) * a / 255 | (c >> 8 & 0xFF) * a / 255 << 8 | (c >> 16 & 0xFF) * a / 255 << 16;
                continue;
            }
            l = (l > (c >> 16 & 0xFF) ? l : c >> 16 & 0xFF) * a / 255;
            rgba[i] = (Bursts[k].soot ? 0x80000000u : 0xFF000000u) | l | l << 8 | l << 16;
        }
        while (w > Bursts[k].most && w % 2 == 0 && h % 2 == 0) {
            int x, y, j;

            for (y = 0; y < h / 2; y++) {
                for (x = 0; x < w / 2; x++) {
                    const uint32_t *q = &rgba[(size_t)y * 2 * w + x * 2];
                    uint32_t out = q[0] & 0xFF000000u;

                    for (j = 0; j < 24; j += 8) {
                        out |= (((q[0] >> j & 0xFF) + (q[1] >> j & 0xFF) + (q[w] >> j & 0xFF) + (q[w + 1] >> j & 0xFF) + 2) / 4) << j;
                    }
                    rgba[(size_t)y * (w / 2) + x] = out;
                }
            }
            w /= 2;
            h /= 2;
        }
        BurstImages[k].rgba = rgba;
        BurstImages[k].w = w;
        BurstImages[k].h = h;
        prepared_image_keep(key, &BurstImages[k]);
        got++;
    }
    remaster_note("remaster: %d of %d pictures of effects read", got, REMASTER_BURSTS);
}

const RemasterImage *remaster_burst_image(int which) {
    return SDL_GetAtomicInt(&Phase) == 2 && (unsigned)which < REMASTER_BURSTS && BurstImages[which].rgba != NULL ? &BurstImages[which] : NULL;
}

const RemasterImage *remaster_fire_image(int which) {
    return SDL_GetAtomicInt(&Phase) == 2 && FireImages[0].rgba != NULL && FireImages[1].rgba != NULL ? &FireImages[which != 0] : NULL;
}

/* The racers' icons, for the panels and the menus (remaster.c, remaster_face) */
static RemasterImage Icons[REMASTER_FIGURES];

static void load_icons(void) {
    static const int Racer[REMASTER_FIGURES] = { 1, 12, 15, 40, 3, 41, 11, 45, 14, 9, 39, 20, 0 };
    int i;

    for (i = 0; i < REMASTER_FIGURES; i++) {
        char file[160];

        SDL_snprintf(file, sizeof(file), "GuiStandard_diffuse,textures@!ui!Octane!Customization!Icons!octane_ui_custo_ico_char_racer_%02d`tga,101.igz",
                     Racer[i]);
        if (Racer[i] == 0 || prepared_image(file, &Icons[i])) {
            continue;
        }
        Icons[i].rgba = nitro_read_picture(Racer[i] > 26 ? "update2.pak" : "juicedomain_race.pak", file, nitro_folder(), &Icons[i].w, &Icons[i].h, 0);
        prepared_image_keep(file, &Icons[i]);
    }
}

const RemasterImage *remaster_icon(int figure) {
    return SDL_GetAtomicInt(&Phase) == 2 && figure >= 1 && figure <= REMASTER_FIGURES && Icons[figure - 1].rgba != NULL ? &Icons[figure - 1] : NULL;
}

/* The built-in lines of an arena, or with 0 those that are no arena's */
static void load_built_in(int group) {
    size_t i;

    AddingBuiltIn = 1;
    AddingGroup = group;
    for (i = 0; i < (size_t)RemasterBuiltIns; i++) {
        add_prop(RemasterBuiltIn[i]);
    }
    AddingBuiltIn = 0;
    AddingGroup = -1;
    whole_models_free();
    sheets_free();
    nitro_close();
    pieces_off();
}

/* What's been read is the game's to draw from here */
static void publish(void) {
    SDL_SetAtomicInt(&NotesReady, (int)NotesUsed);
    SDL_SetAtomicInt(&Ready, NumProps);
}

static void load_props(void) {
    char path[1024];
    size_t size = 0;
    char *text, *line, *next;
    const char *other = getenv("CRASHBASH_REMASTER_PROPS"); /* another list, to try one without changing the player's own */
    size_t i;

    /* the arenas first: a line's arena is known from them (line_group) */
    for (i = 0; i < (size_t)RemasterBuiltIns; i++) {
        if (!add_look(RemasterBuiltIn[i])) {
            add_late(RemasterBuiltIn[i]);
        }
    }

    if (other != NULL) {
        SDL_strlcpy(path, other, sizeof(path));
    } else {
        SDL_snprintf(path, sizeof(path), "%sremaster/props.txt", folders_user() != NULL ? folders_user() : "");
    }
    text = SDL_LoadFile(path, &size);
    for (line = text; line != NULL && *line; line = next) {
        size_t n = strcspn(line, "\r\n");

        next = line + n;
        next += strspn(next, "\r\n");
        line[n] = 0;
        if (!add_look(line)) {
            add_prop(line);
        }
    }
    SDL_free(text);
    load_built_in(0);
    load_fire();
    load_burst();
    load_icons();
    nitro_close();
}

const RemasterMesh *remaster_prop_mesh(int bank, int entity, const uint8_t *drawn, int *index) {
    int i;

    int count = SDL_GetAtomicInt(&Ready);

    if (SDL_GetAtomicInt(&Phase) != 2) {
        return NULL;
    }
    bank = remaster_like(bank, &entity);
    for (i = 0; i < count; i++) {
        if (!Props[i].off && !Props[i].fit.ride && Props[i].bank == bank && (Props[i].entity < 0 || (entity >= Props[i].entity && entity <= Props[i].last)) &&
            (Props[i].fit.with < 0 || drawn[Props[i].fit.with]) && (LikeParts >> Props[i].fit.shot & 1)) {
            *index = i;
            return &Props[Props[i].same].mesh;
        }
    }
    return NULL;
}

int remaster_ride_next(int bank, int after) {
    int i, count = SDL_GetAtomicInt(&Phase) == 2 ? SDL_GetAtomicInt(&Ready) : 0;

    for (i = after + 1; i < count; i++) {
        /* (the player's lines, which come first, stand in for the built-in ones) */
        if (Props[i].fit.ride && Props[i].bank == bank && (after < 0 || Props[i].built_in == Props[after].built_in)) {
            return i;
        }
    }
    return -1;
}

int remaster_prop_next(int bank, int entity, const uint8_t *drawn, int after) {
    int i, count = SDL_GetAtomicInt(&Ready);

    bank = remaster_like(bank, &entity);
    for (i = after + 1; i < count; i++) {
        /* the player's pieces for a model stand in for the built-in ones, not among them */
        if (Props[i].fit.placed && !Props[i].off && Props[i].built_in == Props[after].built_in && Props[i].bank == bank &&
            (Props[i].entity < 0 || (entity >= Props[i].entity && entity <= Props[i].last)) && (Props[i].fit.with < 0 || drawn[Props[i].fit.with]) &&
            (LikeParts >> Props[i].fit.shot & 1)) {
            return i;
        }
    }
    return -1;
}

const RemasterMesh *remaster_prop_index(int index) {
    return SDL_GetAtomicInt(&Phase) == 2 && index >= 0 && index < SDL_GetAtomicInt(&Ready) ? &Props[Props[index].same].mesh : NULL;
}

int remaster_prop_pictures(int index) {
    return index >= 0 && index < SDL_GetAtomicInt(&Ready) ? Props[Props[index].same].pics : index;
}

const RemasterFit *remaster_prop_fit(int index) {
    return &Props[index >= 0 && index < SDL_GetAtomicInt(&Ready) ? index : 0].fit;
}

int remaster_prop_count(void) {
    return SDL_GetAtomicInt(&Ready);
}

int remaster_prop_shared(int index) {
    return index >= 0 && index < SDL_GetAtomicInt(&Ready) && Props[index].group == 0;
}

int remaster_arena_count(void) {
    return SDL_GetAtomicInt(&Phase) == 2 ? NumArenas : 0;
}

const RemasterLook *remaster_arena_look(int index) {
    return &Arenas[index];
}

void remaster_arena_want(int bank) {
    bank = remaster_like(bank, NULL);
    if (bank > 0 && bank < (int)SDL_arraysize(WantBank)) {
        SDL_SetAtomicInt(&WantBank[bank], SDL_AddAtomicInt(&WantTick, 1) + 1);
    }
}

int remaster_prop_fresh(int index) {
    int group = index >= 0 && index < SDL_GetAtomicInt(&Ready) ? Props[index].group : 0, i;

    for (i = 0; i < (int)SDL_arraysize(Ahead) && !SDL_GetAtomicInt(&Playing); i++) {
        if (group == Ahead[i]) {
            return 1;
        }
    }
    return group > 0 && Fresh[group & 255];
}

static int arena_read(int bank) {
    int i;

    for (i = 0; i < NumArenas; i++) {
        if (Arenas[i].bank == bank) {
            return SDL_GetAtomicInt(&ArenaRead[i]);
        }
    }
    return 1;
}

int remaster_models_ahead(float *done) {
    int phase = SDL_GetAtomicInt(&Phase), i, n = 0;

    if (phase != 2) {
        *done = 0.5f * (float)SDL_GetAtomicInt(&HeroesRead) / (MAX_HEROES + 2);
        return 0;
    }
    for (i = 0; i < (int)SDL_arraysize(Ahead); i++) {
        n += arena_read(Ahead[i]);
    }
    *done = 0.5f + 0.5f * (float)n / (float)SDL_arraysize(Ahead);
    return n == (int)SDL_arraysize(Ahead);
}

int remaster_arenas_wait(int ms) {
    static int last; /* the latest asked for when it was last here */
    Uint64 from = SDL_GetTicks();
    int i, latest, bank, playing = 1;
    float done;

    for (;;) {
        int waiting = !remaster_models_ready() && remaster_models_started();

        bank = latest = 0;
        for (i = 0; !waiting && i < NumArenas; i++) {
            int tick = SDL_GetAtomicInt(&WantBank[Arenas[i].bank]);

            waiting |= tick > 0 && !SDL_GetAtomicInt(&ArenaRead[i]);
            if (tick > latest) {
                latest = tick;
                bank = Arenas[i].bank;
            }
        }
        /* (the menus and the cutscenes go from one of those to another without a load between) */
        for (i = 0; i < (int)SDL_arraysize(Ahead) && Ahead[i] != bank; i++) {
        }
        playing = i == (int)SDL_arraysize(Ahead);
        waiting |= !waiting && !playing && !remaster_models_ahead(&done);
        for (i = 0; !waiting && i < NumLate; i++) {
            waiting |= SDL_GetAtomicInt(&WantBank[Late[i]]) > 0 && !SDL_GetAtomicInt(&LateRead[i]);
        }
        if (!waiting || SDL_GetTicks() - from >= (Uint64)ms) {
            break;
        }
        SDL_PumpEvents(); /* (or Windows says the game's not responding) */
        SDL_Delay(2);
    }
    for (i = 0; i < (int)SDL_arraysize(Fresh); i++) {
        Fresh[i] = i > 0 && SDL_GetAtomicInt(&WantBank[i]) > last;
    }
    SDL_SetAtomicInt(&Playing, playing);
    if (SDL_GetTicks() - from > 20) {
        SDL_Log("remaster: a level's load waited %d ms for its arena", (int)(SDL_GetTicks() - from));
    }
    i = latest > last;
    last = latest;
    return i ? bank : 0;
}

int remaster_rides_ready(int bank) {
    int i;

    if (SDL_GetAtomicInt(&Phase) != 2) {
        return 0;
    }
    for (i = 0; i < NumLate && Late[i] != bank; i++) {
    }
    if (i == NumLate || SDL_GetAtomicInt(&LateRead[i])) {
        return 1;
    }
    if (SDL_GetAtomicInt(&WantBank[bank]) == 0) {
        remaster_arena_want(bank);
    }
    if (getenv("CRASHBASH_REMASTER_WAIT") != NULL) {
        Uint64 from = SDL_GetTicks();

        while (!SDL_GetAtomicInt(&LateRead[i]) && SDL_GetTicks() - from < 60000) {
            SDL_Delay(5);
        }
    }
    return SDL_GetAtomicInt(&LateRead[i]);
}

int remaster_arena(int bank) {
    static int on[MAX_ARENAS], known[MAX_ARENAS], wait = -1;
    int a, i, count;

    if (SDL_GetAtomicInt(&Phase) != 2) {
        return 0;
    }
    bank = remaster_like(bank, NULL);
    for (a = 0; a < NumArenas && Arenas[a].bank != bank; a++) {
    }
    if (a == NumArenas) {
        return 0;
    }
    if (!SDL_GetAtomicInt(&ArenaRead[a])) {
        remaster_arena_want(bank);
        if (wait < 0) {
            wait = getenv("CRASHBASH_REMASTER_WAIT") != NULL;
        }
        if (wait) {
            /* a test's: until they're read, a minute at most */
            Uint64 from = SDL_GetTicks();

            while (!SDL_GetAtomicInt(&ArenaRead[a]) && SDL_GetTicks() - from < 60000) {
                SDL_Delay(5);
            }
        }
        if (!SDL_GetAtomicInt(&ArenaRead[a])) {
            return 0;
        }
    }
    if (!known[a]) {
        known[a] = 1;
        count = SDL_GetAtomicInt(&Ready);
        for (i = 0; i < count; i++) {
            on[a] |= Props[i].fit.placed && !Props[i].off && Props[i].bank == bank;
        }
    }
    return on[a];
}

/* A group of the built-in lines, by its bank, for the game to draw, and kept for the next time */
static void load_group(int bank, const char *what, SDL_AtomicInt *read) {
    Uint64 from = SDL_GetTicks();
    char name[32];
    int there;

    SDL_snprintf(name, sizeof(name), "%d", bank);
    there = prepared_open(name);
    load_built_in(bank);
    remaster_note("remaster: %s %d read in %d ms%s", what, bank, (int)(SDL_GetTicks() - from), there ? ", kept ready" : "");
    publish();
    SDL_SetAtomicInt(read, 1);
    prepared_close();
}

static int SDLCALL load_all(void *unused) {
    Uint64 start = SDL_GetTicks();
    int i;

    (void)unused;
    prepared_open("shared");
    for (i = 0; i < MAX_HEROES; i++) {
        load_hero(i);
        SDL_AddAtomicInt(&HeroesRead, 1);
    }
    load_props();
    remaster_note("remaster: the models read in %d ms", (int)(SDL_GetTicks() - start));
    publish();
    SDL_SetAtomicInt(&Phase, 2);
    prepared_close();
    /* then an arena's pieces when the game asks for them, the latest asked for first, for as long as the game runs */
    for (;;) {
        int pick = -1, late = -1, latest = 0;

        for (i = 0; i < NumLate; i++) {
            int tick = SDL_GetAtomicInt(&WantBank[Late[i]]);

            if (tick > latest && !SDL_GetAtomicInt(&LateRead[i])) {
                latest = tick;
                late = i;
            }
        }
        for (i = 0; i < NumArenas; i++) {
            int tick = SDL_GetAtomicInt(&WantBank[Arenas[i].bank]);

            if (tick > latest && !SDL_GetAtomicInt(&ArenaRead[i])) {
                latest = tick;
                pick = i;
            }
        }
        if (pick < 0 && late >= 0) {
            load_group(Late[late], "the rides of model", &LateRead[late]);
            continue;
        }
        /* with nothing asked for, those that will be */
        if (pick < 0 && !SDL_GetAtomicInt(&Playing)) {
            int k;

            for (k = 0; k < (int)SDL_arraysize(Ahead) && pick < 0; k++) {
                for (i = 0; i < NumArenas && pick < 0; i++) {
                    pick = Arenas[i].bank == Ahead[k] && !SDL_GetAtomicInt(&ArenaRead[i]) ? i : -1;
                }
            }
        }
        if (pick < 0) {
            SDL_Delay(5);
            continue;
        }
        load_group(Arenas[pick].bank, "the pieces of arena", &ArenaRead[pick]);
    }
    return 0;
}

int remaster_models_started(void) {
    return SDL_GetAtomicInt(&Phase) != 0;
}

/* Whether there's anything to read the models from */
static int anything_to_read(void) {
    static int glb = -1;

    if (glb < 0) {
        char path[1024];
        int i;

        glb = getenv("CRASHBASH_REMASTER_STANDINS") != NULL;
        for (i = 0; i < 2 * MAX_HEROES && !glb; i++) {
            const char *dir = i % 2 == 0 ? SDL_GetBasePath() : folders_user();

            SDL_snprintf(path, sizeof(path), "%sremaster/%s.glb", dir != NULL ? dir : "", HeroFiles[i / 2]);
            glb = SDL_GetPathInfo(path, NULL);
        }
    }
    return glb || nitro_status() != NITRO_NONE;
}

/* A test's: until the models are all read, a minute at most */
void remaster_models_wait(void) {
    Uint64 from = SDL_GetTicks();

    while ((remaster_models_started() || anything_to_read()) && !remaster_models_ready() && SDL_GetTicks() - from < 60000) {
        SDL_Delay(5);
    }
}

int remaster_models_ready(void) {
    int phase = SDL_GetAtomicInt(&Phase);

    if (phase == 0 && anything_to_read() && SDL_CompareAndSwapAtomicInt(&Phase, 0, 1)) {
        SDL_Thread *t;

        nitro_folder(); /* its path made here, before the thread reads it */
        t = SDL_CreateThread(load_all, "remaster models", NULL);
        if (t == NULL) {
            load_all(NULL);
        } else {
            SDL_DetachThread(t);
        }
        phase = SDL_GetAtomicInt(&Phase);
    }
    if (phase == 2 && (size_t)SDL_GetAtomicInt(&NotesReady) > NotesShown) {
        char *line = Notes + NotesShown, *end, *last = Notes + SDL_GetAtomicInt(&NotesReady);

        NotesShown = (size_t)(last - Notes);
        while (line < last && (end = strchr(line, '\n')) != NULL) {
            *end = 0;
            /* on stdout, as the game's own test lines are: a line on stderr can land in the middle of one of them */
            printf("%s\n", line);
            fflush(stdout);
            line = end + 1;
        }
    }
    return phase == 2;
}

const RemasterMesh *remaster_hero_mesh(int hero) {
    int i = hero - 1;

    if (i < 0 || i >= MAX_HEROES || !remaster_models_ready()) {
        return NULL;
    }
    return Meshes[i].ntri > 0 ? &Meshes[i] : NULL;
}

const char *remaster_hero_source(int hero) {
    return hero >= 1 && hero <= MAX_HEROES && Source[hero - 1] != NULL ? Source[hero - 1] : "none";
}

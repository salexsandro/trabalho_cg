#ifndef GLTF_LOADER_H
#define GLTF_LOADER_H

#include <GL/gl.h>
#include <GL/glu.h>
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <png.h>
#include <jpeglib.h>

#ifndef GL_GENERATE_MIPMAP
#define GL_GENERATE_MIPMAP 0x8191
#endif

typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;

typedef struct {
    char *key;
    JsonValue *value;
} JsonMember;

struct JsonValue {
    JsonType type;
    union {
        int boolean;
        double number;
        char *string;
        struct {
            JsonValue **items;
            size_t count;
        } array;
        struct {
            JsonMember *members;
            size_t count;
        } object;
    } u;
};

static void json_free(JsonValue *v) {
    size_t i;
    if (!v) return;
    if (v->type == JSON_STRING) {
        free(v->u.string);
    } else if (v->type == JSON_ARRAY) {
        for (i = 0; i < v->u.array.count; i++) json_free(v->u.array.items[i]);
        free(v->u.array.items);
    } else if (v->type == JSON_OBJECT) {
        for (i = 0; i < v->u.object.count; i++) {
            free(v->u.object.members[i].key);
            json_free(v->u.object.members[i].value);
        }
        free(v->u.object.members);
    }
    free(v);
}

static void json_skip_ws(const char **p) {
    while (**p && (**p == ' ' || **p == '\t' || **p == '\n' || **p == '\r')) (*p)++;
}

static JsonValue *json_parse_value(const char **p);

static char *json_parse_raw_string(const char **p) {
    size_t cap = 64, len = 0;
    char *buf;
    if (**p != '"') return NULL;
    (*p)++;
    buf = (char *)malloc(cap);
    if (!buf) return NULL;
    while (**p && **p != '"') {
        char c = *(*p)++;
        if (c == '\\' && **p) {
            char esc = *(*p)++;
            switch (esc) {
                case '"':  c = '"';  break;
                case '\\': c = '\\'; break;
                case '/':  c = '/';  break;
                case 'b':  c = '\b'; break;
                case 'f':  c = '\f'; break;
                case 'n':  c = '\n'; break;
                case 'r':  c = '\r'; break;
                case 't':  c = '\t'; break;
                case 'u': {
                    unsigned int code = 0;
                    int k;
                    for (k = 0; k < 4 && **p; k++) {
                        char h = *(*p)++;
                        code <<= 4;
                        if (h >= '0' && h <= '9') code |= (unsigned int)(h - '0');
                        else if (h >= 'a' && h <= 'f') code |= (unsigned int)(h - 'a' + 10);
                        else if (h >= 'A' && h <= 'F') code |= (unsigned int)(h - 'A' + 10);
                    }
                    c = (code < 128) ? (char)code : '?';
                    break;
                }
                default: c = esc; break;
            }
        }
        if (len + 2 >= cap) {
            cap *= 2;
            buf = (char *)realloc(buf, cap);
            if (!buf) return NULL;
        }
        buf[len++] = c;
    }
    if (**p == '"') (*p)++;
    buf[len] = '\0';
    return buf;
}

static JsonValue *json_parse_array(const char **p) {
    JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
    size_t cap = 8;
    v->type = JSON_ARRAY;
    (*p)++; /* skip '[' */
    json_skip_ws(p);
    if (**p == ']') {
        (*p)++;
        return v;
    }
    v->u.array.items = (JsonValue **)malloc(cap * sizeof(JsonValue *));
    while (**p) {
        JsonValue *item = json_parse_value(p);
        if (!item) break;
        if (v->u.array.count >= cap) {
            cap *= 2;
            v->u.array.items = (JsonValue **)realloc(v->u.array.items, cap * sizeof(JsonValue *));
        }
        v->u.array.items[v->u.array.count++] = item;
        json_skip_ws(p);
        if (**p == ',') {
            (*p)++;
            json_skip_ws(p);
        } else if (**p == ']') {
            (*p)++;
            break;
        } else {
            break;
        }
    }
    return v;
}

static JsonValue *json_parse_object(const char **p) {
    JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
    size_t cap = 8;
    v->type = JSON_OBJECT;
    (*p)++; /* skip '{' */
    json_skip_ws(p);
    if (**p == '}') {
        (*p)++;
        return v;
    }
    v->u.object.members = (JsonMember *)malloc(cap * sizeof(JsonMember));
    while (**p) {
        char *key;
        JsonValue *val;
        json_skip_ws(p);
        key = json_parse_raw_string(p);
        if (!key) break;
        json_skip_ws(p);
        if (**p == ':') (*p)++;
        val = json_parse_value(p);
        if (!val) {
            free(key);
            break;
        }
        if (v->u.object.count >= cap) {
            cap *= 2;
            v->u.object.members = (JsonMember *)realloc(v->u.object.members, cap * sizeof(JsonMember));
        }
        v->u.object.members[v->u.object.count].key = key;
        v->u.object.members[v->u.object.count].value = val;
        v->u.object.count++;
        json_skip_ws(p);
        if (**p == ',') {
            (*p)++;
        } else if (**p == '}') {
            (*p)++;
            break;
        } else {
            break;
        }
    }
    return v;
}

static JsonValue *json_parse_value(const char **p) {
    json_skip_ws(p);
    if (!**p) return NULL;
    if (**p == '{') return json_parse_object(p);
    if (**p == '[') return json_parse_array(p);
    if (**p == '"') {
        JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
        v->type = JSON_STRING;
        v->u.string = json_parse_raw_string(p);
        return v;
    }
    if (strncmp(*p, "true", 4) == 0) {
        JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
        v->type = JSON_BOOL;
        v->u.boolean = 1;
        *p += 4;
        return v;
    }
    if (strncmp(*p, "false", 5) == 0) {
        JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
        v->type = JSON_BOOL;
        v->u.boolean = 0;
        *p += 5;
        return v;
    }
    if (strncmp(*p, "null", 4) == 0) {
        JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
        v->type = JSON_NULL;
        *p += 4;
        return v;
    }
    if (**p == '-' || isdigit((unsigned char)**p)) {
        char *end = NULL;
        double num = strtod(*p, &end);
        JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
        v->type = JSON_NUMBER;
        v->u.number = num;
        *p = end;
        return v;
    }
    return NULL;
}

static const JsonValue *json_obj_get(const JsonValue *obj, const char *key) {
    size_t i;
    if (!obj || obj->type != JSON_OBJECT) return NULL;
    for (i = 0; i < obj->u.object.count; i++) {
        if (strcmp(obj->u.object.members[i].key, key) == 0) {
            return obj->u.object.members[i].value;
        }
    }
    return NULL;
}

static const JsonValue *json_arr_get(const JsonValue *arr, size_t idx) {
    if (!arr || arr->type != JSON_ARRAY || idx >= arr->u.array.count) return NULL;
    return arr->u.array.items[idx];
}

static double json_as_number(const JsonValue *v, double defval) {
    return (v && v->type == JSON_NUMBER) ? v->u.number : defval;
}

static int json_as_int(const JsonValue *v, int defval) {
    return (v && v->type == JSON_NUMBER) ? (int)v->u.number : defval;
}

static const char *json_as_string(const JsonValue *v) {
    return (v && v->type == JSON_STRING) ? v->u.string : NULL;
}

/* -------------------------------------------------------------------------- */
/* Image loading (PNG via libpng, JPEG via libjpeg)                           */
/* -------------------------------------------------------------------------- */

static unsigned char *gltf_load_png(const char *path, int *out_w, int *out_h, int *out_ch) {
    FILE *fp = fopen(path, "rb");
    png_structp png;
    png_infop info;
    png_uint_32 width, height;
    int bit_depth, color_type;
    unsigned char *data;
    png_bytep *rows;
    png_uint_32 y;

    if (!fp) return NULL;

    png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) { fclose(fp); return NULL; }
    info = png_create_info_struct(png);
    if (!info) {
        png_destroy_read_struct(&png, NULL, NULL);
        fclose(fp);
        return NULL;
    }
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, NULL);
        fclose(fp);
        return NULL;
    }

    png_init_io(png, fp);
    png_read_info(png, info);

    width = png_get_image_width(png, info);
    height = png_get_image_height(png, info);
    bit_depth = png_get_bit_depth(png, info);
    color_type = png_get_color_type(png, info);

    if (bit_depth == 16) png_set_strip_16(png);
    if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);
    if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
        png_set_gray_to_rgb(png);
    }
    if (color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY ||
        color_type == PNG_COLOR_TYPE_PALETTE) {
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    }

    png_read_update_info(png, info);

    data = (unsigned char *)malloc((size_t)width * (size_t)height * 4);
    rows = (png_bytep *)malloc((size_t)height * sizeof(png_bytep));
    if (!data || !rows) {
        free(data);
        free(rows);
        png_destroy_read_struct(&png, &info, NULL);
        fclose(fp);
        return NULL;
    }
    for (y = 0; y < height; y++) {
        rows[y] = data + (size_t)y * (size_t)width * 4;
    }
    png_read_image(png, rows);

    free(rows);
    png_destroy_read_struct(&png, &info, NULL);
    fclose(fp);

    *out_w = (int)width;
    *out_h = (int)height;
    *out_ch = 4;
    return data;
}

static unsigned char *gltf_load_jpeg(const char *path, int *out_w, int *out_h, int *out_ch) {
    FILE *fp = fopen(path, "rb");
    struct jpeg_decompress_struct cinfo;
    struct jpeg_error_mgr jerr;
    unsigned char *data;
    size_t row_stride;

    if (!fp) return NULL;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, fp);
    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);

    row_stride = (size_t)cinfo.output_width * (size_t)cinfo.output_components;
    data = (unsigned char *)malloc(row_stride * (size_t)cinfo.output_height);
    if (!data) {
        jpeg_destroy_decompress(&cinfo);
        fclose(fp);
        return NULL;
    }

    while (cinfo.output_scanline < cinfo.output_height) {
        unsigned char *rowptr = data + (size_t)cinfo.output_scanline * row_stride;
        jpeg_read_scanlines(&cinfo, &rowptr, 1);
    }

    *out_w = (int)cinfo.output_width;
    *out_h = (int)cinfo.output_height;
    *out_ch = (int)cinfo.output_components;

    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    fclose(fp);
    return data;
}

static GLuint gltf_load_texture_2d(const char *path) {
    int w = 0, h = 0, ch = 0;
    unsigned char *pixels = NULL;
    const char *ext = strrchr(path, '.');
    GLuint tex = 0;

    if (ext && (strcmp(ext, ".png") == 0 || strcmp(ext, ".PNG") == 0)) {
        pixels = gltf_load_png(path, &w, &h, &ch);
    } else {
        pixels = gltf_load_jpeg(path, &w, &h, &ch);
    }
    if (!pixels) {
        fprintf(stderr, "gltf_loader: falha ao carregar textura '%s'\n", path);
        return 0;
    }

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);

    glTexImage2D(GL_TEXTURE_2D, 0,
                 (ch == 4) ? GL_RGBA : GL_RGB,
                 w, h, 0,
                 (ch == 4) ? GL_RGBA : GL_RGB,
                 GL_UNSIGNED_BYTE, pixels);

    glBindTexture(GL_TEXTURE_2D, 0);
    free(pixels);
    return tex;
}

/* -------------------------------------------------------------------------- */
/* 4x4 Column-Major Matrix Helpers                                            */
/* -------------------------------------------------------------------------- */

static void mat4_identity(float m[16]) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void mat4_mul(float out[16], const float a[16], const float b[16]) {
    float r[16];
    int c, row, k;
    for (c = 0; c < 4; c++) {
        for (row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (k = 0; k < 4; k++) {
                sum += a[k * 4 + row] * b[c * 4 + k];
            }
            r[c * 4 + row] = sum;
        }
    }
    memcpy(out, r, 16 * sizeof(float));
}

static void mat4_from_node(const JsonValue *node, float out[16]) {
    const JsonValue *mat = json_obj_get(node, "matrix");
    if (mat && mat->type == JSON_ARRAY && mat->u.array.count == 16) {
        size_t i;
        for (i = 0; i < 16; i++) {
            out[i] = (float)json_as_number(json_arr_get(mat, i), 0.0);
        }
        return;
    }
    {
        float t[3] = {0.0f, 0.0f, 0.0f};
        float q[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        float s[3] = {1.0f, 1.0f, 1.0f};
        const JsonValue *jt = json_obj_get(node, "translation");
        const JsonValue *jr = json_obj_get(node, "rotation");
        const JsonValue *js = json_obj_get(node, "scale");
        float x, y, z, w, xx, yy, zz, xy, xz, yz, wx, wy, wz;

        if (jt && jt->type == JSON_ARRAY && jt->u.array.count == 3) {
            t[0] = (float)json_as_number(json_arr_get(jt, 0), 0.0);
            t[1] = (float)json_as_number(json_arr_get(jt, 1), 0.0);
            t[2] = (float)json_as_number(json_arr_get(jt, 2), 0.0);
        }
        if (jr && jr->type == JSON_ARRAY && jr->u.array.count == 4) {
            q[0] = (float)json_as_number(json_arr_get(jr, 0), 0.0);
            q[1] = (float)json_as_number(json_arr_get(jr, 1), 0.0);
            q[2] = (float)json_as_number(json_arr_get(jr, 2), 0.0);
            q[3] = (float)json_as_number(json_arr_get(jr, 3), 1.0);
        }
        if (js && js->type == JSON_ARRAY && js->u.array.count == 3) {
            s[0] = (float)json_as_number(json_arr_get(js, 0), 1.0);
            s[1] = (float)json_as_number(json_arr_get(js, 1), 1.0);
            s[2] = (float)json_as_number(json_arr_get(js, 2), 1.0);
        }

        x = q[0]; y = q[1]; z = q[2]; w = q[3];
        xx = x * x; yy = y * y; zz = z * z;
        xy = x * y; xz = x * z; yz = y * z;
        wx = w * x; wy = w * y; wz = w * z;

        out[0]  = (1.0f - 2.0f * (yy + zz)) * s[0];
        out[1]  = (2.0f * (xy + wz)) * s[0];
        out[2]  = (2.0f * (xz - wy)) * s[0];
        out[3]  = 0.0f;

        out[4]  = (2.0f * (xy - wz)) * s[1];
        out[5]  = (1.0f - 2.0f * (xx + zz)) * s[1];
        out[6]  = (2.0f * (yz + wx)) * s[1];
        out[7]  = 0.0f;

        out[8]  = (2.0f * (xz + wy)) * s[2];
        out[9]  = (2.0f * (yz - wx)) * s[2];
        out[10] = (1.0f - 2.0f * (xx + yy)) * s[2];
        out[11] = 0.0f;

        out[12] = t[0];
        out[13] = t[1];
        out[14] = t[2];
        out[15] = 1.0f;
    }
}

/* Compute normal matrix (inverse-transpose of upper-left 3x3 of M) */
static void mat3_normal_from_mat4(const float m[16], float n[9]) {
    float a00 = m[0], a01 = m[4], a02 = m[8];
    float a10 = m[1], a11 = m[5], a12 = m[9];
    float a20 = m[2], a21 = m[6], a22 = m[10];

    float c00 =  (a11 * a22 - a12 * a21);
    float c01 = -(a10 * a22 - a12 * a20);
    float c02 =  (a10 * a21 - a11 * a20);

    float c10 = -(a01 * a22 - a02 * a21);
    float c11 =  (a00 * a22 - a02 * a20);
    float c12 = -(a00 * a21 - a01 * a20);

    float c20 =  (a01 * a12 - a02 * a11);
    float c21 = -(a00 * a12 - a02 * a10);
    float c22 =  (a00 * a11 - a01 * a10);

    float det = a00 * c00 + a01 * c01 + a02 * c02;
    if (fabsf(det) < 1e-12f) {
        n[0] = 1; n[1] = 0; n[2] = 0;
        n[3] = 0; n[4] = 1; n[5] = 0;
        n[6] = 0; n[7] = 0; n[8] = 1;
        return;
    }
    {
        float inv = 1.0f / det;
        /* Stored row-major for direct multiplication with normal vector */
        n[0] = c00 * inv; n[1] = c01 * inv; n[2] = c02 * inv;
        n[3] = c10 * inv; n[4] = c11 * inv; n[5] = c12 * inv;
        n[6] = c20 * inv; n[7] = c21 * inv; n[8] = c22 * inv;
    }
}

/* -------------------------------------------------------------------------- */
/* glTF Model Structures                                                      */
/* -------------------------------------------------------------------------- */

typedef struct {
    float *positions;   /* 3 floats per vertex (world-space pre-transformed) */
    float *normals;     /* 3 floats per vertex */
    float *texcoords;   /* 2 floats per vertex (may be NULL) */
    unsigned int *indices;
    size_t vertex_count;
    size_t index_count;
    GLuint texture_id;
    float base_color[4];
} GltfPrimitive;

typedef struct {
    GltfPrimitive *primitives;
    size_t primitive_count;
    size_t primitive_cap;
    GLuint *textures;
    size_t texture_count;
    float bbox_min[3];
    float bbox_max[3];
    int loaded;
} GltfModel;

static unsigned char *gltf_read_file_bytes(const char *path, size_t *out_size) {
    FILE *fp = fopen(path, "rb");
    long sz;
    unsigned char *buf;
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0) { fclose(fp); return NULL; }
    buf = (unsigned char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(fp); return NULL; }
    if (fread(buf, 1, (size_t)sz, fp) != (size_t)sz) {
        free(buf);
        fclose(fp);
        return NULL;
    }
    buf[sz] = '\0';
    fclose(fp);
    if (out_size) *out_size = (size_t)sz;
    return buf;
}

static void gltf_get_accessor_view(const JsonValue *root, int acc_idx,
                                   unsigned char **buffers,
                                   const unsigned char **out_ptr,
                                   size_t *out_count,
                                   size_t *out_stride,
                                   int *out_comp_type) {
    const JsonValue *accs = json_obj_get(root, "accessors");
    const JsonValue *bvs  = json_obj_get(root, "bufferViews");
    const JsonValue *acc  = json_arr_get(accs, (size_t)acc_idx);
    int bv_idx = json_as_int(json_obj_get(acc, "bufferView"), -1);
    const JsonValue *bv   = json_arr_get(bvs, (size_t)bv_idx);
    int buf_idx = json_as_int(json_obj_get(bv, "buffer"), 0);
    size_t bv_off  = (size_t)json_as_int(json_obj_get(bv, "byteOffset"), 0);
    size_t acc_off = (size_t)json_as_int(json_obj_get(acc, "byteOffset"), 0);
    size_t stride  = (size_t)json_as_int(json_obj_get(bv, "byteStride"), 0);
    int comp_type  = json_as_int(json_obj_get(acc, "componentType"), 5126);
    const char *type_str = json_as_string(json_obj_get(acc, "type"));
    size_t elem_size = 4;
    size_t comps = 1;

    if (comp_type == 5121 || comp_type == 5120) elem_size = 1;
    else if (comp_type == 5123 || comp_type == 5122) elem_size = 2;
    else elem_size = 4;

    if (type_str) {
        if (strcmp(type_str, "VEC2") == 0) comps = 2;
        else if (strcmp(type_str, "VEC3") == 0) comps = 3;
        else if (strcmp(type_str, "VEC4") == 0) comps = 4;
    }
    if (stride == 0) stride = elem_size * comps;

    *out_ptr = buffers[buf_idx] + bv_off + acc_off;
    *out_count = (size_t)json_as_int(json_obj_get(acc, "count"), 0);
    *out_stride = stride;
    if (out_comp_type) *out_comp_type = comp_type;
}

static void gltf_append_mesh_node(GltfModel *model,
                                  const JsonValue *root,
                                  unsigned char **buffers,
                                  const GLuint *mat_textures,
                                  const float (*mat_colors)[4],
                                  int mesh_idx,
                                  const float world_mat[16]) {
    const JsonValue *meshes = json_obj_get(root, "meshes");
    const JsonValue *mesh = json_arr_get(meshes, (size_t)mesh_idx);
    const JsonValue *prims = json_obj_get(mesh, "primitives");
    float nmat[9];
    size_t p;

    if (!prims || prims->type != JSON_ARRAY) return;
    mat3_normal_from_mat4(world_mat, nmat);

    for (p = 0; p < prims->u.array.count; p++) {
        const JsonValue *pr = json_arr_get(prims, p);
        const JsonValue *attrs = json_obj_get(pr, "attributes");
        int pos_idx = json_as_int(json_obj_get(attrs, "POSITION"), -1);
        int norm_idx = json_as_int(json_obj_get(attrs, "NORMAL"), -1);
        int uv_idx = json_as_int(json_obj_get(attrs, "TEXCOORD_0"), -1);
        int ind_idx = json_as_int(json_obj_get(pr, "indices"), -1);
        int mat_idx = json_as_int(json_obj_get(pr, "material"), -1);
        const unsigned char *pos_ptr = NULL, *norm_ptr = NULL, *uv_ptr = NULL;
        size_t vcount = 0, pos_stride = 0, norm_stride = 0, uv_stride = 0;
        size_t dummy_cnt = 0;
        GltfPrimitive gp;
        size_t i;

        if (pos_idx < 0) continue;
        memset(&gp, 0, sizeof(gp));

        gltf_get_accessor_view(root, pos_idx, buffers, &pos_ptr, &vcount, &pos_stride, NULL);
        if (norm_idx >= 0) {
            gltf_get_accessor_view(root, norm_idx, buffers, &norm_ptr, &dummy_cnt, &norm_stride, NULL);
        }
        if (uv_idx >= 0) {
            gltf_get_accessor_view(root, uv_idx, buffers, &uv_ptr, &dummy_cnt, &uv_stride, NULL);
        }

        gp.vertex_count = vcount;
        gp.positions = (float *)malloc(vcount * 3 * sizeof(float));
        gp.normals = (float *)malloc(vcount * 3 * sizeof(float));
        if (uv_ptr) gp.texcoords = (float *)malloc(vcount * 2 * sizeof(float));

        for (i = 0; i < vcount; i++) {
            const float *vp = (const float *)(pos_ptr + i * pos_stride);
            float vx = world_mat[0] * vp[0] + world_mat[4] * vp[1] + world_mat[8]  * vp[2] + world_mat[12];
            float vy = world_mat[1] * vp[0] + world_mat[5] * vp[1] + world_mat[9]  * vp[2] + world_mat[13];
            float vz = world_mat[2] * vp[0] + world_mat[6] * vp[1] + world_mat[10] * vp[2] + world_mat[14];
            gp.positions[i * 3 + 0] = vx;
            gp.positions[i * 3 + 1] = vy;
            gp.positions[i * 3 + 2] = vz;

            if (vx < model->bbox_min[0]) model->bbox_min[0] = vx;
            if (vy < model->bbox_min[1]) model->bbox_min[1] = vy;
            if (vz < model->bbox_min[2]) model->bbox_min[2] = vz;
            if (vx > model->bbox_max[0]) model->bbox_max[0] = vx;
            if (vy > model->bbox_max[1]) model->bbox_max[1] = vy;
            if (vz > model->bbox_max[2]) model->bbox_max[2] = vz;

            if (norm_ptr) {
                const float *np = (const float *)(norm_ptr + i * norm_stride);
                float nx = nmat[0] * np[0] + nmat[1] * np[1] + nmat[2] * np[2];
                float ny = nmat[3] * np[0] + nmat[4] * np[1] + nmat[5] * np[2];
                float nz = nmat[6] * np[0] + nmat[7] * np[1] + nmat[8] * np[2];
                float len = sqrtf(nx * nx + ny * ny + nz * nz);
                if (len > 1e-8f) { nx /= len; ny /= len; nz /= len; }
                gp.normals[i * 3 + 0] = nx;
                gp.normals[i * 3 + 1] = ny;
                gp.normals[i * 3 + 2] = nz;
            } else {
                gp.normals[i * 3 + 0] = 0.0f;
                gp.normals[i * 3 + 1] = 1.0f;
                gp.normals[i * 3 + 2] = 0.0f;
            }

            if (uv_ptr) {
                const float *tp = (const float *)(uv_ptr + i * uv_stride);
                gp.texcoords[i * 2 + 0] = tp[0];
                gp.texcoords[i * 2 + 1] = tp[1];
            }
        }

        if (ind_idx >= 0) {
            const unsigned char *ind_ptr = NULL;
            size_t icount = 0, istride = 0;
            int icomp = 5125;
            gltf_get_accessor_view(root, ind_idx, buffers, &ind_ptr, &icount, &istride, &icomp);
            gp.index_count = icount;
            gp.indices = (unsigned int *)malloc(icount * sizeof(unsigned int));
            for (i = 0; i < icount; i++) {
                const unsigned char *elem = ind_ptr + i * istride;
                if (icomp == 5125) gp.indices[i] = *(const uint32_t *)elem;
                else if (icomp == 5123) gp.indices[i] = *(const uint16_t *)elem;
                else gp.indices[i] = *(const uint8_t *)elem;
            }
        } else {
            gp.index_count = vcount;
            gp.indices = (unsigned int *)malloc(vcount * sizeof(unsigned int));
            for (i = 0; i < vcount; i++) gp.indices[i] = (unsigned int)i;
        }

        gp.base_color[0] = 1.0f;
        gp.base_color[1] = 1.0f;
        gp.base_color[2] = 1.0f;
        gp.base_color[3] = 1.0f;
        if (mat_idx >= 0) {
            gp.texture_id = mat_textures[mat_idx];
            memcpy(gp.base_color, mat_colors[mat_idx], 4 * sizeof(float));
        }

        if (model->primitive_count >= model->primitive_cap) {
            model->primitive_cap = model->primitive_cap ? model->primitive_cap * 2 : 8;
            model->primitives = (GltfPrimitive *)realloc(
                model->primitives, model->primitive_cap * sizeof(GltfPrimitive));
        }
        model->primitives[model->primitive_count++] = gp;
    }
}

static void gltf_walk_node(GltfModel *model,
                           const JsonValue *root,
                           unsigned char **buffers,
                           const GLuint *mat_textures,
                           const float (*mat_colors)[4],
                           int node_idx,
                           const float parent_mat[16]) {
    const JsonValue *nodes = json_obj_get(root, "nodes");
    const JsonValue *node = json_arr_get(nodes, (size_t)node_idx);
    const JsonValue *children;
    float local_mat[16], world_mat[16];
    int mesh_idx;

    if (!node) return;
    mat4_from_node(node, local_mat);
    mat4_mul(world_mat, parent_mat, local_mat);

    mesh_idx = json_as_int(json_obj_get(node, "mesh"), -1);
    if (mesh_idx >= 0) {
        gltf_append_mesh_node(model, root, buffers, mat_textures, mat_colors, mesh_idx, world_mat);
    }

    children = json_obj_get(node, "children");
    if (children && children->type == JSON_ARRAY) {
        size_t i;
        for (i = 0; i < children->u.array.count; i++) {
            int ch = json_as_int(json_arr_get(children, i), -1);
            if (ch >= 0) {
                gltf_walk_node(model, root, buffers, mat_textures, mat_colors, ch, world_mat);
            }
        }
    }
}

static int gltf_load_model(const char *gltf_path, GltfModel *model) {
    unsigned char *json_bytes = NULL;
    const char *cursor;
    JsonValue *root = NULL;
    char dir[512];
    const char *slash;
    const JsonValue *jbufs, *jmats, *jtexs, *jimgs, *jscenes, *jscene, *jroots;
    unsigned char **buffers = NULL;
    size_t buf_count = 0, mat_count = 0, i;
    GLuint *mat_textures = NULL;
    float (*mat_colors)[4] = NULL;
    float ident[16];

    memset(model, 0, sizeof(*model));
    model->bbox_min[0] = model->bbox_min[1] = model->bbox_min[2] =  1e30f;
    model->bbox_max[0] = model->bbox_max[1] = model->bbox_max[2] = -1e30f;

    json_bytes = gltf_read_file_bytes(gltf_path, NULL);
    if (!json_bytes) {
        fprintf(stderr, "gltf_loader: nao foi possivel abrir '%s'\n", gltf_path);
        return 0;
    }

    cursor = (const char *)json_bytes;
    root = json_parse_value(&cursor);
    free(json_bytes);
    if (!root || root->type != JSON_OBJECT) {
        fprintf(stderr, "gltf_loader: JSON invalido em '%s'\n", gltf_path);
        json_free(root);
        return 0;
    }

    /* Extract directory of gltf_path */
    slash = strrchr(gltf_path, '/');
    if (slash) {
        size_t dlen = (size_t)(slash - gltf_path);
        if (dlen >= sizeof(dir)) dlen = sizeof(dir) - 1;
        memcpy(dir, gltf_path, dlen);
        dir[dlen] = '\0';
    } else {
        strcpy(dir, ".");
    }

    /* Load binary buffers */
    jbufs = json_obj_get(root, "buffers");
    if (jbufs && jbufs->type == JSON_ARRAY) {
        buf_count = jbufs->u.array.count;
        buffers = (unsigned char **)calloc(buf_count, sizeof(unsigned char *));
        for (i = 0; i < buf_count; i++) {
            const char *uri = json_as_string(json_obj_get(json_arr_get(jbufs, i), "uri"));
            char full[1024];
            if (!uri) continue;
            snprintf(full, sizeof(full), "%s/%s", dir, uri);
            buffers[i] = gltf_read_file_bytes(full, NULL);
            if (!buffers[i]) {
                fprintf(stderr, "gltf_loader: falha ao ler buffer '%s'\n", full);
            }
        }
    }

    /* Load only textures actually referenced as baseColor / diffuse */
    jmats = json_obj_get(root, "materials");
    jtexs = json_obj_get(root, "textures");
    jimgs = json_obj_get(root, "images");
    if (jmats && jmats->type == JSON_ARRAY) {
        mat_count = jmats->u.array.count;
        mat_textures = (GLuint *)calloc(mat_count, sizeof(GLuint));
        mat_colors = (float (*)[4])calloc(mat_count, sizeof(float[4]));
        model->textures = (GLuint *)calloc(mat_count, sizeof(GLuint));

        for (i = 0; i < mat_count; i++) {
            const JsonValue *m = json_arr_get(jmats, i);
            const JsonValue *pbr = json_obj_get(m, "pbrMetallicRoughness");
            const JsonValue *ext = json_obj_get(m, "extensions");
            const JsonValue *sg  = ext ? json_obj_get(ext, "KHR_materials_pbrSpecularGlossiness") : NULL;
            const JsonValue *tex_info = NULL;
            const JsonValue *color_arr = NULL;

            mat_colors[i][0] = 1.0f;
            mat_colors[i][1] = 1.0f;
            mat_colors[i][2] = 1.0f;
            mat_colors[i][3] = 1.0f;

            if (pbr) {
                tex_info = json_obj_get(pbr, "baseColorTexture");
                color_arr = json_obj_get(pbr, "baseColorFactor");
            }
            if (!tex_info && sg) {
                tex_info = json_obj_get(sg, "diffuseTexture");
            }
            if (!color_arr && sg) {
                color_arr = json_obj_get(sg, "diffuseFactor");
            }

            if (color_arr && color_arr->type == JSON_ARRAY && color_arr->u.array.count >= 3) {
                mat_colors[i][0] = (float)json_as_number(json_arr_get(color_arr, 0), 1.0);
                mat_colors[i][1] = (float)json_as_number(json_arr_get(color_arr, 1), 1.0);
                mat_colors[i][2] = (float)json_as_number(json_arr_get(color_arr, 2), 1.0);
                mat_colors[i][3] = (color_arr->u.array.count >= 4)
                    ? (float)json_as_number(json_arr_get(color_arr, 3), 1.0) : 1.0f;
            }

            if (tex_info && jtexs && jimgs) {
                int tex_idx = json_as_int(json_obj_get(tex_info, "index"), -1);
                const JsonValue *t = json_arr_get(jtexs, (size_t)tex_idx);
                int img_idx = json_as_int(json_obj_get(t, "source"), -1);
                const JsonValue *im = json_arr_get(jimgs, (size_t)img_idx);
                const char *uri = json_as_string(json_obj_get(im, "uri"));
                if (uri) {
                    char full[1024];
                    GLuint tid;
                    snprintf(full, sizeof(full), "%s/%s", dir, uri);
                    tid = gltf_load_texture_2d(full);
                    mat_textures[i] = tid;
                    if (tid != 0) {
                        model->textures[model->texture_count++] = tid;
                    }
                }
            }
        }
    }

    /* Traverse default scene */
    jscenes = json_obj_get(root, "scenes");
    jscene = json_arr_get(jscenes, (size_t)json_as_int(json_obj_get(root, "scene"), 0));
    jroots = json_obj_get(jscene, "nodes");
    mat4_identity(ident);
    if (jroots && jroots->type == JSON_ARRAY) {
        for (i = 0; i < jroots->u.array.count; i++) {
            int rnode = json_as_int(json_arr_get(jroots, i), -1);
            if (rnode >= 0) {
                gltf_walk_node(model, root, buffers, mat_textures, mat_colors, rnode, ident);
            }
        }
    }

    for (i = 0; i < buf_count; i++) free(buffers[i]);
    free(buffers);
    free(mat_textures);
    free(mat_colors);
    json_free(root);

    model->loaded = (model->primitive_count > 0);
    return model->loaded;
}

static void gltf_draw_model(const GltfModel *model) {
    size_t i;
    if (!model || !model->loaded) return;

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);

    for (i = 0; i < model->primitive_count; i++) {
        const GltfPrimitive *pr = &model->primitives[i];
        glColor4fv(pr->base_color);

        if (pr->texture_id != 0 && pr->texcoords != NULL) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, pr->texture_id);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
            glEnableClientState(GL_TEXTURE_COORD_ARRAY);
            glTexCoordPointer(2, GL_FLOAT, 0, pr->texcoords);
        } else {
            glDisable(GL_TEXTURE_2D);
            glDisableClientState(GL_TEXTURE_COORD_ARRAY);
        }

        glVertexPointer(3, GL_FLOAT, 0, pr->positions);
        glNormalPointer(GL_FLOAT, 0, pr->normals);
        glDrawElements(GL_TRIANGLES, (GLsizei)pr->index_count, GL_UNSIGNED_INT, pr->indices);
    }

    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

static void gltf_free_model(GltfModel *model) {
    size_t i;
    if (!model) return;
    for (i = 0; i < model->primitive_count; i++) {
        free(model->primitives[i].positions);
        free(model->primitives[i].normals);
        free(model->primitives[i].texcoords);
        free(model->primitives[i].indices);
    }
    free(model->primitives);
    if (model->texture_count > 0 && model->textures) {
        glDeleteTextures((GLsizei)model->texture_count, model->textures);
    }
    free(model->textures);
    memset(model, 0, sizeof(*model));
}

#endif /* GLTF_LOADER_H */

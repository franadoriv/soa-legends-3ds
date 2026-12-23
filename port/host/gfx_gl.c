/* The rasterizer on the graphics card: the same triangles gfx_raster.c fills, drawn with OpenGL so
 * that the game runs at speed. Host code; see gfx.h and docs/port.md ("Running live").
 *
 * Everything up to the triangle is shared with the software rasterizer: the stream, the registers,
 * the vertex transform and lighting (gfx_fifo.c, gfx_draw.c) and the prepared state (gfx_state).
 * Here a fragment shader is generated for each texture environment the game sets up, with the
 * combiner in integer arithmetic as in gfx_raster.c, and the frame buffer is a texture the size of
 * the console's. The software rasterizer stays the reference: a frame of this one is checked against
 * it (docs/port.md).
 *
 * The frame buffer object is used upside down on purpose: its row 0 is the top row of the picture,
 * so that scissor boxes, copies and read-backs use the console's coordinates unchanged.
 *
 * Only the window and the creation of its context are system code (live.c on Windows, live_sdl.c on Linux;
 * live_gl.h is what they and this file ask of each other). Where there is no window there is nothing here. */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "live_gl.h"

#if defined(_WIN32) || defined(PORT_LIVE_SDL)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>

/* What the system's header (OpenGL 1.1) does not declare. */
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_VERTEX_SHADER 0x8B31
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_ARRAY_BUFFER 0x8892
#define GL_STREAM_DRAW 0x88E0
#define GL_FRAMEBUFFER 0x8D40
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_DEPTH_ATTACHMENT 0x8D00
#define GL_RENDERBUFFER 0x8D41
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TEXTURE0 0x84C0
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_MIRRORED_REPEAT 0x8370
#define GL_FUNC_ADD 0x8006
#ifndef GL_COLOR_LOGIC_OP
#define GL_COLOR_LOGIC_OP 0x0BF2
#endif
#ifndef GL_CLEAR
#define GL_CLEAR 0x1500 /* the sixteen operations follow in GXLogicOp's order */
#endif
#define GL_FUNC_REVERSE_SUBTRACT 0x800B
#define GL_RGBA8 0x8058
#define GL_FIRST_FUNCTIONS /* OpenGL 1.1's are in the system's library, which the program is linked with */

#else
/* The types and constants alone: the program is not linked with OpenGL, and asks for every function by its name. */
#include <GL/glcorearb.h>

#define GL_FIRST_FUNCTIONS \
    X(void, glBindTexture, (GLenum target, GLuint name)) \
    X(void, glBlendFunc, (GLenum from, GLenum to)) \
    X(void, glClear, (GLbitfield mask)) \
    X(void, glClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a)) \
    X(void, glClearDepth, (GLdouble depth)) \
    X(void, glColorMask, (GLboolean r, GLboolean g, GLboolean b, GLboolean a)) \
    X(void, glCullFace, (GLenum mode)) \
    X(void, glDepthFunc, (GLenum function)) \
    X(void, glDepthMask, (GLboolean write)) \
    X(void, glDisable, (GLenum what)) \
    X(void, glDrawArrays, (GLenum mode, GLint first, GLsizei count)) \
    X(void, glEnable, (GLenum what)) \
    X(void, glFrontFace, (GLenum mode)) \
    X(void, glGenTextures, (GLsizei count, GLuint *names)) \
    X(const GLubyte *, glGetString, (GLenum name)) \
    X(void, glLogicOp, (GLenum operation)) \
    X(void, glPixelStorei, (GLenum name, GLint value)) \
    X(void, glReadPixels, (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *data)) \
    X(void, glScissor, (GLint x, GLint y, GLsizei width, GLsizei height)) \
    X(void, glTexImage2D, (GLenum target, GLint level, GLint kept, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *data)) \
    X(void, glTexParameteri, (GLenum target, GLenum name, GLint value)) \
    X(void, glTexSubImage2D, (GLenum target, GLint level, GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, const void *data)) \
    X(void, glViewport, (GLint x, GLint y, GLsizei width, GLsizei height))
#endif

#define GL_FUNCTIONS \
    X(GLuint, glCreateShader, (GLenum type)) \
    X(void, glShaderSource, (GLuint shader, GLsizei count, const char *const *text, const GLint *length)) \
    X(void, glCompileShader, (GLuint shader)) \
    X(void, glGetShaderiv, (GLuint shader, GLenum name, GLint *value)) \
    X(void, glGetShaderInfoLog, (GLuint shader, GLsizei size, GLsizei *length, char *log)) \
    X(GLuint, glCreateProgram, (void)) \
    X(void, glAttachShader, (GLuint program, GLuint shader)) \
    X(void, glBindAttribLocation, (GLuint program, GLuint index, const char *name)) \
    X(void, glLinkProgram, (GLuint program)) \
    X(void, glGetProgramiv, (GLuint program, GLenum name, GLint *value)) \
    X(void, glGetProgramInfoLog, (GLuint program, GLsizei size, GLsizei *length, char *log)) \
    X(void, glUseProgram, (GLuint program)) \
    X(GLint, glGetUniformLocation, (GLuint program, const char *name)) \
    X(void, glUniform1iv, (GLint location, GLsizei count, const GLint *value)) \
    X(void, glUniform2i, (GLint location, GLint a, GLint b)) \
    X(void, glUniform4iv, (GLint location, GLsizei count, const GLint *value)) \
    X(void, glUniform2fv, (GLint location, GLsizei count, const GLfloat *value)) \
    X(void, glUniform3f, (GLint location, GLfloat a, GLfloat b, GLfloat c)) \
    X(void, glUniform4f, (GLint location, GLfloat a, GLfloat b, GLfloat c, GLfloat d)) \
    X(void, glEnableVertexAttribArray, (GLuint index)) \
    X(void, glVertexAttribPointer, (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *offset)) \
    X(void, glGenBuffers, (GLsizei count, GLuint *names)) \
    X(void, glBindBuffer, (GLenum target, GLuint name)) \
    X(void, glBufferData, (GLenum target, ptrdiff_t size, const void *data, GLenum usage)) \
    X(void, glGenFramebuffers, (GLsizei count, GLuint *names)) \
    X(void, glBindFramebuffer, (GLenum target, GLuint name)) \
    X(void, glFramebufferTexture2D, (GLenum target, GLenum attachment, GLenum kind, GLuint texture, GLint level)) \
    X(void, glGenRenderbuffers, (GLsizei count, GLuint *names)) \
    X(void, glBindRenderbuffer, (GLenum target, GLuint name)) \
    X(void, glRenderbufferStorage, (GLenum target, GLenum format, GLsizei width, GLsizei height)) \
    X(void, glFramebufferRenderbuffer, (GLenum target, GLenum attachment, GLenum kind, GLuint name)) \
    X(GLenum, glCheckFramebufferStatus, (GLenum target)) \
    X(void, glBlitFramebuffer, (GLint sx0, GLint sy0, GLint sx1, GLint sy1, GLint dx0, GLint dy0, GLint dx1, GLint dy1, GLbitfield mask, GLenum filter)) \
    X(void, glBlendEquation, (GLenum mode)) \
    X(void, glActiveTexture, (GLenum unit))

#define X(result, name, arguments) static result (APIENTRY *name) arguments;
GL_FIRST_FUNCTIONS
GL_FUNCTIONS
#undef X

#define BATCH_LIMIT 30000 /* vertices */
#define PROGRAM_LIMIT 256
#define KEY_LIMIT (8 + 16 * sizeof(GfxStage))
#define BOTTOM_WIDTH 320
#define BOTTOM_HEIGHT 240

typedef struct Program {
    uint8_t key[KEY_LIMIT];
    GLuint name;
    GLint reg, konst, alpha_ref, scale, fog, fog_color, view_scale, view_offset;
} Program;

static GfxVertex batch[BATCH_LIMIT];
static int batch_count;
/* SOAL_TRACE=time: seconds spent in each part since the last report, and how often. */
static double spent[4];
static unsigned times[4];
enum { IN_STATE, IN_DRAW, IN_READ, IN_PRESENT };
static Program programs[PROGRAM_LIMIT];
static int program_count;
static GLuint frame_buffer, frame_color, frame_depth, vertex_buffer;
/* What the window shows: a copy of the last frame presented, since the game draws the next one over it, and the bottom
 * screen's picture; both with the top row first. */
static GLuint top_buffer, top_color, bottom_buffer, bottom_color;
static int top_width, top_height;
static char source[60000];
static size_t source_length;

/* -- shaders ---------------------------------------------------------------------------------------- */

static void emit(const char *format, ...)
{
    va_list arguments;

    va_start(arguments, format);
    source_length += (size_t)vsnprintf(source + source_length, sizeof source - source_length, format, arguments);
    va_end(arguments);
    if (source_length >= sizeof source) port_fatal("GL: a shader longer than %u bytes", (unsigned)sizeof source);
}

static GLuint compile(GLenum kind, const char *text)
{
    GLuint shader = glCreateShader(kind);
    GLint ok = 0;

    glShaderSource(shader, 1, &text, NULL);
    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2000] = "";
        glGetShaderInfoLog(shader, sizeof log, NULL, log);
        fprintf(stderr, "%s\n", text);
        port_fatal("GL: a shader does not compile: %s", log);
    }
    return shader;
}

static const char vertex_shader[] =
    "#version 420 compatibility\n"
    "in vec4 a_position; in vec4 a_color0; in vec4 a_color1;\n"
    "in vec3 a_tex0; in vec3 a_tex1; in vec3 a_tex2; in vec3 a_tex3;\n"
    "in vec3 a_tex4; in vec3 a_tex5; in vec3 a_tex6; in vec3 a_tex7;\n"
    "uniform vec3 u_view_scale; uniform vec3 u_view_offset;\n"
    "out vec4 v_color0; out vec4 v_color1;\n"
    "out vec3 v_tex0; out vec3 v_tex1; out vec3 v_tex2; out vec3 v_tex3;\n"
    "out vec3 v_tex4; out vec3 v_tex5; out vec3 v_tex6; out vec3 v_tex7;\n"
    "void main() {\n"
    /* The console's viewport (GXSetViewport) to pixels of the 640x528 frame buffer, then to GL's
     * clip space over that whole buffer; depth 0..2^24 to GL's -1..1. Everything times w. */
    "    float w = a_position.w;\n"
    "    vec3 p = u_view_scale * a_position.xyz + u_view_offset * w;\n"
    "    gl_Position = vec4(p.x / 320.0 - w, p.y / 264.0 - w, p.z / 8388608.0 - w, w);\n"
    "    v_color0 = a_color0; v_color1 = a_color1;\n"
    "    v_tex0 = a_tex0; v_tex1 = a_tex1; v_tex2 = a_tex2; v_tex3 = a_tex3;\n"
    "    v_tex4 = a_tex4; v_tex5 = a_tex5; v_tex6 = a_tex6; v_tex7 = a_tex7;\n"
    "}\n";

static void swizzle(const uint8_t table[4], char out[5])
{
    int k;

    for (k = 0; k < 4; k++) out[k] = "rgba"[table[k] & 3];
    out[4] = '\0';
}

static void emit_konstant(const GfxStage *stage)
{
    static const int fraction[8] = {255, 223, 191, 159, 128, 96, 64, 32};
    unsigned c = stage->konst_color, a = stage->konst_alpha;

    emit("    konst = ivec4(");
    if (c < 8) emit("ivec3(%d)", fraction[c]);
    else if (c < 12) emit("ivec3(0)");
    else if (c < 16) emit("u_konst[%u].rgb", c - 12);
    else emit("ivec3(u_konst[%u][%u])", c & 3, (c - 16) >> 2);
    if (a < 8) emit(", %d);\n", fraction[a]);
    else if (a < 16) emit(", 0);\n");
    else emit(", u_konst[%u][%u]);\n", a & 3, (a - 16) >> 2);
}

/* The fragment shader of the current texture environment: gfx_raster.c's environment(), as text. */
static void emit_fragment_shader(void)
{
    static const char *const color_input[16] = {
        "prev.rgb", "prev.aaa", "c0.rgb", "c0.aaa", "c1.rgb", "c1.aaa", "c2.rgb", "c2.aaa",
        "tex.rgb", "tex.aaa", "ras.rgb", "ras.aaa", "ivec3(255)", "ivec3(128)", "konst.rgb", "ivec3(0)"};
    static const char *const alpha_input[8] = {"prev.a", "c0.a", "c1.a", "c2.a", "tex.a", "ras.a", "konst.a", "0"};
    static const char *const reg[4] = {"prev", "c0", "c1", "c2"};
    static const char *const bias[3] = {"0", "128", "-128"};
    static const char *const test[8] = {"false", "alpha < %s", "alpha == %s", "alpha <= %s", "alpha > %s",
                                        "alpha != %s", "alpha >= %s", "true"};
    static const char *const logic[4] = {"&&", "||", "!=", "=="};
    const GfxState *state = &gfx_state;
    const GfxStage *stage = state->stage;
    char first[40], second[40];
    unsigned i;

    source_length = 0;
    emit("#version 420 compatibility\n");
    if (state->depth_early) emit("layout(early_fragment_tests) in;\n"); /* GXSetZCompLoc: depth before texturing */
    emit("uniform ivec4 u_reg[4]; uniform ivec4 u_konst[4]; uniform ivec2 u_alpha_ref;\n"
         "uniform sampler2D u_tex[8]; uniform vec2 u_scale[16];\n"
         "uniform vec4 u_fog; uniform vec3 u_fog_color;\n"
         "in vec4 v_color0; in vec4 v_color1;\n"
         "in vec3 v_tex0; in vec3 v_tex1; in vec3 v_tex2; in vec3 v_tex3;\n"
         "in vec3 v_tex4; in vec3 v_tex5; in vec3 v_tex6; in vec3 v_tex7;\n"
         "out vec4 o_color;\n"
         "void main() {\n"
         "    ivec4 prev = u_reg[0], c0 = u_reg[1], c1 = u_reg[2], c2 = u_reg[3], tex, ras, konst;\n"
         "    ivec3 a, b, c, d, mixed, rgb; int aa, ab, ac, ad, alpha; bool pass;\n");
    for (i = 0; i < state->stage_count; i++, stage++) {
        char swap[5];
        emit("    /* stage %u */\n", i);
        if (stage->tex_enable && state->map[stage->tex_map].texture) {
            swizzle(stage->tex_swap, swap);
            emit("    tex = ivec4(texture(u_tex[%u], v_tex%u.xy / (v_tex%u.z != 0.0 ? v_tex%u.z : 1.0) * u_scale[%u]) "
                 "* 255.0 + 0.5).%s;\n", stage->tex_map, stage->tex_coord, stage->tex_coord, stage->tex_coord, i, swap);
        } else {
            emit("    tex = ivec4(255);\n");
        }
        if (stage->ras_channel < 2) {
            swizzle(stage->ras_swap, swap);
            emit("    ras = ivec4(clamp(v_color%u, 0.0, 255.0) + 0.5).%s;\n", stage->ras_channel, swap);
        } else {
            emit("    ras = ivec4(0);\n");
        }
        emit_konstant(stage);
        emit("    a = %s & 255; b = %s & 255; c = %s & 255; d = %s;\n", color_input[stage->color_in[0]],
             color_input[stage->color_in[1]], color_input[stage->color_in[2]], color_input[stage->color_in[3]]);
        emit("    aa = %s; ab = %s; ac = %s; ad = %s;\n", alpha_input[stage->alpha_in[0]], alpha_input[stage->alpha_in[1]],
             alpha_input[stage->alpha_in[2]], alpha_input[stage->alpha_in[3]]);
        if (stage->color_bias != 3) {
            emit("    c += c >> 7; mixed = a * (256 - c) + b * c;\n");
            emit("    rgb = (d + %s) * 256 %s mixed;\n", bias[stage->color_bias], stage->color_op ? "-" : "+");
            if (stage->color_scale == 1) emit("    rgb *= 2;\n");
            else if (stage->color_scale == 2) emit("    rgb *= 4;\n");
            else if (stage->color_scale == 3) emit("    rgb /= 2;\n");
            emit("    rgb = (rgb + 128) >> 8;\n");
        } else { /* compare a and b; the scale field says what, the op field how */
            const char *op = stage->color_op ? "==" : ">";
            if (stage->color_scale == 3) {
                emit("    rgb = d + ivec3(%s(a, b)) * c;\n", stage->color_op ? "equal" : "greaterThan");
            } else {
                if (stage->color_scale == 0) emit("    pass = a.r %s b.r;\n", op);
                else if (stage->color_scale == 1) emit("    pass = (a.g << 8 | a.r) %s (b.g << 8 | b.r);\n", op);
                else emit("    pass = (a.b << 16 | a.g << 8 | a.r) %s (b.b << 16 | b.g << 8 | b.r);\n", op);
                emit("    rgb = d + (pass ? c : ivec3(0));\n");
            }
        }
        emit("    rgb = clamp(rgb, %s);\n", stage->color_clamp ? "0, 255" : "-1024, 1023");
        if (stage->alpha_bias != 3) {
            emit("    aa &= 255; ab &= 255; ac &= 255; ac += ac >> 7;\n");
            emit("    alpha = (ad + %s) * 256 %s (aa * (256 - ac) + ab * ac);\n", bias[stage->alpha_bias],
                 stage->alpha_op ? "-" : "+");
            if (stage->alpha_scale == 1) emit("    alpha *= 2;\n");
            else if (stage->alpha_scale == 2) emit("    alpha *= 4;\n");
            else if (stage->alpha_scale == 3) emit("    alpha /= 2;\n");
            emit("    alpha = (alpha + 128) >> 8;\n");
        } else {
            const char *op = stage->alpha_op ? "==" : ">";
            if (stage->alpha_scale == 3) emit("    pass = (aa & 255) %s (ab & 255);\n", op);
            else if (stage->alpha_scale == 0) emit("    pass = a.r %s b.r;\n", op);
            else if (stage->alpha_scale == 1) emit("    pass = (a.g << 8 | a.r) %s (b.g << 8 | b.r);\n", op);
            else emit("    pass = (a.b << 16 | a.g << 8 | a.r) %s (b.b << 16 | b.g << 8 | b.r);\n", op);
            emit("    alpha = ad + (pass ? ac & 255 : 0);\n");
        }
        emit("    alpha = clamp(alpha, %s);\n", stage->alpha_clamp ? "0, 255" : "-1024, 1023");
        emit("    %s.rgb = rgb; %s.a = alpha;\n", reg[stage->color_dest], reg[stage->alpha_dest]);
    }
    stage--;
    emit("    rgb = %s.rgb & 255; alpha = %s.a & 255;\n", reg[stage->color_dest], reg[stage->alpha_dest]);
    snprintf(first, sizeof first, test[state->compare0], "u_alpha_ref.x");
    snprintf(second, sizeof second, test[state->compare1], "u_alpha_ref.y");
    emit("    if (!((%s) %s (%s))) discard;\n", first, logic[state->compare_logic], second);
    if (state->fog_type) {
        emit("    float depth = gl_FragCoord.z * 16777215.0, e;\n");
        if (state->fog_orthographic) emit("    e = u_fog.x * depth / 16777216.0;\n");
        else emit("    e = u_fog.z - floor(depth / u_fog.w); e = e != 0.0 ? u_fog.x * 16777216.0 / e : 1.0e9;\n");
        emit("    e = clamp(e - u_fog.y, 0.0, 1.0);\n");
        if (state->fog_type == 4) emit("    e = 1.0 - exp2(-8.0 * e);\n");
        else if (state->fog_type == 5) emit("    e = 1.0 - exp2(-8.0 * e * e);\n");
        else if (state->fog_type == 6) emit("    e = exp2(-8.0 * (1.0 - e));\n");
        else if (state->fog_type == 7) emit("    e = exp2(-8.0 * (1.0 - e) * (1.0 - e));\n");
        emit("    int fog = int(e * 256.0); rgb = (rgb * (256 - fog) + ivec3(u_fog_color) * fog) >> 8;\n");
    }
    emit("    o_color = vec4(rgb, alpha) / 255.0;\n}\n");
}

static Program *program_for_state(void)
{
    const GfxState *state = &gfx_state;
    uint8_t key[KEY_LIMIT];
    Program *program;
    GLuint vertex, fragment;
    GLint ok = 0;
    int i;

    memset(key, 0, sizeof key);
    key[0] = (uint8_t)state->stage_count, key[1] = (uint8_t)state->compare0, key[2] = (uint8_t)state->compare1;
    key[3] = (uint8_t)state->compare_logic, key[4] = (uint8_t)state->fog_type, key[5] = (uint8_t)state->fog_orthographic;
    key[6] = (uint8_t)state->depth_early;
    for (i = 0; i < (int)state->stage_count; i++) {
        GfxStage stage = state->stage[i];
        if (!stage.tex_enable || !state->map[stage.tex_map].texture) stage.tex_enable = 0;
        memcpy(key + 8 + (size_t)i * sizeof stage, &stage, sizeof stage);
    }
    for (i = 0; i < program_count; i++) {
        if (memcmp(programs[i].key, key, sizeof key) == 0) return &programs[i];
    }
    if (program_count == PROGRAM_LIMIT) port_fatal("GL: more than %d texture environments", PROGRAM_LIMIT);
    program = &programs[program_count++];
    memcpy(program->key, key, sizeof key);
    emit_fragment_shader();
    vertex = compile(GL_VERTEX_SHADER, vertex_shader);
    fragment = compile(GL_FRAGMENT_SHADER, source);
    program->name = glCreateProgram();
    glAttachShader(program->name, vertex);
    glAttachShader(program->name, fragment);
    glBindAttribLocation(program->name, 0, "a_position");
    glBindAttribLocation(program->name, 1, "a_color0");
    glBindAttribLocation(program->name, 2, "a_color1");
    for (i = 0; i < 8; i++) {
        char name[16];
        snprintf(name, sizeof name, "a_tex%d", i);
        glBindAttribLocation(program->name, 3 + (GLuint)i, name);
    }
    glLinkProgram(program->name);
    glGetProgramiv(program->name, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2000] = "";
        glGetProgramInfoLog(program->name, sizeof log, NULL, log);
        port_fatal("GL: a program does not link: %s", log);
    }
    glUseProgram(program->name);
    program->reg = glGetUniformLocation(program->name, "u_reg");
    program->konst = glGetUniformLocation(program->name, "u_konst");
    program->alpha_ref = glGetUniformLocation(program->name, "u_alpha_ref");
    program->scale = glGetUniformLocation(program->name, "u_scale");
    program->fog = glGetUniformLocation(program->name, "u_fog");
    program->fog_color = glGetUniformLocation(program->name, "u_fog_color");
    program->view_scale = glGetUniformLocation(program->name, "u_view_scale");
    program->view_offset = glGetUniformLocation(program->name, "u_view_offset");
    {
        static const GLint units[8] = {0, 1, 2, 3, 4, 5, 6, 7};
        glUniform1iv(glGetUniformLocation(program->name, "u_tex"), 8, units);
    }
    return program;
}

/* -- state ------------------------------------------------------------------------------------------ */

static GLenum blend_factor(int which, int source_side)
{
    switch (which) {
    case 0: return GL_ZERO;
    case 1: return GL_ONE;
    case 2: return source_side ? GL_DST_COLOR : GL_SRC_COLOR;
    case 3: return source_side ? GL_ONE_MINUS_DST_COLOR : GL_ONE_MINUS_SRC_COLOR;
    case 4: return GL_SRC_ALPHA;
    case 5: return GL_ONE_MINUS_SRC_ALPHA;
    case 6: return GL_DST_ALPHA;
    default: return GL_ONE_MINUS_DST_ALPHA;
    }
}

/* The state of the registers, given to GL. Called when a triangle follows a change. */
static void apply_state(void)
{
    static const GLenum wrap[4] = {GL_CLAMP_TO_EDGE, GL_REPEAT, GL_MIRRORED_REPEAT, GL_REPEAT};
    static const GLenum depth_function[8] = {GL_NEVER, GL_LESS, GL_EQUAL, GL_LEQUAL, GL_GREATER, GL_NOTEQUAL,
                                             GL_GEQUAL, GL_ALWAYS};
    const GfxState *state = &gfx_state;
    const uint32_t *viewport = &gfx.xf_register[0x1A];
    float scale[16][2];
    Program *program;
    unsigned i;
    double start = port_sys_seconds();

    gfx_prepare_state();
    program = program_for_state();
    glUseProgram(program->name);
    glUniform4iv(program->reg, 4, &gfx.tev_register[0][0]);
    glUniform4iv(program->konst, 4, &gfx.tev_konst[0][0]);
    glUniform2i(program->alpha_ref, state->reference0, state->reference1);
    glUniform3f(program->view_scale, gfx_float(viewport[0]), gfx_float(viewport[1]), gfx_float(viewport[2]));
    glUniform3f(program->view_offset, gfx_float(viewport[3]) - (float)state->offset_x,
                gfx_float(viewport[4]) - (float)state->offset_y, gfx_float(viewport[5]));
    glUniform4f(program->fog, state->fog_a, state->fog_c, (float)state->fog_magnitude, (float)(1u << state->fog_shift));
    glUniform3f(program->fog_color, (float)state->fog_color[0], (float)state->fog_color[1], (float)state->fog_color[2]);

    memset(scale, 0, sizeof scale);
    for (i = 0; i < state->stage_count; i++) {
        const GfxStage *stage = &state->stage[i];
        const GfxBinding *binding = &state->map[stage->tex_map];
        GfxTexture *t = binding->texture;
        if (!stage->tex_enable || !t) continue;
        glActiveTexture(GL_TEXTURE0 + stage->tex_map);
        if (!t->gl_name) {
            glGenTextures(1, &t->gl_name);
            t->gl_version = ~t->version;
        }
        glBindTexture(GL_TEXTURE_2D, t->gl_name);
        if (t->gl_version != t->version) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)t->width, (GLsizei)t->height, 0, GL_RGBA,
                         GL_UNSIGNED_BYTE, t->pixels);
            t->gl_version = t->version;
        }
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint)wrap[binding->wrap_s & 3]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint)wrap[binding->wrap_t & 3]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, binding->linear ? GL_LINEAR : GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, binding->linear ? GL_LINEAR : GL_NEAREST);
        scale[i][0] = state->coord_scale[stage->tex_coord][0] / (float)t->width;
        scale[i][1] = state->coord_scale[stage->tex_coord][1] / (float)t->height;
        t->drawn = gfx.copies;
    }
    glUniform2fv(program->scale, 16, &scale[0][0]);

    if (state->subtract) {
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_REVERSE_SUBTRACT);
        glBlendFunc(GL_ONE, GL_ONE);
    } else if (state->blend) {
        glEnable(GL_BLEND);
        glBlendEquation(GL_FUNC_ADD);
        glBlendFunc(blend_factor(state->source_factor, 1), blend_factor(state->dest_factor, 0));
    } else {
        glDisable(GL_BLEND);
    }
    if (state->logic >= 0) { /* on the frame buffer's 8-bit channels, as gfx_raster.c does it */
        glEnable(GL_COLOR_LOGIC_OP);
        glLogicOp(GL_CLEAR + (GLenum)state->logic);
    } else {
        glDisable(GL_COLOR_LOGIC_OP);
    }
    if (state->depth_test) {
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(depth_function[state->depth_function]);
        glDepthMask(state->depth_write ? GL_TRUE : GL_FALSE);
    } else {
        glDisable(GL_DEPTH_TEST); /* and no depth is written, as on the console */
    }
    /* A frame buffer without alpha reads as opaque: keep its alpha at one. */
    glColorMask(state->color_write, state->color_write, state->color_write,
                state->alpha_write && state->frame_has_alpha);
    if (state->cull == 0) {
        glDisable(GL_CULL_FACE);
    } else { /* a front face is clockwise on the screen, which this upside-down buffer sees as GL_CCW */
        glEnable(GL_CULL_FACE);
        glFrontFace(GL_CCW);
        glCullFace(state->cull == 1 ? GL_BACK : state->cull == 2 ? GL_FRONT : GL_FRONT_AND_BACK);
    }
    glEnable(GL_SCISSOR_TEST);
    glScissor(state->left, state->top, state->right > state->left ? state->right - state->left : 0,
              state->bottom > state->top ? state->bottom - state->top : 0);
    spent[IN_STATE] += port_sys_seconds() - start, times[IN_STATE]++;
}

/* The CPU transforms and lights for OpenGL (gfx.h). */
unsigned gfx_gl_gpu_draw(unsigned primitive)
{
    (void)primitive;
    return 0;
}

void gfx_gl_flush(void)
{
    int i;
    double start;

    if (!batch_count) return;
    start = port_sys_seconds();
    glBindBuffer(GL_ARRAY_BUFFER, vertex_buffer);
    glBufferData(GL_ARRAY_BUFFER, (ptrdiff_t)((size_t)batch_count * sizeof batch[0]), batch, GL_STREAM_DRAW);
    for (i = 0; i < 11; i++) glEnableVertexAttribArray((GLuint)i);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof batch[0], (void *)offsetof(GfxVertex, x));
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof batch[0], (void *)offsetof(GfxVertex, color[0]));
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof batch[0], (void *)offsetof(GfxVertex, color[1]));
    for (i = 0; i < 8; i++) {
        glVertexAttribPointer(3 + (GLuint)i, 3, GL_FLOAT, GL_FALSE, sizeof batch[0], (void *)offsetof(GfxVertex, tex[i]));
    }
    glDrawArrays(GL_TRIANGLES, 0, batch_count);
    gfx.triangles += (uint32_t)batch_count / 3;
    batch_count = 0;
    spent[IN_DRAW] += port_sys_seconds() - start, times[IN_DRAW]++;
}

/* -- primitives ------------------------------------------------------------------------------------- */

static void need_state(void)
{
    if (gfx.state_changed || gfx_state.epoch != gfx.texture_epoch || batch_count + 12 > BATCH_LIMIT) {
        gfx_gl_flush();
        if (gfx.state_changed || gfx_state.epoch != gfx.texture_epoch) apply_state();
    }
}

void gfx_gl_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    need_state();
    batch[batch_count++] = *a, batch[batch_count++] = *b, batch[batch_count++] = *c;
}

/* A line or a point as two triangles around it; each is sent both ways round, so that whatever the
 * cull mode keeps one. Offsets are in pixels, turned into clip space at each end. */
static void quad(const GfxVertex *a, const GfxVertex *b, float px, float py, float qx, float qy)
{
    float sx = gfx_float(gfx.xf_register[0x1A]), sy = gfx_float(gfx.xf_register[0x1B]);
    GfxVertex corner[4];
    static const float sign[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    int k;

    if (sx == 0.0f || sy == 0.0f) return;
    for (k = 0; k < 4; k++) {
        corner[k] = k < 2 ? *a : *b;
        corner[k].x += (sign[k][0] * px + sign[k][1] * qx) / sx * corner[k].w;
        corner[k].y += (sign[k][0] * py + sign[k][1] * qy) / sy * corner[k].w;
    }
    gfx_gl_triangle(&corner[0], &corner[1], &corner[2]);
    gfx_gl_triangle(&corner[0], &corner[2], &corner[1]);
    gfx_gl_triangle(&corner[0], &corner[2], &corner[3]);
    gfx_gl_triangle(&corner[0], &corner[3], &corner[2]);
}

void gfx_gl_line(const GfxVertex *a, const GfxVertex *b)
{
    float sx = gfx_float(gfx.xf_register[0x1A]), sy = gfx_float(gfx.xf_register[0x1B]);
    float width = (float)(gfx.bp[0x22] & 0xFF) / 12.0f, dx, dy, length;

    if (a->w <= 0.0f || b->w <= 0.0f) return; /* a line through the eye plane: not drawn here */
    if (width < 0.5f) width = 0.5f;
    dx = (b->x / b->w - a->x / a->w) * sx, dy = (b->y / b->w - a->y / a->w) * sy;
    length = (float)sqrt((double)(dx * dx + dy * dy));
    if (length <= 0.0f) return;
    quad(a, b, -dy / length * width, dx / length * width, 0.0f, 0.0f);
}

void gfx_gl_point(const GfxVertex *a)
{
    float size = (float)(gfx.bp[0x22] >> 8 & 0xFF) / 12.0f;

    if (a->w <= 0.0f) return;
    if (size < 0.5f) size = 0.5f;
    quad(a, a, size, 0.0f, 0.0f, size);
}

/* -- the frame buffer ------------------------------------------------------------------------------- */

/* Only the 3DS's back end sends Ninja's shadows to the stencil (ninja_native.h); here they go the console's way. */
void gfx_gl_stencil(int mode) { (void)mode; }

/* GXSetCopyClear's colour and depth into a rectangle, under the colour, alpha and depth write
 * controls (gfx_fifo.c does the same for the software frame buffer). */
void gfx_gl_clear(int left, int top, int width, int height)
{
    int colour = (gfx.bp[0x41] >> 3 & 1) != 0, alpha = (gfx.bp[0x41] >> 4 & 1) && (gfx.bp[0x43] & 7) == 1;

    gfx_gl_flush();
    glEnable(GL_SCISSOR_TEST);
    glScissor(left, top, width, height);
    glColorMask(colour, colour, colour, alpha);
    glDepthMask(gfx.bp[0x40] >> 4 & 1 ? GL_TRUE : GL_FALSE);
    glClearColor((float)(gfx.bp[0x4F] & 0xFF) / 255.0f, (float)(gfx.bp[0x50] >> 8 & 0xFF) / 255.0f,
                 (float)(gfx.bp[0x50] & 0xFF) / 255.0f, (float)(gfx.bp[0x4F] >> 8 & 0xFF) / 255.0f);
    glClearDepth((double)(gfx.bp[0x51] & 0xFFFFFF) / 16777215.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gfx.state_changed = 1; /* the masks and the scissor box are the next draw's to set again */
}

/* The card's frame buffer into gfx.color (and gfx.depth), for what reads pixels: copies to
 * textures, dumps, peeks. */
void gfx_gl_read(int left, int top, int width, int height, int depth)
{
    static uint32_t rows[EFB_WIDTH * EFB_HEIGHT];
    double start = port_sys_seconds();
    int y;

    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (left + width > EFB_WIDTH) width = EFB_WIDTH - left;
    if (top + height > EFB_HEIGHT) height = EFB_HEIGHT - top;
    if (width <= 0 || height <= 0) return;
    gfx_gl_flush();
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(left, top, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rows);
    for (y = 0; y < height; y++) {
        memcpy(&gfx.color[(top + y) * EFB_WIDTH + left], &rows[y * width], (size_t)width * 4);
    }
    if (depth) {
        int x;
        glReadPixels(left, top, width, height, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, rows);
        for (y = 0; y < height; y++) {
            for (x = 0; x < width; x++) gfx.depth[(top + y) * EFB_WIDTH + left + x] = rows[y * width + x] >> 8;
        }
    }
    spent[IN_READ] += port_sys_seconds() - start, times[IN_READ]++;
}

/* A finished frame: kept, and to the window. */
void gfx_gl_present(int left, int top, int width, int height)
{
    static unsigned frames;
    double start;

    if (gfx.skip_drawing) return; /* nothing was drawn: the window keeps the frame before */
    gfx_gl_flush();
    start = port_sys_seconds();
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, top_buffer); /* the frame buffer object stays the one read */
    glBlitFramebuffer(left, top, left + width, top + height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    top_width = width, top_height = height;
    gfx_gl_show(NULL);
    spent[IN_PRESENT] += port_sys_seconds() - start, times[IN_PRESENT]++;
    if (++frames % 300 == 0 && port_trace("time")) {
        port_log("GL: frame %u, last 300 frames in milliseconds each: state %.2f (%u changes), drawing %.2f (%u batches), "
                 "reading back %.2f (%u), showing %.2f", port_frame, spent[IN_STATE] / 0.3, times[IN_STATE] / 300,
                 spent[IN_DRAW] / 0.3, times[IN_DRAW] / 300, spent[IN_READ] / 0.3, times[IN_READ] / 300,
                 spent[IN_PRESENT] / 0.3);
        memset(spent, 0, sizeof spent);
        memset(times, 0, sizeof times);
    }
}

/* A whole picture into its box of the window, turned the right way up and scaled. GL counts the window's rows from the
 * bottom. */
static void show_box(GLuint buffer, int width, int height, const LiveLayout *layout, const LiveBox *box)
{
    int whole = box->width % width == 0 && box->height % height == 0;

    glBindFramebuffer(GL_READ_FRAMEBUFFER, buffer);
    glBlitFramebuffer(0, height, width, 0, box->x, layout->height - box->y - box->height, box->x + box->width,
                      layout->height - box->y, GL_COLOR_BUFFER_BIT, whole ? GL_NEAREST : GL_LINEAR);
}

void gfx_gl_show(uint8_t *pixels) /* live_gl.h */
{
    static unsigned uploaded;
    LiveLayout layout;
    unsigned version;

    gfx_gl_flush(); /* the triangles waiting belong to the state set for them, which changes below */
    port_live_layout(&layout);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0); /* the window */
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (top_width) show_box(top_buffer, top_width, top_height, &layout, &layout.top);
    if (layout.bottom.width) {
        const uint8_t *picture = port_live_bottom(&version);
        if (version != uploaded) {
            uploaded = version;
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, bottom_color);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, BOTTOM_WIDTH, BOTTOM_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, picture);
        }
        show_box(bottom_buffer, BOTTOM_WIDTH, BOTTOM_HEIGHT, &layout, &layout.bottom);
    }
    if (pixels) {
        size_t row = (size_t)layout.width * 4;
        int y;
        glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        for (y = 0; y < layout.height; y++) {
            glReadPixels(0, layout.height - 1 - y, layout.width, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                         pixels + (size_t)y * row);
        }
    }
    port_live_gl_swap();
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
    gfx.state_changed = 1;
}

/* A texture without mipmaps and the frame buffer object that draws into it or reads it. */
static int make_buffer(GLuint *buffer, GLuint *color, int width, int height, GLuint depth)
{
    glGenTextures(1, color);
    glBindTexture(GL_TEXTURE_2D, *color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenFramebuffers(1, buffer);
    glBindFramebuffer(GL_FRAMEBUFFER, *buffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, *color, 0);
    if (depth) glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) return 1;
    port_log("GL: the driver refuses the frame buffer: drawing in software");
    return 0;
}

int gfx_gl_start(void)
{
    if (!port_live_gl_start()) return 0;
#define X(result, name, arguments) \
    name = (result (APIENTRY *) arguments)port_live_gl_function(#name); \
    if (!name) { \
        port_log("GL: the driver has no %s: drawing in software", #name); \
        port_live_gl_stop(); \
        return 0; \
    }
    GL_FIRST_FUNCTIONS
    GL_FUNCTIONS
#undef X
    glGenRenderbuffers(1, &frame_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, frame_depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, EFB_WIDTH, EFB_HEIGHT);
    if (!make_buffer(&top_buffer, &top_color, EFB_WIDTH, EFB_HEIGHT, 0) ||
        !make_buffer(&bottom_buffer, &bottom_color, BOTTOM_WIDTH, BOTTOM_HEIGHT, 0) ||
        !make_buffer(&frame_buffer, &frame_color, EFB_WIDTH, EFB_HEIGHT, frame_depth)) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        port_live_gl_stop();
        return 0;
    }
    glGenBuffers(1, &vertex_buffer);
    glViewport(0, 0, EFB_WIDTH, EFB_HEIGHT);
    glDisable(GL_DITHER);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    port_log("drawing with OpenGL: %s", (const char *)glGetString(GL_RENDERER));
    return 1;
}

#else /* no window on this system */

int gfx_gl_start(void) { return 0; }
unsigned gfx_gl_gpu_draw(unsigned primitive) { (void)primitive; return 0; }
void gfx_gl_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c) { (void)a; (void)b; (void)c; }
void gfx_gl_line(const GfxVertex *a, const GfxVertex *b) { (void)a; (void)b; }
void gfx_gl_point(const GfxVertex *a) { (void)a; }
void gfx_gl_flush(void) {}
void gfx_gl_clear(int left, int top, int width, int height) { (void)left; (void)top; (void)width; (void)height; }
void gfx_gl_read(int left, int top, int width, int height, int depth)
{
    (void)left; (void)top; (void)width; (void)height; (void)depth;
}
void gfx_gl_present(int left, int top, int width, int height) { (void)left; (void)top; (void)width; (void)height; }
void gfx_gl_stencil(int mode) { (void)mode; }

#endif

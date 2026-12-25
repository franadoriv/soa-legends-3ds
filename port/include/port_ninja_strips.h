/* The strips of one of Ninja's chunks drawn joined (port/host/ninja_fast.c), for the guest code of its drawers. */
#ifndef PORT_NINJA_STRIPS_H
#define PORT_NINJA_STRIPS_H

/* What a drawer's strips are: without a texture (the shine laid over a model, one halfword a vertex), with one (three), or
 * with one and a colour of each vertex's own (three; port_gx_any_order, GXGeometry.c, cannot tell how clear it is). */
enum { NINJA_STRIPS_PLAIN, NINJA_STRIPS_TEXTURED, NINJA_STRIPS_COLOURED };

extern int port_ninja_strips(void);
extern u32 port_ninja_strip_groups(s16* p, u32 strips, u32 kind, u32 skip);
extern u32 port_ninja_strip_count(void);
extern u32 port_ninja_strip_result(void);

/* The `strips` strips at `p`, of a `kind` above with `skip` halfwords more a vertex, each with the culling of its length's sign (`front` or `back`):
 * DRAW(which) draws those that port_ninja_strip_groups says and gives the stream after them, or NULL. Then `strips` is 0
 * and the culling is the last strip's, as the console leaves it, or the strips left are to be drawn one by one from `p`;
 * `cull` is the culling set and `total` has the vertices drawn. */
#define PORT_NINJA_DRAW_STRIPS(DRAW, strips, p, kind, skip, front, back, cull, total)                  \
    do {                                                                                               \
        u32 groups_ = 0, last_;                                                                        \
        s16* end_;                                                                                     \
        (cull) = *(p) < 0 ? (back) : (front);                                                          \
        GXSetCullMode(cull);                                                                           \
        if ((front) != (back)) groups_ = port_ninja_strip_groups(p, strips, kind, skip);               \
        last_ = groups_ & 16 ? (back) : (front);                                                       \
        groups_ &= 15;                                                                                 \
        while (strips) {                                                                               \
            u32 which_ = groups_ & 3;                                                                  \
            u32 mode_ = (which_ == 3 ? *(p) < 0 : which_ == 2) ? (back) : (front);                     \
            if ((cull) != mode_) {                                                                     \
                (cull) = mode_;                                                                        \
                GXSetCullMode(mode_);                                                                  \
            }                                                                                          \
            end_ = DRAW(which_);                                                                       \
            if (!end_) break;                                                                          \
            (total) += port_ninja_strip_result();                                                      \
            if (which_ == 3) {                                                                         \
                (strips) -= port_ninja_strip_count();                                                  \
                (p) = end_;                                                                            \
            } else if (!((groups_ >>= 2) & 3)) {                                                       \
                (strips) = 0;                                                                          \
            }                                                                                          \
        }                                                                                              \
        if (!(strips) && (cull) != last_) GXSetCullMode(last_);                                        \
    } while (0)

#endif

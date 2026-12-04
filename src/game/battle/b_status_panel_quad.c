/* UNIT_STATUS: Matching */
#include "game/battle/b_status_panel_quad.h"

extern bStatusPanelQuadVertex lbl_80302A50[4];
extern s32 colorIsTranslucent(u32);
extern void fn_80291064(bStatusPanelQuadVertex *, s32, s32);

static inline void set_uv(bStatusPanelQuadVertex *vertex, bStatusPanelQuadUv *uv,
    u32 color, f32 depth)
{
    vertex->z = depth;
    vertex->u = uv->u;
    vertex->v = uv->v;
    vertex->color = color;
}

void bStatusPanelDrawTexturedQuad(bStatusPanelQuadRect *rect, bStatusPanelQuadUv *uv, u32 color, f32 depth)
{
    s32 blend = colorIsTranslucent(color);
    bStatusPanelQuadVertex *vertices = lbl_80302A50;
    f32 right, bottom, top, left;
    left = rect->left;
    vertices[0].x = left;
    top = rect->top;
    vertices[0].y = top;
    vertices[0].z = depth;
    vertices[0].color = color;
    vertices[1].x = left;
    bottom = rect->bottom;
    vertices[1].y = bottom;
    vertices[1].z = depth;
    vertices[1].color = color;
    right = rect->right;
    vertices[2].x = right;
    vertices[2].y = top;
    vertices[2].z = depth;
    vertices[2].color = color;
    vertices[3].x = right;
    vertices[3].y = bottom;
    /* [V] The fourth depth/color pair is first written during UV setup. */
    set_uv(&vertices[0], &uv[0], color, depth);
    set_uv(&vertices[1], &uv[1], color, depth);
    set_uv(&vertices[2], &uv[2], color, depth);
    set_uv(&vertices[3], &uv[3], color, depth);
    fn_80291064(vertices, 4, blend);
}

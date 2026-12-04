#include "game/collision/collision_and_sprites.h"
#include "game/memory.h"

extern s32 njPushMatrixEx(void), njPopMatrixEx(void);
extern void fn_80286EE8(void), fn_8028B498(void);
extern void njTranslateEx(const CollisionVec3 *);
extern void njRotateEx(const CollisionAngles *, s32);
extern void njScaleEx(const CollisionVec3 *);
extern s32 njPushMatrix(const CollisionMatrix *), njInvertMatrix(CollisionMatrix *);
extern void fn_80291C44(CollisionMatrix *);
extern void njCalcPoint(const CollisionMatrix *, const CollisionVec3 *, CollisionVec3 *);
extern void njCalcVector(const CollisionMatrix *, const CollisionVec3 *, CollisionVec3 *);
extern void fn_80290668(const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *, CollisionVec3 *);
extern f32 njInnerProduct(const CollisionVec3 *, const CollisionVec3 *);
extern f32 fn_8028FD98(const CollisionLine *, const CollisionPlane *, CollisionVec3 *);
extern f32 fn_8028F9B0(const CollisionLine *, const CollisionLine *, CollisionVec3 *, CollisionVec3 *);
extern void njUnitMatrix(CollisionMatrix *), njRotateY(CollisionMatrix *, s32);
extern s32 mapIsFieldModeFinishing(void);
extern void *memAllocStatic(u32), *fn_801E1C7C(u32);
extern void memFree(void *);
extern f32 __fmadds(f32, f32, f32);
extern f32 priorityToDepth(f32);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *), drawStatePop(void *);
extern void gfxApplyDrawState(void);
extern s32 fn_80299040(void *);
extern void fn_80297DC8(u32), fn_80291064(drawScreenTextureVertex *, s32, s32);
extern void njSetConstantMaterial(const drawArgbColor *);
extern SpriteMldResource *mldLoadAramSlot(s32), *mldLoadFile(const char *);
extern s32 texListRelease(SpriteTextureList *, s32), texLoadTexList(SpriteTextureList *);
extern u32 *aramLoadEntry(s32), *akFioLoadFile(const char *);

extern SpriteTextureList lbl_80347568;
extern drawScreenTextureVertex lbl_80308E30[4];
extern spriteTile lbl_80311B00[16];
extern SpriteMldResource *lbl_80347614, *lbl_80347618;
extern u32 lbl_8034761C;
extern s32 lbl_80347620;
extern SpriteImageArchive *lbl_80347628, *lbl_8034762C;
extern const u32 lbl_802C4478[5];

spriteTileDraw *spriteCommandPool;
SpriteMldResource *spriteTextureResource0;
SpriteMldResource *spriteTextureResource3;

static inline u8 quantizedByte(register f32 value)
{
    u8 result[4];
    register u8 *quantized=result;
    asm { psq_st value, 0(quantized), 1, 2 }
    return result[0];
}

static inline s16 quantizedShort(register f32 value)
{
    s16 result[2];
    register s16 *quantized=result;
    asm { psq_st value, 0(quantized), 1, 5 }
    return result[0];
}

static inline f32 loadByte(register const u8 *quantized)
{
    register f32 value;
    asm { psq_l value, 0(quantized), 1, 2 }
    return value;
}

static inline void enterNode(const CollisionNode *node)
{
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslateEx(&node->translation);
    njRotateEx(&node->rotation, 0);
    njScaleEx(&node->scale);
}

#pragma auto_inline off
s32 collisionNodeTreeRemapPointFromSavedTransform(CollisionVec3 *out, const CollisionVec3 *point, CollisionNode *node, const CollisionHit *hit)
{
    CollisionVec3 local;
    s32 found = 0;
    enterNode(node);
    if (hit->nodeId == node->id && node->model != 0) {
        njPushMatrix(&node->model->matrix);
        njInvertMatrix(0);
        njCalcPoint(0, point, &local);
        njPopMatrixEx();
        njCalcPoint(0, &local, out);
        found = 1;
    }
    if (found == 0 && node->child != 0) found = collisionNodeTreeRemapPointFromSavedTransform(out, point, node->child, hit);
    njPopMatrixEx();
    if (found == 0 && node->sibling != 0) found = collisionNodeTreeRemapPointFromSavedTransform(out, point, node->sibling, hit);
    return found;
}

#pragma auto_inline on

/* NON_MATCHING: collisionNodeTreeSaveModelMatrices - Recursive inline depth is restored; the deepest node-entry helpers remain out of line. */
#pragma inline_depth(2)
void collisionNodeTreeSaveModelMatrices(CollisionNode *node)
{
    enterNode(node);
    if (node->model != 0) fn_80291C44(&node->model->matrix);
    if (node->child != 0) collisionNodeTreeSaveModelMatrices(node->child);
    njPopMatrixEx();
    if (node->sibling != 0) collisionNodeTreeSaveModelMatrices(node->sibling);
}
#pragma inline_depth reset

#pragma fp_contract off
static inline s32 projectedTriangle(f32 x, f32 y, f32 ax, f32 ay, f32 bx, f32 by, f32 cx, f32 cy)
{
    f32 a = ax - x, b = bx - x, c = by - y, d = ay - y;
    f32 e, f;
    if (b * d - a * c < -0.001f) return 0;
    e = cx - x; f = cy - y;
    if (e * c - b * f < -0.001f) return 0;
    return !(a * f - e * d < -0.001f);
}
/* NON_MATCHING: collisionPointInTriangleYZ - pass 1: scalar projection helper changes register allocation; three separate rounded product differences retain unordered acceptance. */
#pragma auto_inline off
s32 collisionPointInTriangleYZ(const CollisionVec3 *point, const CollisionVec3 *a, const CollisionVec3 *b, const CollisionVec3 *c)
{ return projectedTriangle(point->y,point->z,a->y,a->z,b->y,b->z,c->y,c->z); }
/* NON_MATCHING: collisionPointInTriangleXY - pass 1: scalar projection helper changes register allocation; XY edge products retain separate f32 rounding. */
s32 collisionPointInTriangleXY(const CollisionVec3 *point, const CollisionVec3 *a, const CollisionVec3 *b, const CollisionVec3 *c)
{ return projectedTriangle(point->x,point->y,a->x,a->y,b->x,b->y,c->x,c->y); }
/* NON_MATCHING: collisionPointInTriangleXZ - pass 1: scalar projection helper changes register allocation; XZ edge products retain separate f32 rounding. */
s32 collisionPointInTriangleXZ(const CollisionVec3 *point, const CollisionVec3 *a, const CollisionVec3 *b, const CollisionVec3 *c)
{ return projectedTriangle(point->x,point->z,a->x,a->z,b->x,b->z,c->x,c->z); }
#pragma auto_inline on

static inline void triangleVertices(f32 *pool, const CollisionStripCorner *corners,
    const CollisionVec3 **a, const CollisionVec3 **b, const CollisionVec3 **c)
{
    *b = (const CollisionVec3 *)(pool + corners[1].wordIndex);
    if (corners[2].attributes < 0) {
        *a = (const CollisionVec3 *)(pool + corners[2].wordIndex);
        *c = (const CollisionVec3 *)(pool + corners[0].wordIndex);
    } else {
        *a = (const CollisionVec3 *)(pool + corners[0].wordIndex);
        *c = (const CollisionVec3 *)(pool + corners[2].wordIndex);
    }
}

static inline void storeHit(CollisionHit *hit, const CollisionVec3 *a, const CollisionVec3 *b,
    const CollisionVec3 *c, const CollisionNode *node, const CollisionStripCorner *corners)
{
    njCalcPoint(0, a, &hit->triangle[0]);
    njCalcPoint(0, b, &hit->triangle[1]);
    njCalcPoint(0, c, &hit->triangle[2]);
    hit->nodeId = node->id;
    hit->material = corners[2].attributes & 0x7FFF;
}

static inline s32 inBox(const CollisionVec3 *p, const CollisionVec3 *lo, const CollisionVec3 *hi)
{
    return lo->x <= p->x && p->x <= hi->x && lo->y <= p->y && p->y <= hi->y && lo->z <= p->z && p->z <= hi->z;
}

/* NON_MATCHING: segmentIntersectNodeTree - pass 1: typed strip iteration and explicit fused operations change scheduling; ordered box tests, winding, recursion and output contracts reviewed. */
s32 segmentIntersectNodeTree(CollisionVec3 *out, const CollisionVec3 *segment, CollisionNode *node, CollisionHit *hit)
{
    CollisionVec3 start, end, delta, lo, hi, nearest, normal, point, offset;
    CollisionPlane plane;
    CollisionLine line;
    CollisionModel *model;
    const CollisionVec3 *a, *b, *c;
    const CollisionStripCorner *corners;
    const CollisionPolygonStrip *polygon;
    f32 x,y,z, distance, t, ax,ay,az;
    s32 found = 0, intersectsBounds, remainingPolygons, remainingTriangles;
    enterNode(node);
    model = node->model;
    if (model != 0 && model->polygonCount > 0) {
        remainingPolygons = model->polygonCount;
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
        njInvertMatrix(0);
        njCalcPoint(0, &segment[0], &start);
        njCalcPoint(0, &segment[1], &end);
        njPopMatrixEx();
        delta.x=end.x-start.x; delta.y=end.y-start.y; delta.z=end.z-start.z;
        x=model->center.x-start.x; y=model->center.y-start.y; z=model->center.z-start.z;
        distance=__fmadds(z,z,__fmadds(x,x,y*y));
        intersectsBounds = model->radiusSquared >= distance;
        if (!intersectsBounds) {
            offset.x=model->center.x-end.x; offset.y=model->center.y-end.y; offset.z=model->center.z-end.z;
            distance=offset.z*offset.z+(offset.x*offset.x+offset.y*offset.y);
            intersectsBounds=model->radiusSquared >= distance;
            if (!intersectsBounds) {
                t=__fmadds(z,delta.z,__fmadds(x,delta.x,y*delta.y)) /
                    __fmadds(delta.z,delta.z,__fmadds(delta.x,delta.x,delta.y*delta.y));
                nearest.x=__fmadds(delta.x,t,start.x);
                nearest.y=__fmadds(delta.y,t,start.y);
                nearest.z=__fmadds(delta.z,t,start.z);
            }
        }
        if (start.x > end.x) {lo.x=end.x;hi.x=start.x;} else {lo.x=start.x;hi.x=end.x;}
        if (start.y > end.y) {lo.y=end.y;hi.y=start.y;} else {lo.y=start.y;hi.y=end.y;}
        if (start.z > end.z) {lo.z=end.z;hi.z=start.z;} else {lo.z=start.z;hi.z=end.z;}
        if (!intersectsBounds && inBox(&nearest,&lo,&hi)) {
            x=model->center.x-nearest.x; y=model->center.y-nearest.y; z=model->center.z-nearest.z;
            distance=z*z+(x*x+y*y);
            intersectsBounds=model->radiusSquared >= distance;
        }
        if (intersectsBounds) {
            polygon=model->polygons;
            do {
                remainingTriangles=(s32)polygon->count-2;
                corners=polygon->corners;
                do {
                    triangleVertices(model->vertices,corners,&a,&b,&c);
                    plane.origin=*a;
                    fn_80290668(a,b,c,&normal);
                    if (njInnerProduct(&delta,&normal) < 0.0f &&
                        __fmadds(delta.z,normal.z,__fmadds(delta.x,normal.x,delta.y*normal.y)) != 0.0f) {
                        plane.normal=normal;
                        line.origin=end; line.direction=delta;
                        fn_8028FD98(&line,&plane,&point);
                        if (inBox(&point,&lo,&hi)) {
                            ax=normal.x<0.0f ? -normal.x:normal.x;
                            ay=normal.y<0.0f ? -normal.y:normal.y;
                            az=normal.z<0.0f ? -normal.z:normal.z;
                            if (ay>=ax && ay>=az) {
                                if (normal.y>0.0f) found=collisionPointInTriangleXZ(&point,a,b,c);
                                else found=collisionPointInTriangleXZ(&point,c,b,a);
                            } else if (ax>=ay && ax>=az) {
                                if (normal.x>0.0f) found=collisionPointInTriangleYZ(&point,c,b,a);
                                else found=collisionPointInTriangleYZ(&point,a,b,c);
                            } else {
                                if (normal.z>0.0f) found=collisionPointInTriangleXY(&point,c,b,a);
                                else found=collisionPointInTriangleXY(&point,a,b,c);
                            }
                            if (found) {
                                if (hit) storeHit(hit,a,b,c,node,corners);
                                if (out) njCalcPoint(0,&point,out);
                                break;
                            }
                        }
                    }
                    --remainingTriangles; ++corners;
                } while (remainingTriangles>0);
                --remainingPolygons;
                polygon=(const CollisionPolygonStrip *)(corners+2);
            } while (remainingPolygons>0 && !found);
        }
    }
    if (node->child && !found) found=segmentIntersectNodeTree(out,segment,node->child,hit);
    njPopMatrixEx();
    if (node->sibling && !found) found=segmentIntersectNodeTree(out,segment,node->sibling,hit);
    return found;
}

/* NON_MATCHING: collisionNodeTreeFindFrontSideTriangleAtPointXZ - pass 1: typed strip traversal changes allocation; sphere comparison, signed winding, recursive arguments and hit stores reviewed. */
s32 collisionNodeTreeFindFrontSideTriangleAtPointXZ(const CollisionVec3 *point, CollisionNode *node, CollisionHit *hit)
{
    CollisionVec3 local, normal;
    CollisionPointXZ projection;
    CollisionModel *model;
    const CollisionPolygonStrip *polygon;
    const CollisionStripCorner *corners;
    const CollisionVec3 *a,*b,*c;
    f32 x,z,side;
    s32 found=0,remainingPolygons,remainingTriangles;
    enterNode(node);
    model=node->model;
    if (model && model->polygonCount>0) {
        remainingPolygons=model->polygonCount;
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njInvertMatrix(0);
        njCalcPoint(0,point,&local); njPopMatrixEx();
        x=local.x-model->center.x; z=local.z-model->center.z;
        if (model->radiusSquared>=x*x+z*z) {
            projection.x=local.x; projection.z=local.z;
            polygon=model->polygons;
            do {
                remainingTriangles=(s32)polygon->count-2;
                corners=polygon->corners;
                do {
                    triangleVertices(model->vertices,corners,&a,&b,&c);
                    found=collisionPointXZInTriangle(&projection,a,b,c);
                    if (found) {
                        fn_80290668(a,b,c,&normal);
                        side=__fmadds(normal.z,projection.z-a->z,
                            __fmadds(normal.x,projection.x-a->x,normal.y*(local.y-a->y)));
                        if (side < -0.0001f) found=0;
                    }
                    if (found) {
                        if (hit) storeHit(hit,a,b,c,node,corners);
                        break;
                    }
                    --remainingTriangles; ++corners;
                } while (remainingTriangles>0);
                --remainingPolygons;
                polygon=(const CollisionPolygonStrip *)(corners+2);
            } while (remainingPolygons>0 && !found);
        }
    }
    if (node->child && !found) found=collisionNodeTreeFindFrontSideTriangleAtPointXZ(point,node->child,hit);
    njPopMatrixEx();
    if (node->sibling && !found) found=collisionNodeTreeFindFrontSideTriangleAtPointXZ(point,node->sibling,hit);
    return found;
}

/* NON_MATCHING: collisionNodeTreeFindTriangleAtPointXZ - pass 1: typed strip traversal changes allocation; sphere comparison, signed winding, recursive arguments and hit stores reviewed. */
s32 collisionNodeTreeFindTriangleAtPointXZ(const CollisionVec3 *point, CollisionNode *node, CollisionHit *hit)
{
    CollisionVec3 local, normal;
    CollisionPointXZ projection;
    CollisionModel *model;
    const CollisionPolygonStrip *polygon;
    const CollisionStripCorner *corners;
    const CollisionVec3 *a,*b,*c;
    f32 x,z,side;
    s32 found=0,remainingPolygons,remainingTriangles;
    enterNode(node);
    model=node->model;
    if (model && model->polygonCount>0) {
        remainingPolygons=model->polygonCount;
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njInvertMatrix(0);
        njCalcPoint(0,point,&local); njPopMatrixEx();
        x=local.x-model->center.x; z=local.z-model->center.z;
        if (model->radiusSquared>=x*x+z*z) {
            projection.x=local.x; projection.z=local.z;
            polygon=model->polygons;
            do {
                remainingTriangles=(s32)polygon->count-2;
                corners=polygon->corners;
                do {
                    triangleVertices(model->vertices,corners,&a,&b,&c);
                    found=collisionPointXZInTriangle(&projection,a,b,c);

                    if (found) {
                        if (hit) storeHit(hit,a,b,c,node,corners);
                        break;
                    }
                    --remainingTriangles; ++corners;
                } while (remainingTriangles>0);
                --remainingPolygons;
                polygon=(const CollisionPolygonStrip *)(corners+2);
            } while (remainingPolygons>0 && !found);
        }
    }
    if (node->child && !found) found=collisionNodeTreeFindTriangleAtPointXZ(point,node->child,hit);
    njPopMatrixEx();
    if (node->sibling && !found) found=collisionNodeTreeFindTriangleAtPointXZ(point,node->sibling,hit);
    return found;
}

/* [V] The grid arguments come from GRND payloads: 80223B88 registers
 * payload +0x10, and 80224F28 selects these three query functions for type 1.
 * Every one of the disc's 836 GRND chunks has signed cell sizes 40/40 or
 * 600/600 (fresh AKLZ decode compared with cached input). Thus both divw
 * divisors are positive and cannot be zero or -1, even for INT_MIN words.
 * Detailed per-resource evidence is ignored in build/w109/grid-evidence.json.
 */
static inline void groundCoordinates(const CollisionVec3 *point,CollisionGroundGrid *ground,
    CollisionHit *hit,CollisionMatrix *matrix,CollisionVec3 *local,s32 *x,s32 *z)
{
    s32 wordX,wordZ;
    njPushMatrixEx();fn_80286EE8();fn_8028B498();
    if (hit) fn_80291C44(matrix);
    njInvertMatrix(0);njCalcPoint(0,point,local);
    wordX=(s32)(local->x-ground->x);
    wordZ=(s32)(local->z-ground->z);
    njPopMatrixEx();
    *x=wordX/ground->cellWidth; *z=wordZ/ground->cellDepth;
}

static inline void groundHit(CollisionHit *hit,const CollisionMatrix *matrix,
    const CollisionGroundModel *model,const CollisionVec3 *a,const CollisionVec3 *b,
    const CollisionVec3 *c,const CollisionStripCorner *corners)
{
    CollisionVec3 translated;
    translated.x=a->x+model->translation.x;
    translated.y=a->y+model->translation.y;
    translated.z=a->z+model->translation.z;
    njCalcPoint(matrix,&translated,&hit->triangle[0]);
    translated.x=b->x+model->translation.x;
    translated.y=b->y+model->translation.y;
    translated.z=b->z+model->translation.z;
    njCalcPoint(matrix,&translated,&hit->triangle[1]);
    translated.x=c->x+model->translation.x;
    translated.y=c->y+model->translation.y;
    translated.z=c->z+model->translation.z;
    njCalcPoint(matrix,&translated,&hit->triangle[2]);
    hit->material=corners[2].attributes&0x7FFF;
}

/* NON_MATCHING: collisionGroundFindNearestHeightTriangle - Typed candidate search changes allocation; nearest-plane selection and unusual success returns are retained. */
s32 collisionGroundFindNearestHeightTriangle(const CollisionVec3 *point,CollisionGroundGrid *ground,CollisionHit *hit)
{
    CollisionMatrix matrix;
    CollisionVec3 local,normal,bestA,bestB,bestC;
    CollisionPointXZ projection;
    CollisionGroundCell *cell;
    CollisionGroundTriangleRef *reference;
    CollisionGroundModel *model,*bestModel;
    const CollisionStripCorner *corners,*bestCorners;
    const CollisionVec3 *a,*b,*c;
    union {f32 f;u32 u;} difference;
    f32 height,best;
    s32 x,z,count;
    groundCoordinates(point,ground,hit,&matrix,&local,&x,&z);
    if (x>=0 && z>=0 && ground->columns>x && ground->rows>z) {
        cell=&ground->cells[(u32)x+(u32)(s32)ground->columns*(u32)z];
        count=cell->count;
        if (count>0) {
            best=3.4028234663852886e38f;
            reference=cell->references;
            do {
                model=&ground->models[reference->modelIndex];
                corners=model->corners+reference->cornerIndex;
                projection.x=local.x-model->translation.x;
                projection.z=local.z-model->translation.z;
                triangleVertices(model->vertices,corners,&a,&b,&c);
                if (collisionPointXZInTriangle(&projection,a,b,c)) {
                    fn_80290668(a,b,c,&normal);
                    if (normal.y!=0.0f) {
                        height=a->y-__fmadds(normal.z,local.z-a->z,normal.x*(local.x-a->x))/normal.y;
                        difference.f=height-local.y;
                        difference.u&=0x7FFFFFFF;
                        if (difference.f<best) {
                            best=difference.f;bestModel=model;bestCorners=corners;
                            bestA=*a;bestB=*b;bestC=*c;
                        }
                    }
                }
                --count;++reference;
            } while (count>0);
            if (best==3.4028234663852886e38f) return 0;
            if (hit) groundHit(hit,&matrix,bestModel,&bestA,&bestB,&bestC,bestCorners);
        }
    }
    return 1;
}

/* NON_MATCHING: collisionGroundFindFrontSideTriangleAtPointXZ - Typed ground-cell scan changes scheduling; ordered below-plane rejection and translated hit outputs are retained. */
s32 collisionGroundFindFrontSideTriangleAtPointXZ(const CollisionVec3 *point,CollisionGroundGrid *ground,CollisionHit *hit)
{
    CollisionMatrix matrix;
    CollisionVec3 local,normal;
    CollisionPointXZ projection;
    CollisionGroundCell *cell;
    CollisionGroundTriangleRef *reference;
    CollisionGroundModel *model;
    const CollisionStripCorner *corners;
    const CollisionVec3 *a,*b,*c;
    f32 side;
    s32 x,z,count,found=0;
    groundCoordinates(point,ground,hit,&matrix,&local,&x,&z);
    if (x>=0 && z>=0 && ground->columns>x && ground->rows>z) {
        cell=&ground->cells[(u32)x+(u32)(s32)ground->columns*(u32)z];
        count=cell->count;
        if (count>0) {
            reference=cell->references;
            do {
                model=&ground->models[reference->modelIndex];
                corners=model->corners+reference->cornerIndex;
                projection.x=local.x-model->translation.x;
                projection.z=local.z-model->translation.z;
                triangleVertices(model->vertices,corners,&a,&b,&c);
                found=collisionPointXZInTriangle(&projection,a,b,c);
                if (found) {
                    fn_80290668(a,b,c,&normal);
                    side=__fmadds(normal.z,projection.z-a->z,
                        __fmadds(normal.x,projection.x-a->x,
                            normal.y*((local.y-model->translation.y)-a->y)));
                    if (side < -0.0001f) found=0;
                    else break;
                }
                --count;++reference;
            } while (count>0);
            if (found && hit) groundHit(hit,&matrix,model,a,b,c,corners);
        }
    }
    return found;
}

/* NON_MATCHING: collisionGroundFindTriangleAtPointXZ - pass 1: typed cell and triangle traversal changes allocation; positive divisors verified across every GRND, first projected hit and output-only material store retained. */
s32 collisionGroundFindTriangleAtPointXZ(const CollisionVec3 *point,CollisionGroundGrid *ground,CollisionHit *hit)
{
    CollisionMatrix matrix;
    CollisionVec3 local;
    CollisionPointXZ projection;
    CollisionGroundCell *cell;
    CollisionGroundTriangleRef *reference;
    CollisionGroundModel *model;
    const CollisionStripCorner *corners;
    const CollisionVec3 *a,*b,*c;
    s32 x,z,count,found=0;
    groundCoordinates(point,ground,hit,&matrix,&local,&x,&z);
    if (x>=0 && z>=0 && ground->columns>x && ground->rows>z) {
        cell=&ground->cells[(u32)x+(u32)(s32)ground->columns*(u32)z];
        count=cell->count;
        if (count>0) {
            reference=cell->references;
            do {
                model=&ground->models[reference->modelIndex];
                corners=model->corners+reference->cornerIndex;
                projection.x=local.x-model->translation.x;
                projection.z=local.z-model->translation.z;
                triangleVertices(model->vertices,corners,&a,&b,&c);
                found=collisionPointXZInTriangle(&projection,a,b,c);
                --count;++reference;
            } while (count>0 && !found);
            if (found && hit) groundHit(hit,&matrix,model,a,b,c,corners);
        }
    }
    return found;
}

/* NON_MATCHING: triangleGetEdgeVertices - pass 1: typed vertex copies change load scheduling; the original signed-index guard and successor wrap are retained. */
void triangleGetEdgeVertices(CollisionVec3 *out, s32 index, const CollisionVec3 *triangle)
{
    s32 next;
    if (index >= 0) {
        next=(s32)((u32)index+1);
        if (next>2) next=0;
        out[0]=triangle[index]; out[1]=triangle[next];
    }
}

static inline f32 horizontalSquare(const CollisionVec3 *a,const CollisionVec3 *b)
{
    f32 x=a->x-b->x,z=a->z-b->z;
    return __fmadds(x,x,z*z);
}

/* NON_MATCHING: collisionFindSegmentTriangleEdgeHitWithFallbackXZ - pass 1: typed edge loop replaces unrolled tests; early second-hit return, endpoint fallback and ordered comparisons reviewed. */
s32 collisionFindSegmentTriangleEdgeHitWithFallbackXZ(CollisionVec3 *out, const CollisionVec3 *start, const CollisionVec3 *end, const CollisionVec3 *triangle)
{
    CollisionLine line;
    CollisionPlane plane;
    CollisionMatrix matrix;
    CollisionVec3 direction, point, fallback;
    f32 minX,maxX,minZ,maxZ,ax,az,bx,bz,distance,other,best;
    s32 found=-1, outside=-1, edge,next;
    line.origin=*start;
    line.direction.x=end->x-start->x;
    line.direction.y=end->y-start->y;
    line.direction.z=end->z-start->z;
    if (start->x<end->x) {minX=start->x;maxX=end->x;} else {minX=end->x;maxX=start->x;}
    if (start->z<end->z) {minZ=start->z;maxZ=end->z;} else {minZ=end->z;maxZ=start->z;}
    njUnitMatrix(&matrix); njRotateY(&matrix,0x4000);
    direction.y=0.0f;
    for (edge=0;edge<3;++edge) {
        next=edge+1; if (next==3) next=0;
        direction.x=triangle[edge].x-triangle[next].x;
        direction.z=triangle[edge].z-triangle[next].z;
        njCalcVector(&matrix,&direction,&plane.normal);
        plane.origin=triangle[next];
        if (fn_8028FD98(&line,&plane,&point)==0.0f &&
            minX<=point.x && maxX>=point.x && minZ<=point.z && maxZ>=point.z) {
            ax=triangle[edge].x-point.x; az=triangle[edge].z-point.z;
            bx=triangle[next].x-point.x; bz=triangle[next].z-point.z;
            if (0.0f>=__fmadds(ax,bx,az*bz)) {
                if (found<0) { *out=point; found=edge; }
                else {
                    if (horizontalSquare(out,start)>horizontalSquare(&point,start)) {
                        *out=point; found=edge;
                    }
                    if (edge==1) return found;
                }
            } else {
                if (outside<0) {
                    fallback=point;
                    /* Edge 2 has no following use of the best distance. */
                    if (edge!=2) {
                        best=__fmadds(ax,ax,az*az);
                        other=__fmadds(bx,bx,bz*bz);
                        if (best>other) best=other;
                    }
                    outside=edge;
                } else {
                    distance=__fmadds(ax,ax,az*az);
                    other=__fmadds(bx,bx,bz*bz);
                    if (distance>other) distance=other;
                    if (best>distance) {
                        fallback=point; outside=edge;
                        if (edge==1) best=distance;
                    }
                }
            }
        }
    }
    if (found<0 && outside>=0) { *out=fallback; found=outside; }
    return found;
}

/* NON_MATCHING: collisionFindSegmentTriangleEdgeHitXZ - pass 1: typed edge loop changes layout; only X/Z stores, inclusive ordered bounds and the early second-hit return are retained. */
s32 collisionFindSegmentTriangleEdgeHitXZ(CollisionVec3 *out, const CollisionVec3 *start, const CollisionVec3 *end, const CollisionVec3 *triangle)
{
    CollisionLine line,edgeLine;
    CollisionVec3 point,other;
    f32 minX,maxX,minZ,maxZ,ax,az,bx,bz;
    s32 found=-1,edge,next;
    line.origin=*start;
    line.direction.x=end->x-start->x; line.direction.y=0.0f;
    line.direction.z=end->z-start->z;
    edgeLine.direction.y=0.0f;
    if (start->x<end->x) {minX=start->x;maxX=end->x;} else {minX=end->x;maxX=start->x;}
    if (start->z<end->z) {minZ=start->z;maxZ=end->z;} else {minZ=end->z;maxZ=start->z;}
    for (edge=0;edge<3;++edge) {
        next=edge+1; if (next==3) next=0;
        edgeLine.origin.x=triangle[next].x;
        edgeLine.origin.y=start->y;
        edgeLine.origin.z=triangle[next].z;
        edgeLine.direction.x=triangle[edge].x-triangle[next].x;
        edgeLine.direction.z=triangle[edge].z-triangle[next].z;
        if (fn_8028F9B0(&line,&edgeLine,&point,&other)==0.0f &&
            minX<=point.x && maxX>=point.x && minZ<=point.z && maxZ>=point.z) {
            ax=triangle[edge].x-point.x; az=triangle[edge].z-point.z;
            bx=triangle[next].x-point.x; bz=triangle[next].z-point.z;
            if (0.0f>=__fmadds(ax,bx,az*bz)) {
                if (found<0) {out->x=point.x;out->z=point.z;found=edge;}
                else {
                    if (horizontalSquare(out,start)>horizontalSquare(&point,start)) {
                        out->x=point.x;out->z=point.z;found=edge;
                    }
                    if (edge==1) return found;
                }
            }
        }
    }
    return found;
}

/* NON_MATCHING: collisionPointXZInTriangle - pass 1: typed XZ projection changes register allocation; all three nonfused edge tests include unordered on their acceptance paths. */
s32 collisionPointXZInTriangle(const CollisionPointXZ *point,const CollisionVec3 *a,const CollisionVec3 *b,const CollisionVec3 *c)
{ return projectedTriangle(point->x,point->z,a->x,a->z,b->x,b->z,c->x,c->z); }

/* NON_MATCHING: spriteImageFree - pass 1: typed deallocator wrapper has not received a second matching form. */
void spriteImageFree(SpriteImage *image)
{ if (image!=0) memFree(image); }

/* NON_MATCHING: spriteImageClone - pass 1: explicit shallow-copy return preserves the allocation consumed by callers; field scheduling may differ. */
SpriteImage *spriteImageClone(const SpriteImage *image)
{
    SpriteImage *copy=fn_801E1C7C(0x1C);
    copy->uv=image->uv; copy->quads=image->quads; copy->count=image->count;
    copy->unknownC=image->unknownC; copy->unknown10=image->unknown10;
    copy->x=image->x; copy->y=image->y;
    return copy;
}

typedef struct SpriteImageDrawState {
    u32 unknown0,unknown4,flags,unknownC,unknown10,unknown14,unknown18;
    s32 blend0,blend1;
    u32 unknown24;
} SpriteImageDrawState;

static inline void drawQuad(SpriteImage *image,SpriteImageQuad *quad,const SpriteImageUV *uv,f32 depth,s32 blend)
{
    f32 baseX=image->x,baseY;
    f32 x0=baseX+quad->x0,y0;
    f32 x1,y1,u0,u1,v0,v1;
    u32 color;
    lbl_80308E30[0].x=x0;
    baseY=image->y; y0=baseY+quad->y0;
    lbl_80308E30[0].z=depth; lbl_80308E30[0].y=y0;
    u0=uv->u0; lbl_80308E30[0].u=u0;
    v0=uv->v0; lbl_80308E30[0].v=v0;
    color=quad->color; lbl_80308E30[0].color=color;
    x1=baseX+quad->x1;
    lbl_80308E30[2].y=y0; lbl_80308E30[2].z=depth; lbl_80308E30[2].x=x1;
    u1=uv->u1; lbl_80308E30[2].u=u1; lbl_80308E30[2].v=v0; lbl_80308E30[2].color=color;
    lbl_80308E30[3].x=x1;
    y1=baseY+quad->y1;
    lbl_80308E30[3].z=depth; lbl_80308E30[3].u=u1; lbl_80308E30[3].y=y1;
    v1=uv->v1; lbl_80308E30[3].v=v1; lbl_80308E30[3].color=color;
    lbl_80308E30[1].x=x0;lbl_80308E30[1].y=y1;lbl_80308E30[1].z=depth;
    lbl_80308E30[1].u=u0;lbl_80308E30[1].v=v1;lbl_80308E30[1].color=color;
    fn_80291064(lbl_80308E30,4,blend);
}

/* [V] The signed-word conversion uses fsubs before fmadds. A local MWCC
 * float/double conversion probe confirms the f32 rounding at that boundary. */
static inline f32 indexedDepth(f32 step,u32 index,f32 base)
{
    return __fmadds(step,(f32)(s32)index,base);
}

static inline void renderQuads(SpriteImage *image,SpriteTextureList *texture,s32 blend,f32 depth,f32 rgb,f32 alpha,f32 step)
{
    SpriteTextureInfo *info=texture->entries[0].info;
    SpriteImageQuad *quad;
    SpriteImageUV *uv;
    u8 channels[4];
    u32 i,saved;
    f32 z;
    fn_80299040(texture); fn_80297DC8(*info->binding);
    for (i=0;i<image->count;++i) {
        z=priorityToDepth(indexedDepth(step,i,depth));
        quad=&image->quads[i]; saved=quad->color; uv=&image->uv[quad->uvIndex];
        colorScaleBrightnessAlpha(saved,channels,rgb,alpha);
        quad->color=((u32)channels[0]<<24)+((u32)channels[1]<<16)+((u32)channels[2]<<8)+channels[3];
        drawQuad(image,quad,uv,z,blend);
        quad->color=saved;
    }
}

/* NON_MATCHING: spriteDrawImageQuadsDefaultTexture - pass 1: explicit integer and floating ABI forwards hidden default texture and unit scales; register moves may differ. */
void spriteDrawImageQuadsDefaultTexture(SpriteImage *image,s32 flags,u32 mode,s32 blend,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageQuads(image,flags,mode,&lbl_80347568,blend,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawImageQuadsFineDepthDefaultTexture - pass 1: explicit integer and floating ABI forwards hidden default texture and unit scales; register moves may differ. */
void spriteDrawImageQuadsFineDepthDefaultTexture(SpriteImage *image,s32 flags,u32 mode,s32 blend,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageQuadsFineDepthWithState(image,flags,mode,&lbl_80347568,blend,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawImageQuadsWithStateDefaultTexture - pass 1: explicit integer and floating ABI forwards hidden default texture and unit scales; register moves may differ. */
void spriteDrawImageQuadsWithStateDefaultTexture(SpriteImage *image,s32 flags,u32 mode,s32 blend,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageQuadsWithState(image,flags,mode,&lbl_80347568,blend,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawImageQuads - pass 1: typed quad helper and scalar GQR2 conversions change allocation; color restoration, depth FMA and render-state order reviewed. */
void spriteDrawImageQuads(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,s32 blend,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    if (mapIsFieldModeFinishing()!=0) return;
    renderQuads(image,texture,blend,depth,rgb,alpha,0.05f);
}

/* NON_MATCHING: spriteDrawImageQuadsFineDepthWithState - pass 1: typed quad helper and scalar GQR2 conversions change allocation; color restoration, depth FMA and render-state order reviewed. */
void spriteDrawImageQuadsFineDepthWithState(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,s32 blend,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    SpriteImageDrawState state;
    if (mapIsFieldModeFinishing()!=0) return;
    drawStateInitDefault(&state); state.flags|=flags;
    if (mode==1) {state.blend0=8;state.blend1=10;}
    drawStatePush(&state);
    renderQuads(image,texture,blend,depth,rgb,alpha,0.0001f);
    drawStatePop(0);gfxApplyDrawState();
}

/* NON_MATCHING: spriteDrawImageQuadsWithState - pass 1: typed quad helper and scalar GQR2 conversions change allocation; color restoration, depth FMA and render-state order reviewed. */
void spriteDrawImageQuadsWithState(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,s32 blend,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    SpriteImageDrawState state;
    if (mapIsFieldModeFinishing()!=0) return;
    drawStateInitDefault(&state); state.flags|=flags;
    if (mode==1) {state.blend0=8;state.blend1=10;}
    drawStatePush(&state);
    renderQuads(image,texture,blend,depth,rgb,alpha,0.05f);
    drawStatePop(0);gfxApplyDrawState();
}

/* NON_MATCHING: spriteDrawImageTilesWithSharedTexture - pass 1: typed resource chain forwards three integer and six floating arguments; wrapper allocation may differ. */
void spriteDrawImageTilesWithSharedTexture(SpriteImage *image,s32 flags,u32 mode,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageTilesWithState(image,flags,mode,lbl_80347618->inner->texture,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawFieldImageTiles - pass 1: typed resource chain forwards three integer and six floating arguments; wrapper allocation may differ. */
void spriteDrawFieldImageTiles(SpriteImage *image,s32 flags,u32 mode,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageTiles(image,flags,mode,lbl_80347614->inner->texture,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawFieldImageTilesFineDepthWithState - pass 1: typed resource chain forwards three integer and six floating arguments; wrapper allocation may differ. */
void spriteDrawFieldImageTilesFineDepthWithState(SpriteImage *image,s32 flags,u32 mode,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageTilesFineDepthWithState(image,flags,mode,lbl_80347614->inner->texture,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawFieldImageTilesWithState - pass 1: typed resource chain forwards three integer and six floating arguments; wrapper allocation may differ. */
void spriteDrawFieldImageTilesWithState(SpriteImage *image,s32 flags,u32 mode,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageTilesWithState(image,flags,mode,lbl_80347614->inner->texture,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawImageTilesWithResource3 - pass 1: typed resource chain forwards three integer and six floating arguments; wrapper allocation may differ. */
void spriteDrawImageTilesWithResource3(SpriteImage *image,s32 flags,u32 mode,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageTilesWithAngleUnits(image,flags,mode,spriteTextureResource3->inner->texture,1.0f,1.0f,depth,angle,rgb,alpha); }

/* NON_MATCHING: spriteDrawImageTilesWithResource0 - pass 1: typed resource chain forwards three integer and six floating arguments; wrapper allocation may differ. */
void spriteDrawImageTilesWithResource0(SpriteImage *image,s32 flags,u32 mode,f32 depth,f32 angle,f32 rgb,f32 alpha)
{ spriteDrawImageTilesWithAngleUnits(image,flags,mode,spriteTextureResource0->inner->texture,1.0f,1.0f,depth,angle,rgb,alpha); }

static inline void clampSprite(f32 *depth,f32 *rgb,f32 *alpha)
{
    if (*depth>-1.0f) *depth=-1.0f;
    if (*rgb<0.0f) *rgb=0.0f;
    if (*alpha<0.0f) *alpha=0.0f;
    if (*alpha>1.0f) *alpha=1.0f;
}
static inline void spriteLoop(SpriteImage *image,SpriteTextureList *texture,spriteTile *tiles,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha,f32 step,s32 rawAngle)
{
    spriteTileDraw *sprite;
    drawArgbColor color;
    u32 i,flags;
    s32 converted;
    converted=rawAngle ? (s32)angle:(s32)(182.04445f*angle);
    for (i=0;i<image->count;++i) {
        ++lbl_8034761C;
        if (lbl_8034761C>0x7CF) lbl_8034761C=0;
        sprite=&spriteCommandPool[lbl_8034761C];
        sprite->textureList=texture;
        sprite->angle=converted;
        sprite->scaleX=scaleX;sprite->scaleY=scaleY;sprite->tiles=tiles;
        sprite->x=(image->x+image->quads[i].x0)+(f32)tiles[i].pivotX;
        sprite->y=(image->y+image->quads[i].y0)+(f32)tiles[i].pivotY;
        colorUnpackArgbScaled(image->quads[i].color,&color,rgb,alpha);
        njSetConstantMaterial(&color);
        flags=0x23;
        if (rawAngle && lbl_80347620==1) flags=3;
        spriteDrawTile(sprite,(s32)i,flags,priorityToDepth(indexedDepth(step,i,depth)));
    }
}

/* NON_MATCHING: spriteDrawImageTiles - Typed sprite loop differs in register allocation and color-conversion call placement. */
void spriteDrawImageTiles(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    spriteTile *tiles;
    if (mapIsFieldModeFinishing()!=0) return;
    if (!image || !image->uv || !image->quads || image->count<1) return;
    clampSprite(&depth,&rgb,&alpha);
    tiles=spriteBuildTiles(image);
    spriteLoop(image,texture,tiles,scaleX,scaleY,depth,angle,rgb,alpha,0.05f,0);
    if (tiles!=lbl_80311B00) memFreeStatic(tiles);
}

/* NON_MATCHING: spriteDrawImageTilesFineDepthWithState - Typed sprite loop differs in register allocation and color-conversion call placement. */
void spriteDrawImageTilesFineDepthWithState(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    spriteTile *tiles;
    SpriteImageDrawState state;
    if (mapIsFieldModeFinishing()!=0) return;
    if (!image || !image->uv || !image->quads || image->count<1) return;
    clampSprite(&depth,&rgb,&alpha);
    tiles=spriteBuildTiles(image);
    drawStateInitDefault(&state);state.flags|=flags;
    if (mode==1) {state.blend0=8;state.blend1=10;}
    drawStatePush(&state);
    spriteLoop(image,texture,tiles,scaleX,scaleY,depth,angle,rgb,alpha,0.0001f,0);
    drawStatePop(0);gfxApplyDrawState();
    if (tiles!=lbl_80311B00) memFreeStatic(tiles);
}

/* NON_MATCHING: spriteDrawImageTilesWithState - Typed sprite loop differs in register allocation and color-conversion call placement. */
void spriteDrawImageTilesWithState(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    spriteTile *tiles;
    SpriteImageDrawState state;
    if (mapIsFieldModeFinishing()!=0) return;
    if (!image || !image->uv || !image->quads || image->count<1) return;
    clampSprite(&depth,&rgb,&alpha);
    tiles=spriteBuildTiles(image);
    drawStateInitDefault(&state);state.flags|=flags;
    if (mode==1) {state.blend0=8;state.blend1=10;}
    drawStatePush(&state);
    spriteLoop(image,texture,tiles,scaleX,scaleY,depth,angle,rgb,alpha,0.05f,0);
    drawStatePop(0);gfxApplyDrawState();
    if (tiles!=lbl_80311B00) memFreeStatic(tiles);
}

/* NON_MATCHING: spriteDrawImageTilesWithAngleUnits - Typed sprite loop differs in register allocation and color-conversion call placement. */
void spriteDrawImageTilesWithAngleUnits(SpriteImage *image,s32 flags,u32 mode,SpriteTextureList *texture,
    f32 scaleX,f32 scaleY,f32 depth,f32 angle,f32 rgb,f32 alpha)
{
    spriteTile *tiles;
    SpriteImageDrawState state;
    if (mapIsFieldModeFinishing()!=0) return;
    if (!image || !image->uv || !image->quads || image->count<1) return;
    tiles=spriteBuildTiles(image);
    drawStateInitDefault(&state);state.flags|=flags;
    if (mode==1) {state.blend0=8;state.blend1=10;}
    drawStatePush(&state);
    clampSprite(&depth,&rgb,&alpha);
    spriteLoop(image,texture,tiles,scaleX,scaleY,depth,angle,rgb,alpha,0.0001f,1);
    drawStatePop(0);gfxApplyDrawState();
    if (tiles!=lbl_80311B00) memFreeStatic(tiles);
}

/* NON_MATCHING: imageIsValid - pass 1: typed validity predicate retains the unsigned count test; compiler comparison idiom may differ. */
u32 imageIsValid(const SpriteImage *image)
{
    if (!image) return 0;
    if (!image->uv) return 0;
    if (!image->quads) return 0;
    return image->count>=1;
}

/* NON_MATCHING: spriteReleaseTiles - pass 1: typed scratch-buffer comparison may change addressing. */
void spriteReleaseTiles(spriteTile *tiles)
{ if (tiles!=lbl_80311B00) memFreeStatic(tiles); }

static inline void makeTiles(const SpriteImage *image,spriteTile *tiles)
{
    u32 i;
    const SpriteImageQuad *quad;
    const SpriteImageUV *uv;
    for (i=0;i<image->count;++i) {
        quad=&image->quads[i]; uv=&image->uv[quad->uvIndex];
        tiles[i].width=quantizedShort(quad->x1-quad->x0);
        tiles[i].height=quantizedShort(quad->y1-quad->y0);
        /* Signed s16 input proves both divisions nonzero/nonoverflow. */
        tiles[i].pivotX=tiles[i].width/2; tiles[i].pivotY=tiles[i].height/2;
        tiles[i].u0=quantizedShort(256.0f*uv->u0);
        tiles[i].v0=quantizedShort(256.0f*uv->v0);
        tiles[i].u1=quantizedShort(256.0f*uv->u1);
        tiles[i].v1=quantizedShort(256.0f*uv->v1);
        tiles[i].textureIndex=(s16)uv->texture;
    }
}

/* NON_MATCHING: spriteBuildTiles - GQR5 stores are restored; typed tile iteration and temporary layout still differ. */
spriteTile *spriteBuildTiles(const SpriteImage *image)
{
    spriteTile *tiles;
    if (image->count<=15) tiles=lbl_80311B00;
    else tiles=memAllocStatic(image->count*0x14U);
    makeTiles(image,tiles);
    return tiles;
}

/* NON_MATCHING: spriteAllocImageTiles - GQR5 stores are restored; typed tile iteration and temporary layout still differ. */
spriteTile *spriteAllocImageTiles(const SpriteImage *image)
{
    spriteTile *tiles=memAllocStatic(image->count*0x14U);
    makeTiles(image,tiles);
    return tiles;
}

void colorUnpackArgbScaled(u32 packed,drawArgbColor *out,f32 rgb,f32 alpha)
{
    u8 channels[4];
    channels[0]=(u8)(packed>>24);channels[1]=(u8)(packed>>16);
    channels[2]=(u8)(packed>>8);channels[3]=(u8)packed;
    out->alpha=loadByte(&channels[0]);out->red=loadByte(&channels[1]);
    out->green=loadByte(&channels[2]);out->blue=loadByte(&channels[3]);
    out->alpha=alpha*(out->alpha/255.0f);out->red=rgb*(out->red/255.0f);
    out->green=rgb*(out->green/255.0f);out->blue=rgb*(out->blue/255.0f);
}

/* NON_MATCHING: colorScaleBrightnessAlpha - GQR2 loads and stores are restored; floating temporaries and scheduling still differ. */
void colorScaleBrightnessAlpha(u32 packed,u8 *out,f32 rgb,f32 alpha)
{
    u8 channels[4];
    drawArgbColor color;
    channels[0]=(u8)(packed>>24);channels[1]=(u8)(packed>>16);
    channels[2]=(u8)(packed>>8);channels[3]=(u8)packed;
    color.alpha=loadByte(&channels[0]);color.red=loadByte(&channels[1]);
    color.green=loadByte(&channels[2]);color.blue=loadByte(&channels[3]);
    color.alpha*=alpha;color.red*=rgb;color.green*=rgb;color.blue*=rgb;
    out[0]=quantizedByte(color.alpha);out[1]=quantizedByte(color.red);
    out[2]=quantizedByte(color.green);out[3]=quantizedByte(color.blue);
}

/* NON_MATCHING: spriteAllocCommand - pass 1: typed sprite-ring indexing may change address calculation; unsigned wrap and post-increment selection retained. */
spriteTileDraw *spriteAllocCommand(void)
{
    ++lbl_8034761C;
    if (lbl_8034761C>0x7CF) lbl_8034761C=0;
    return &spriteCommandPool[lbl_8034761C];
}

/* NON_MATCHING: mldReleaseFieldSprite00 - pass 1: typed resource chain retains post-release global reload and final zero store. */
void mldReleaseFieldSprite00(void)
{
    if (lbl_80347614) {
        texListRelease(lbl_80347614->inner->texture,1);
        memFree(lbl_80347614);lbl_80347614=0;
    }
}

/* NON_MATCHING: mldLoadFieldSprite00 - pass 1: external five-word name copy is represented by a local aggregate; no initialized text is owned here. */
void mldLoadFieldSprite00(void)
{
    struct {u32 words[5];} name;
    name.words[0]=lbl_802C4478[0];name.words[1]=lbl_802C4478[1];
    name.words[2]=lbl_802C4478[2];name.words[3]=lbl_802C4478[3];name.words[4]=lbl_802C4478[4];
    lbl_80347614=mldLoadFile((const char *)&name);
    texLoadTexList(lbl_80347614->inner->texture);
}

/* NON_MATCHING: spriteReleaseSharedResources - pass 1: typed resource cleanup retains all global reloads and archive teardown calls. */
void spriteReleaseSharedResources(void)
{
    if (spriteTextureResource0) {
        texListRelease(spriteTextureResource0->inner->texture,1);
        memFree(spriteTextureResource0);spriteTextureResource0=0;
    }
    if (lbl_80347628) {spriteImageArchiveReleaseBuffers(lbl_80347628);lbl_80347628=0;}
    if (lbl_8034762C) {spriteImageArchiveReleaseBuffers(lbl_8034762C);lbl_8034762C=0;}
    if (spriteTextureResource3) {
        texListRelease(spriteTextureResource3->inner->texture,1);
        memFree(spriteTextureResource3);spriteTextureResource3=0;
    }
}

/* NON_MATCHING: spriteLoadSharedResources - pass 1: typed setup preserves the four resource IDs and allocation-before-initialization ABI. */
void spriteLoadSharedResources(void)
{
    spriteTextureResource0=mldLoadAramSlot(0);texLoadTexList(spriteTextureResource0->inner->texture);
    lbl_80347628=fn_801E1C7C(0x14);spriteImageArchiveLoadEntry(lbl_80347628,1);
    lbl_8034762C=fn_801E1C7C(0x14);spriteImageArchiveLoadEntry(lbl_8034762C,2);
    spriteTextureResource3=mldLoadAramSlot(3);texLoadTexList(spriteTextureResource3->inner->texture);
}

/* NON_MATCHING: spriteInitCommandPool - pass 1: typed ring allocation preserves size and unconditional index reset. */
void spriteInitCommandPool(void)
{
    if (!spriteCommandPool) spriteCommandPool=memAllocStatic(0xFA00);
    lbl_8034761C=0xFFFFFFFF;
}

/* NON_MATCHING: spriteFreeCommandPool - pass 1: typed pointer cleanup has not received a second matching form. */
void spriteFreeCommandPool(void)
{
    if (spriteCommandPool) {memFreeStatic(spriteCommandPool);spriteCommandPool=0;}
}

/* NON_MATCHING: spriteImageArchiveGetImage - pass 1: typed archive lookup returns the image pointer consumed by actual callers; unsigned index arithmetic retained. */
SpriteImage *spriteImageArchiveGetImage(const SpriteImageArchive *archive,s32 index)
{ return (SpriteImage *)(archive->images+archive->offsets[(u32)index]); }

/* NON_MATCHING: spriteImageArchiveReleaseBuffers - pass 1: typed archive fields retain the unconditional allocation release and conditional cache release. */
void spriteImageArchiveReleaseBuffers(SpriteImageArchive *archive)
{
    if (archive) {
        if (archive->offsets) archive->offsets=0;
        if (archive->cache) {memFree(archive->cache);archive->cache=0;}
        memFree(archive->allocation);archive->allocation=0;
    }
}

/* NON_MATCHING: spriteImageArchiveReleaseCache - pass 1: typed field accesses preserve cache-only teardown, including the original null-input contract. */
void spriteImageArchiveReleaseCache(SpriteImageArchive *archive)
{
    if (archive->offsets) archive->offsets=0;
    if (archive->cache) {memFree(archive->cache);archive->cache=0;}
}

static inline void initializeArchive(SpriteImageArchive *archive)
{
    u32 i;
    SpriteImage *image;
    archive->count=(s32)archive->allocation[0];
    archive->images=(u8 *)archive->allocation+(((u32)archive->count+1U)<<2);
    archive->offsets=archive->allocation+1;
    archive->cache=fn_801E1C7C((u32)archive->count<<2);
    for (i=0;(s32)i<archive->count;++i) archive->cache[i]=0;
    for (i=0;(s32)i<archive->count;++i) {
        image=(SpriteImage *)(archive->images+archive->offsets[i]);
        image->uv=(SpriteImageUV *)archive->images;
        /* Serialized quads are a relative byte offset until relocation. */
        image->quads=(SpriteImageQuad *)((u8 *)archive->allocation+(u32)image->quads);
    }
}

/* NON_MATCHING: spriteImageArchiveInitFromBuffer - pass 1: typed archive initialization preserves signed loop bounds, word-wrap size arithmetic and the two relocation bases. */
void spriteImageArchiveInitFromBuffer(SpriteImageArchive *archive,u32 *allocation)
{ archive->allocation=allocation;initializeArchive(archive); }

/* NON_MATCHING: spriteImageArchiveLoadEntry - pass 1: typed shared archive initializer changes inlining; actual integer resource ID ABI and both relocations retained. */
void spriteImageArchiveLoadEntry(SpriteImageArchive *archive,s32 id)
{ archive->allocation=aramLoadEntry(id);initializeArchive(archive); }

/* NON_MATCHING: spriteImageArchiveLoadFile - pass 1: typed archive initializer changes inlining; file-name ABI and both relocation bases retained. */
void spriteImageArchiveLoadFile(SpriteImageArchive *archive,const char *name)
{ archive->allocation=akFioLoadFile(name);initializeArchive(archive); }

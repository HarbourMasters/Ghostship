#ifndef SHADOW_H
#define SHADOW_H

#include <libultra/types.h>
#include <libultra/gbi.h>

/**
 * Shadow types. Shadows are circles, squares, or hardcoded rectangles, and
 * can be composed of either 4 or 9 vertices.
 */
enum ShadowType {
    SHADOW_CIRCLE_9_VERTS = 0,
    SHADOW_CIRCLE_4_VERTS = 1,
    SHADOW_CIRCLE_4_VERTS_FLAT_UNUSED = 2,
    SHADOW_SQUARE_PERMANENT = 10,
    SHADOW_SQUARE_SCALABLE = 11,
    SHADOW_SQUARE_TOGGLABLE = 12,
    /**
     * This defines an offset after which rectangular shadows with custom
     * widths and heights can be defined.
     */
    SHADOW_RECTANGLE_HARDCODED_OFFSET = 50,
    SHADOW_RECTANGLE_WHOMP = SHADOW_RECTANGLE_HARDCODED_OFFSET + 1,
    SHADOW_CIRCLE_PLAYER = 99
};

/**
 * Flag for if Mario is on a flying carpet.
 */
extern_s s8 sMarioOnFlyingCarpet;

/**
 * The surface type below the current shadow.
 */
extern_s s16 sSurfaceTypeBelowShadow;

/**
 * Flag for if the current shadow is above water or lava.
 */
extern_s s8 gShadowAboveWaterOrLava;

/**
 * Flag for if Mario is on ice or a flying carpet.
 */
extern_s s8 gMarioOnIceOrCarpet;

/**
 * Floor height of the most recently computed shadow. Used by the interpolation
 * system to anchor the shadow matrix at floor level so sub-frame renders keep
 * the shadow on the ground even when the object Y is being interpolated.
 */
extern_s f32 gShadowFloorHeight;

/**
 * Given the (x, y, z) location of an object, create a shadow below that object
 * with the given initial solidity and "shadowType" (described above).
 */
Gfx *create_shadow_below_xyz(f32 xPos, f32 yPos, f32 zPos, s16 shadowScale, u8 shadowSolidity, s8 shadowType);

#endif // SHADOW_H

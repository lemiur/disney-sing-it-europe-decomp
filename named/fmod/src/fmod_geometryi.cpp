// fmod_geometryi.cpp -- Geometry: polygons that hold back sound.
#include "fmod_geometryi.h"

namespace FMOD
{
/*
================
GeometryI::setPosition
================
*/
FMOD_RESULT GeometryI::setPosition(const FMOD_VECTOR *position)
{
    if (!position)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (mPosition.x != position->x || mPosition.y != position->y || mPosition.z != position->z)
    {
        mPosition = *position;
        mGeometryMgr->mUnknown04 = true;
        if (!mToUpdate)
        {
            mToUpdate = true;
            mNextToUpdate = mGeometryMgr->mFirstToUpdate;
            mGeometryMgr->mFirstToUpdate = this;
        }
    }

    return FMOD_OK;
}
}

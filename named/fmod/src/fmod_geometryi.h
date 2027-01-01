// fmod_geometryi.h -- The object behind a Geometry handle.
#ifndef FMOD_GEOMETRYI_H
#define FMOD_GEOMETRYI_H

#include "fmod.hpp"
#include "fmod_plugin.h"

namespace FMOD
{
class GeometryI;

// keeps all geometry of a system
class GeometryMgr
{
public:
    int mUnknown00;
    bool mUnknown04;            // set when something moved
    char mUnknown05[0x10 - 0x05];
    GeometryI *mFirstToUpdate;  // our name; +0x10
    float mMaxWorldSize;        // our name; +0x14

    float getMaxWorldSize() // inline: our name
    {
        return mMaxWorldSize;
    }
};

class GeometryI : public LinkedListNode
{
public:
    static FMOD_RESULT validate(Geometry *geometry, GeometryI **geometryi);
    FMOD_RESULT addPolygon(float, float, bool, int, FMOD_VECTOR const*, int*);
    FMOD_RESULT getActive(bool*);
    FMOD_RESULT getMaxPolygons(int*, int*);
    FMOD_RESULT getNumPolygons(int*);
    FMOD_RESULT getPolygonAttributes(int, float*, float*, bool*);
    FMOD_RESULT getPolygonNumVertices(int, int*);
    FMOD_RESULT getPolygonVertex(int, int, FMOD_VECTOR*);
    FMOD_RESULT getPosition(FMOD_VECTOR*);
    FMOD_RESULT getRotation(FMOD_VECTOR*, FMOD_VECTOR*);
    FMOD_RESULT getScale(FMOD_VECTOR*);
    FMOD_RESULT getUserData(void**);
    FMOD_RESULT release();
    FMOD_RESULT save(void*, int*);
    FMOD_RESULT setActive(bool);
    FMOD_RESULT setPolygonAttributes(int, float, float, bool);
    FMOD_RESULT setPolygonVertex(int, int, FMOD_VECTOR const*);
    FMOD_RESULT setPosition(FMOD_VECTOR const*);
    FMOD_RESULT setRotation(FMOD_VECTOR const*, FMOD_VECTOR const*);
    FMOD_RESULT setScale(FMOD_VECTOR const*);
    FMOD_RESULT setUserData(void*);

    GeometryMgr *mGeometryMgr;  // our name; +0x0c
    char mUnknown10[0x68 - 0x10];
    FMOD_VECTOR mPosition;      // our name; +0x68
    char mUnknown74[0xFC - 0x74];
    GeometryI *mNextToUpdate;   // our name; +0xfc
    bool mToUpdate;             // our name; +0x100
};
}

#endif

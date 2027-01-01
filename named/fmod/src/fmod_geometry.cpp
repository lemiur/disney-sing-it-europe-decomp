// fmod_geometry.cpp -- The public Geometry: each method finds the object behind the handle and asks it.
#include "fmod_geometryi.h"

using namespace FMOD;

/*
================
Geometry::release
================
*/
FMOD_RESULT Geometry::release()
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->release();
}

/*
================
Geometry::addPolygon
================
*/
FMOD_RESULT Geometry::addPolygon(float directocclusion, float reverbocclusion, bool doublesided, int numvertices, FMOD_VECTOR const *vertices, int *polygonindex)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->addPolygon(directocclusion, reverbocclusion, doublesided, numvertices, vertices, polygonindex);
}

/*
================
Geometry::getNumPolygons
================
*/
FMOD_RESULT Geometry::getNumPolygons(int *numpolygons)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getNumPolygons(numpolygons);
}

/*
================
Geometry::getMaxPolygons
================
*/
FMOD_RESULT Geometry::getMaxPolygons(int *maxpolygons, int *maxvertices)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getMaxPolygons(maxpolygons, maxvertices);
}

/*
================
Geometry::getPolygonNumVertices
================
*/
FMOD_RESULT Geometry::getPolygonNumVertices(int index, int *numvertices)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getPolygonNumVertices(index, numvertices);
}

/*
================
Geometry::setPolygonVertex
================
*/
FMOD_RESULT Geometry::setPolygonVertex(int index, int vertexindex, FMOD_VECTOR const *vertex)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setPolygonVertex(index, vertexindex, vertex);
}

/*
================
Geometry::getPolygonVertex
================
*/
FMOD_RESULT Geometry::getPolygonVertex(int index, int vertexindex, FMOD_VECTOR *vertex)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getPolygonVertex(index, vertexindex, vertex);
}

/*
================
Geometry::setPolygonAttributes
================
*/
FMOD_RESULT Geometry::setPolygonAttributes(int index, float directocclusion, float reverbocclusion, bool doublesided)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setPolygonAttributes(index, directocclusion, reverbocclusion, doublesided);
}

/*
================
Geometry::getPolygonAttributes
================
*/
FMOD_RESULT Geometry::getPolygonAttributes(int index, float *directocclusion, float *reverbocclusion, bool *doublesided)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getPolygonAttributes(index, directocclusion, reverbocclusion, doublesided);
}

/*
================
Geometry::setActive
================
*/
FMOD_RESULT Geometry::setActive(bool active)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setActive(active);
}

/*
================
Geometry::getActive
================
*/
FMOD_RESULT Geometry::getActive(bool *active)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getActive(active);
}

/*
================
Geometry::setRotation
================
*/
FMOD_RESULT Geometry::setRotation(FMOD_VECTOR const *forward, FMOD_VECTOR const *up)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setRotation(forward, up);
}

/*
================
Geometry::getRotation
================
*/
FMOD_RESULT Geometry::getRotation(FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getRotation(forward, up);
}

/*
================
Geometry::setPosition
================
*/
FMOD_RESULT Geometry::setPosition(FMOD_VECTOR const *position)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setPosition(position);
}

/*
================
Geometry::getPosition
================
*/
FMOD_RESULT Geometry::getPosition(FMOD_VECTOR *position)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getPosition(position);
}

/*
================
Geometry::setScale
================
*/
FMOD_RESULT Geometry::setScale(FMOD_VECTOR const *scale)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setScale(scale);
}

/*
================
Geometry::getScale
================
*/
FMOD_RESULT Geometry::getScale(FMOD_VECTOR *scale)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getScale(scale);
}

/*
================
Geometry::save
================
*/
FMOD_RESULT Geometry::save(void *data, int *datasize)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->save(data, datasize);
}

/*
================
Geometry::setUserData
================
*/
FMOD_RESULT Geometry::setUserData(void *userdata)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->setUserData(userdata);
}

/*
================
Geometry::getUserData
================
*/
FMOD_RESULT Geometry::getUserData(void **userdata)
{
    GeometryI *geometryi;
    FMOD_RESULT result = GeometryI::validate(this, &geometryi);
    if (result != FMOD_OK)
    {
        return result;
    }
    return geometryi->getUserData(userdata);
}

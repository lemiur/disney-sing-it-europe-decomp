// Carousel.h -- cards and state for a scrolling menu carousel

#include "game.h"

namespace Frontend
{
/*
================
CarouselCard::CarouselCard

A card starts with the given id at the origin, with zero rotation and scale, no texture and no user data
================
*/
inline CarouselCard::CarouselCard(unsigned int card_id)
{
    id = card_id;
    position.SetXYZ(0.0f, 0.0f, 0.0f);
    rotation.SetXYZ(0.0f, 0.0f, 0.0f);
    scale = 0.0f;
    texture = 0;
    userData = NULL;
}

/*
================
CarouselCard::Copy

Copies all fields from another card into this one
================
*/
inline void CarouselCard::Copy(const CarouselCard &card)
{
    id = card.id;
    position = card.position;
    rotation = card.rotation;
    scale = card.scale;
    texture = card.texture;
    userData = card.userData;
}

/*
================
CarouselCard::operator==

Returns whether two cards have the same id
================
*/
inline bool CarouselCard::operator==(const CarouselCard &card) const
{
    return id == card.id;
}

/*
================
Carousel::IsCarouselMoving
================
*/
inline bool Carousel::IsCarouselMoving() const
{
    return m_moving;
}

/*
================
z_order_compare

Returns true when lhs has a larger X position than rhs, sorting cards in descending X order
================
*/
inline bool z_order_compare(CarouselCard *lhs, CarouselCard *rhs)
{
    return rhs->position.GetX() < lhs->position.GetX();
}
}

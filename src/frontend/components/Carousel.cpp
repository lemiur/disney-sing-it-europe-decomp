// Carousel.cpp -- scrolling 3D ring of selectable cards in front-end menus

#include "game.h"
#include "zoeMath.h"
#include "MatrixOperations.h"

static float gTimeThroughSoundEvent = 0.0f;
static Audio::PlaybackEvent *gLastEvent;

namespace Frontend
{
bool z_order_compare(CarouselCard *, CarouselCard *);

/*
================
Carousel::Carousel

Allocates the six visible card slots and sets the default snap attraction and scroll speed
================
*/
Carousel::Carousel()
{
    CreateVisibleCards();
    m_attract = 7.0f;
    m_speed = 100.0f;
}

/*
================
Carousel::~Carousel

Frees every item card and visible card slot
================
*/
Carousel::~Carousel()
{
    RemoveAllItemCards();
    RemoveAllVisibleCards();
}

/*
================
Carousel::OnEnter

Resets movement state, lays out the visible cards around the carousel, and checks widescreen mode
================
*/
void Carousel::OnEnter()
{
    m_autoMoving = MOVE_NONE;
    m_inputThisFrame = false;
    m_moving = false;
    ResetVisibleCards();
    UpdateVisibleCardsPositions();
    m_wideScreenDisplay = IsWidescreenDisplay();
}

/*
================
Carousel::OnExit
================
*/
void Carousel::OnExit()
{
}

/*
================
Carousel::UpdateInput

Scrolls the carousel from player one's left stick, D-pad, or wheel input
================
*/
void Carousel::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        m_inputThisFrame = true;
        float analogue_y_axis = pad->GetAxisValue(zoePad::Pad::kLeftStick, zoePad::Pad::kYAxis);
        static const float threshold = 0.5f;
        static const float maxValue = 1.5f;
        static const float multiplier = 4.0f;
        if (analogue_y_axis > threshold)
        {
            analogue_y_axis -= threshold;
            analogue_y_axis *= analogue_y_axis;
            analogue_y_axis *= multiplier;
            analogue_y_axis *= maxValue;
            MoveCardsDown(analogue_y_axis);
        }
        else if (analogue_y_axis < -threshold)
        {
            analogue_y_axis += threshold;
            analogue_y_axis *= analogue_y_axis;
            analogue_y_axis *= multiplier;
            analogue_y_axis *= maxValue;
            MoveCardsUp(fabs(analogue_y_axis));
        }
        else if (pad->IsHeld(zoePad::Pad::kUp))
        {
            MoveCardsUp(maxValue);
        }
        else if (pad->IsHeld(zoePad::Pad::kDown))
        {
            MoveCardsDown(maxValue);
        }
        else if (pad->GetWheelDelta() < 0)
        {
            MoveCardsUp(1.0f);
        }
        else if (pad->GetWheelDelta() > 0)
        {
            MoveCardsDown(1.0f);
        }
        else
        {
            m_inputThisFrame = false;
        }
    }
}

/*
================
Carousel::Update

Advances automatic card scrolling and refreshes the visible card transforms
================
*/
void Carousel::Update(const float elapsed)
{
    MoveCardsAutomatic();
    UpdateVisibleCardsPositions();
}

/*
================
Carousel::Render

Draws the six visible cards from the back to the front in perspective, in a part of the screen, with the given opacity (0 to 1)
================
*/
void Carousel::Render(const float alpha)
{
    unsigned int color = 0xFFFFFF00;
    unsigned int color_alpha = (unsigned int) (alpha * 255.0f);
    color |= color_alpha;
    zoeGlColor(color);
    float width = (float) zoeGlDisplayWidth() * 0.94f;
    float height = (float) zoeGlDisplayHeight() * 0.65f;
    float x = (float) zoeGlDisplayWidth() * 0.03f;
    float y = (float) zoeGlDisplayHeight() * 0.125f;
    zoeGlSetViewport((int) x, (int) y, (int) width, (int) height);
    zoeGlMatrixMode(2);
    zoeGlPushMatrix();
    zoeGlLoadIdentity();
    zoeGlUpdateMatrix();
    if (m_wideScreenDisplay)
    {
        float aspect = 1.7777777f;
        PushPerspectiveMatrix(45.0f, aspect, 0.1f, 100.0f);
    }
    else
    {
        float aspect = 1.3333333f;
        PushPerspectiveMatrix(45.0f, aspect, 0.1f, 100.0f);
    }
    zoeGlSetMipMapping(1);
    std::vector<CarouselCard*> z_order;
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        z_order.push_back(m_visibleCards[num]);
    }
    std::sort(z_order.begin(), z_order.end(), z_order_compare);
    for (std::vector<CarouselCard*>::iterator it = z_order.begin(); it != z_order.end(); ++it)
    {
        CarouselCard *card = *it;
        zoeGlMatrixMode(3);
        zoeGlPushMatrix();
        zoeGlLoadIdentity();
        zoeGlTranslate(0.0f, card->position.GetY(), -12.7f - card->position.GetX());
        zoeGlRotateX(card->rotation.GetX());
        zoeGlRotateY(180.0f);
        zoeGlRotateZ(180.0f);
        zoeGlUpdateMatrix();
        zoeGlSetTexture(card->texture);
        zoeGlDrawSpriteC(0.0f, 0.0f, 0.0f, card->scale * 1.96f, card->scale * 1.71f);
        zoeGlPopMatrix();
        zoeGlUpdateMatrix();
    }
    zoeGlSetMipMapping(0);
    PopProjectionMatrix();
    zoeGlMatrixMode(2);
    zoeGlPopMatrix();
    zoeGlUpdateMatrix();
    zoeGlSetViewport(0, 0, zoeGlDisplayWidth(), zoeGlDisplayHeight());
    zoeGlColor(0xFFFFFFFF);
}

/*
================
Carousel::AddItemCard

Creates a new item card with the given texture and user data and appends it to the carousel
================
*/
void Carousel::AddItemCard(unsigned int texture, void *userData)
{
    CarouselCard *card = new CarouselCard(GetNumItemCards());
    card->texture = texture;
    card->userData = userData;
    m_carouselItemCards.push_back(card);
}

/*
================
Carousel::GetItemCard

Returns the item card at the given index
================
*/
CarouselCard *Carousel::GetItemCard(unsigned int num)
{
    ASSERT(286, num < GetNumItemCards ());
    CarouselCard *card = m_carouselItemCards[num];
    return card;
}

/*
================
Carousel::GetNumItemCards

Returns the number of item cards in the carousel
================
*/
unsigned int Carousel::GetNumItemCards() const
{
    unsigned int size = m_carouselItemCards.size();
    return size;
}

/*
================
Carousel::RemoveAllItemCards

Deletes all item cards and empties the carousel list
================
*/
void Carousel::RemoveAllItemCards()
{
    for (unsigned int num = 0; num < GetNumItemCards(); num++)
    {
        delete m_carouselItemCards[num];
        m_carouselItemCards[num] = NULL;
    }
    m_carouselItemCards.clear();
}

/*
================
Carousel::GetSelectedItemCardUserData

Returns the user data of the centred card when idle, or of the target item card while auto-moving
================
*/
void *Carousel::GetSelectedItemCardUserData()
{
    CarouselCard *card = NULL;
    if (m_autoMoving == MOVE_NONE)
    {
        int num = GetClosestCardToCenterNum();
        card = m_visibleCards[num];
    }
    else
    {
        unsigned int index = m_selectedItemCard;
        ASSERT(332, index < m_carouselItemCards.size());
        card = m_carouselItemCards[index];
    }
    return card->userData;
}

/*
================
Carousel::GetSelectedItemCardTexture

Returns the texture handle of the centred card when idle, or of the target item card while auto-moving
================
*/
unsigned int Carousel::GetSelectedItemCardTexture()
{
    CarouselCard *card = NULL;
    if (m_autoMoving == MOVE_NONE)
    {
        int num = GetClosestCardToCenterNum();
        card = m_visibleCards[num];
    }
    else
    {
        unsigned int index = m_selectedItemCard;
        ASSERT(355, index < m_carouselItemCards.size());
        card = m_carouselItemCards[index];
    }
    return card->texture;
}

/*
================
Carousel::MoveCardsUpToNext

Starts automatic upward scrolling toward the next card
================
*/
void Carousel::MoveCardsUpToNext()
{
    m_autoMoving = MOVE_UP;
    m_moving = true;
}

/*
================
Carousel::MoveCardsDownToNext

Starts automatic downward scrolling toward the next card
================
*/
void Carousel::MoveCardsDownToNext()
{
    m_autoMoving = MOVE_DOWN;
    m_moving = true;
}

/*
================
Carousel::MoveCardsDown

Scrolls the visible cards downward by the given speed multiplier, recycling wrapped cards to the next item
================
*/
void Carousel::MoveCardsDown(float amount)
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        m_visibleCardsZDist[num] -= m_speed * GetPrevFrameTime() * amount;
        if (m_visibleCardsZDist[num] < 0.0f)
        {
            m_visibleCardsZDist[num] += 180.0f;
            int bottomCard = num - 1;
            if (bottomCard < 0)
            {
                bottomCard = NUM_VISIBLE_CARDS - 1;
            }
            GetNextCard(*m_visibleCards[bottomCard], *m_visibleCards[num]);
            UpdateVisibleCardsPositions();
        }
    }
    PlaySoundEvent(amount);
    m_moving = true;
}

/*
================
Carousel::PlaySoundEvent

Plays the fast carousel scroll sound while scrolling above speed 1, spaced out by a short cooldown unless the event changes
================
*/
void Carousel::PlaySoundEvent(float vel)
{
    gTimeThroughSoundEvent += GetPrevFrameTime();
    float resetTime = 1.0f;
    Audio::PlaybackEvent *pEvent;
    if (vel > 1.0f)
    {
        resetTime = 0.1213f;
        pEvent = g_FE->GetSoundEvent(kFrontEndSoundCAR_FAST);
    }
    else
    {
        resetTime = 0.389f;
        pEvent = NULL;
    }
    bool triggerEventAgain = gTimeThroughSoundEvent > resetTime;
    if (pEvent != gLastEvent)
    {
        triggerEventAgain = true;
    }
    if (pEvent != NULL && triggerEventAgain)
    {
        StaticSingleton<Audio::SoundInterface>::Instance().Play(pEvent);
        gTimeThroughSoundEvent = 0.0f;
        gLastEvent = pEvent;
    }
}

/*
================
Carousel::MoveCardsUp

Scrolls the visible cards upward by the given speed multiplier, recycling wrapped cards to the previous item
================
*/
void Carousel::MoveCardsUp(float amount)
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        m_visibleCardsZDist[num] += m_speed * GetPrevFrameTime() * amount;
        if (m_visibleCardsZDist[num] > 180.0f)
        {
            // guess: 0.0f: the angle at which the circle starts again
            m_visibleCardsZDist[num] = m_visibleCardsZDist[num] - 180.0f + 0.0f;
            int topCard = num + 1;
            if (topCard >= NUM_VISIBLE_CARDS)
            {
                topCard = 0;
            }
            GetPreviousCard(*m_visibleCards[topCard], *m_visibleCards[num]);
            UpdateVisibleCardsPositions();
        }
    }
    PlaySoundEvent(amount);
    m_moving = true;
}

/*
================
Carousel::MoveCardsAutomatic

Pulls the visible cards toward the centre when idle, stopping once the closest
card is within 0.05 degrees of centre. Clears the per-frame input flag.
================
*/
void Carousel::MoveCardsAutomatic()
{
    // an automatic move to the next card has nothing to do here
    if (m_autoMoving == MOVE_DOWN)
    {
    }
    else if (m_autoMoving == MOVE_UP)
    {
    }
    else if (!m_inputThisFrame)
    {
        int card_num = GetClosestCardToCenterNum();
        if (m_visibleCardsZDist[card_num] > 90.05f || m_visibleCardsZDist[card_num] < 89.95f)
        {
            float difference = 90.0f - m_visibleCardsZDist[card_num];
            float speed = m_attract * (GetPrevFrameTime() * difference);
            for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
            {
                m_visibleCardsZDist[num] += speed;
            }
            UpdateVisibleCardsPositions();
            m_moving = true;
        }
        else if (m_visibleCardsZDist[card_num] < 90.05f && m_visibleCardsZDist[card_num] > 89.95f)
        {
            // BUG: difference isn't used, so the cards aren't moved to exactly 90 degrees
            float difference = 90.0f - m_visibleCardsZDist[card_num];
            for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
            {
                m_visibleCardsZDist[num] = fabs(m_visibleCardsZDist[num]);
            }
            UpdateVisibleCardsPositions();
            m_moving = false;
        }
        else
        {
            m_moving = false;
        }
    }
    m_inputThisFrame = false;
}

/*
================
Carousel::GetNextCard

Copies the item card that follows curentCard in the carousel list, wrapping around to the first card, into nextCard
================
*/
void Carousel::GetNextCard(CarouselCard &curentCard, CarouselCard &nextCard)
{
    unsigned int index = GetItemCardNum(curentCard);
    index++;
    if (index >= m_carouselItemCards.size())
    {
        index = 0;
    }
    ASSERT(551, index < m_carouselItemCards.size());
    CarouselCard *next = m_carouselItemCards[index];
    ASSERT(553, next);
    nextCard.Copy(*next);
}

/*
================
Carousel::GetPreviousCard

Copies the item card that precedes curentCard in the carousel list, wrapping around to the last card, into prevCard
================
*/
void Carousel::GetPreviousCard(CarouselCard &curentCard, CarouselCard &prevCard)
{
    unsigned int index = GetItemCardNum(curentCard);
    if (index == 0)
    {
        index = m_carouselItemCards.size();
    }
    index--;
    ASSERT(569, index < m_carouselItemCards.size());
    CarouselCard *prev = m_carouselItemCards[index];
    ASSERT(571, prev);
    prevCard.Copy(*prev);
}

/*
================
Carousel::GetClosestCardToCenterNum

Returns the visible card slot index whose angle is nearest to the centre at 90 degrees
================
*/
int Carousel::GetClosestCardToCenterNum()
{
    int num = 0;
    int closest = 0;
    float closestDistance = 1000000.0f;
    do
    {
        float distance = fabs(90.0f - m_visibleCardsZDist[num]);
        if (distance < closestDistance)
        {
            closestDistance = distance;
            closest = num;
        }
        num++;
    } while (num < NUM_VISIBLE_CARDS);
    return closest;
}

/*
================
Carousel::GetCardByZDistance

Returns the first visible card whose X position is within 1 unit of distance, or NULL if none matches
================
*/
CarouselCard *Carousel::GetCardByZDistance(float distance)
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        if (m_visibleCards[num]->position.GetX() > distance - 1.0f && m_visibleCards[num]->position.GetX() < distance + 1.0f)
        {
            return m_visibleCards[num];
        }
    }
    ASSERT(635, 0);
    return NULL;
}

/*
================
Carousel::GetItemCardNum

Returns the index of the item card matching card, or 0 after asserting if it is not found
================
*/
unsigned int Carousel::GetItemCardNum(CarouselCard &card)
{
    for (unsigned int num = 0; num < GetNumItemCards(); num++)
    {
        if (*m_carouselItemCards[num] == card)
        {
            return num;
        }
    }
    ASSERT(654, 0);
    return 0;
}

/*
================
Carousel::GetVisibleCardNum

Returns the visible slot index of the card matching card, or 0 after asserting if it is not found
================
*/
int Carousel::GetVisibleCardNum(CarouselCard &card)
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        if (*m_visibleCards[num] == card)
        {
            return num;
        }
    }
    ASSERT(673, 0);
    return 0;
}

/*
================
Carousel::CreateVisibleCards

Allocates the six visible card slots
================
*/
void Carousel::CreateVisibleCards()
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        m_visibleCards[num] = new CarouselCard(0);
    }
}

/*
================
Carousel::RemoveAllVisibleCards

Deletes the six visible card slots and clears their pointers
================
*/
void Carousel::RemoveAllVisibleCards()
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        delete m_visibleCards[num];
        m_visibleCards[num] = NULL;
    }
}

/*
================
Carousel::ResetVisibleCards

Spaces the six visible card slots evenly every 30 degrees, resets the selection to the first item, and fills the slots from the item cards
================
*/
void Carousel::ResetVisibleCards()
{
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        float startPos = (float) num * 30.0f;
        m_visibleCardsZDist[num] = startPos;
    }
    m_selectedItemCard = 0;
    if (GetNumItemCards() >= 3)
    {
        m_visibleCards[0]->Copy(*GetItemCard(GetNumItemCards() - 3));
        m_visibleCards[1]->Copy(*GetItemCard(GetNumItemCards() - 2));
        m_visibleCards[2]->Copy(*GetItemCard(GetNumItemCards() - 1));
        m_visibleCards[3]->Copy(*GetItemCard(0));
        m_visibleCards[4]->Copy(*GetItemCard(1));
        m_visibleCards[5]->Copy(*GetItemCard(2));
    }
    else if (GetNumItemCards() == 2)
    {
        m_visibleCards[0]->Copy(*GetItemCard(1));
        m_visibleCards[1]->Copy(*GetItemCard(0));
        m_visibleCards[2]->Copy(*GetItemCard(1));
        m_visibleCards[3]->Copy(*GetItemCard(0));
        m_visibleCards[4]->Copy(*GetItemCard(1));
        m_visibleCards[5]->Copy(*GetItemCard(0));
    }
    else if (GetNumItemCards() == 1)
    {
        for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
        {
            m_visibleCards[num]->Copy(*GetItemCard(0));
        }
    }
    else
    {
        // BUG: string literal is always non-null so the assertion never triggers; meant 0
        ASSERT(746, "You must have at least 1 cards in the carousel.");
    }
}

/*
================
Carousel::UpdateVisibleCardsPositions

Places the six visible cards along a vertical circle of radius 3.8 and interpolates each card's tilt and centre highlight scale from its angle
================
*/
void Carousel::UpdateVisibleCardsPositions()
{
    static const zoeMath::vector3 rot_top_start(-90.0f, 0.0f, 0.0f);
    static const zoeMath::vector3 rot_top_end(0.0f, 0.0f, 0.0f);
    static const zoeMath::vector3 rot_bottom_start(0.0f, 0.0f, 0.0f);
    static const zoeMath::vector3 rot_bottom_end(90.0f, 0.0f, 0.0f);
    static const float scale_range = 0.1f;
    for (int num = 0; num < NUM_VISIBLE_CARDS; num++)
    {
        zoeMath::vector3 center(0.0f, 0.0f, 0.0f);
        zoeMath::Circle circle(center, 3.8f);
        m_visibleCards[num]->position = circle.GetCircumferencePoint(m_visibleCardsZDist[num] + 90.0f);
        m_visibleCards[num]->rotation = zoeMath::vector3(0.0f, 0.0f, 0.0f);
        float dist = m_visibleCardsZDist[num];
        if (dist > 90.0f)
        {
            dist -= 90.0f;
            dist /= 90.0f;
            dist = zoeMath::HermitInterp(dist);
            m_visibleCards[num]->rotation.Lerp(rot_top_start, rot_top_end, 1.0f - dist);
            m_visibleCards[num]->scale = 1.0f;
            if (dist < scale_range)
            {
                m_visibleCards[num]->scale += 1.0f - dist * (1.0f / scale_range);
            }
        }
        else if (dist <= 90.0f)
        {
            dist /= 90.0f;
            dist = zoeMath::SinInterp(dist);
            m_visibleCards[num]->rotation.Lerp(rot_bottom_start, rot_bottom_end, 1.0f - dist);
            m_visibleCards[num]->scale = 1.0f;
            if (dist > 1.0f - scale_range)
            {
                dist = 1.0f - dist;
                m_visibleCards[num]->scale += 1.0f - dist * (1.0f / scale_range);
            }
        }
    }
}
}

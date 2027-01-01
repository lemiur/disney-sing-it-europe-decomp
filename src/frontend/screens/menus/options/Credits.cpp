// Credits.cpp -- scrolling credits screen and its text and image credit groups

#include "game.h"
#include "zoeMath.h"

namespace Frontend
{
static const float CREDITS_MAX_TOP_POSITION = 140.0f;
static const float CREDITS_MIN_BOTTOM_POSITION = 760.0f;
static const float CREDITS_MAX_TOP_FADE_OUT = 240.0f;
static const float CREDITS_MIN_BOTTOM_FADE_OUT = 660.0f;
static const float CREDITS_SPACING = 125.0f;
static const float CREDITS_SPACING_HEADING = 60.0f;
static const float CREDITS_OFFSET_PER_PERSON = 50.0f;
static const float CREDITS_START_POSITION = 780.0f;
static const float CREDITS_ONEPAGE_HEIGHT = 620.0f;
}

namespace Frontend
{
/*
================
CreditGroupHeadingText::CreditGroupHeadingText

Starts a text credit group (type 0) with the default "NONE" heading and initial heading height
================
*/
CreditGroupHeadingText::CreditGroupHeadingText()
    : m_heading("NONE")
{
    m_type = 0;
    m_height = CREDITS_SPACING_HEADING;
}

/*
================
CreditGroupHeadingText::~CreditGroupHeadingText
================
*/
CreditGroupHeadingText::~CreditGroupHeadingText()
{
    m_texts.clear();
}

/*
================
CreditGroupHeadingText::AddTextDescription

Appends a line of credit text under the heading and grows the group's height by one row
================
*/
void CreditGroupHeadingText::AddTextDescription(const std::string &text)
{
    m_texts.push_back(text);
    m_height += CREDITS_OFFSET_PER_PERSON;
}

/*
================
CreditGroupHeadingText::Update

Scrolls the credit group upward according to the elapsed time and scroll speed
================
*/
void CreditGroupHeadingText::Update(float elapsed, float speed)
{
    float offset = m_position.GetY() - speed * elapsed;
    m_position.SetY(offset);
}

/*
================
CreditGroupHeadingText::Render

Draws the heading and its text lines with a drop shadow when the group is inside the visible band, fading with the given master alpha
================
*/
void CreditGroupHeadingText::Render(float alpha)
{
    if (m_position.GetY() < CREDITS_MIN_BOTTOM_POSITION && m_position.GetY() + m_height > CREDITS_MAX_TOP_POSITION)
    {
        float pos = m_position.GetY();
        m_font.SetSize(38.0f);
        SetTextColour(pos, 0x00000000, alpha);
        zoeFont::PrintText(0.0f, pos + 2.0f, 0.0f, g_kGameWidth + 3.0f, 500.0f, m_heading.c_str(), &m_font, zoeFont::CENTER_X_ALIGN);
        SetTextColour(pos, 0xFFFFFF00, alpha);
        zoeFont::PrintText(0.0f, pos, 0.0f, g_kGameWidth, 500.0f, m_heading.c_str(), &m_font, zoeFont::CENTER_X_ALIGN);
        pos += CREDITS_SPACING_HEADING;
        m_font.SetSize(43.0f);
        for (std::vector<std::string>::iterator it = m_texts.begin(); it != m_texts.end(); ++it)
        {
            SetTextColour(pos, 0x00000000, alpha);
            zoeFont::PrintText(0.0f, pos + 2.0f, 0.0f, g_kGameWidth + 3.0f, 500.0f, it->c_str(), &m_font, zoeFont::CENTER_X_ALIGN);
            SetTextColour(pos, 0xFFFFFF00, alpha);
            zoeFont::PrintText(0.0f, pos, 0.0f, g_kGameWidth, 500.0f, it->c_str(), &m_font, zoeFont::CENTER_X_ALIGN);
            pos += CREDITS_OFFSET_PER_PERSON;
        }
    }
}

/*
================
CreditGroupHeadingText::SetTextColour

Combines the master alpha with a position-dependent fade in each edge band. The strict bounds leave the colour zero at both inner edges.
================
*/
void CreditGroupHeadingText::SetTextColour(float pos, unsigned int color, float alpha_master)
{
    if (pos < CREDITS_MAX_TOP_FADE_OUT && pos > CREDITS_MAX_TOP_POSITION)
    {
        float fade_out_range = CREDITS_MAX_TOP_FADE_OUT - CREDITS_MAX_TOP_POSITION;
        float alpha = pos - CREDITS_MAX_TOP_FADE_OUT;
        alpha = fade_out_range - alpha;
        alpha /= fade_out_range;
        alpha = zoeMath::SinInterp(alpha);
        alpha = floorf(alpha * 255.0f);
        alpha *= alpha_master;
        color |= (unsigned int) alpha;
        m_font.SetColor(color);
    }
    else if (pos > CREDITS_MIN_BOTTOM_FADE_OUT && pos < CREDITS_MIN_BOTTOM_POSITION)
    {
        float fade_out_range = CREDITS_MIN_BOTTOM_POSITION - CREDITS_MIN_BOTTOM_FADE_OUT;
        float alpha = pos - CREDITS_MIN_BOTTOM_FADE_OUT;
        alpha = fade_out_range - alpha;
        alpha /= fade_out_range;
        alpha = zoeMath::HermitInterp(alpha);
        alpha = floorf(alpha * 255.0f);
        alpha *= alpha_master;
        color |= (unsigned int) alpha;
        m_font.SetColor(color);
    }
    else if (pos < CREDITS_MIN_BOTTOM_FADE_OUT && pos > CREDITS_MAX_TOP_FADE_OUT)
    {
        float alpha = alpha_master;
        alpha = floorf(alpha * 255.0f);
        color |= (unsigned int) alpha;
        m_font.SetColor(color);
    }
    else
    {
        m_font.SetColor(0);
    }
}

/*
================
CreditGroupImage::CreditGroupImage

Initialises an image credit group (type 1) with zero height
================
*/
CreditGroupImage::CreditGroupImage()
{
    m_type = 1;
    m_height = 0.0f;
}

/*
================
CreditGroupImage::~CreditGroupImage
================
*/
CreditGroupImage::~CreditGroupImage()
{
    zoeGlDeleteTextureRef(m_texture);
}

/*
================
CreditGroupImage::LoadImage
================
*/
void CreditGroupImage::LoadImage(const std::string &texture)
{
    m_texture = LoadTexture(texture.c_str());
}

/*
================
CreditGroupImage::Update

Leaves the image in place
================
*/
void CreditGroupImage::Update(float elapsed, float speed)
{
}

/*
================
CreditGroupImage::Render

Draws nothing
================
*/
void CreditGroupImage::Render(float alpha)
{
}

/*
================
CreditsScreen::CreditsScreen

Configures the credits screen with its name, Lua scene script, transition timings, and default scroll speeds
================
*/
CreditsScreen::CreditsScreen(const std::string &name)
{
    m_name = name;
    m_transitionOnTime = 0.0f;
    m_transitionOffTime = 0.4f;
    m_worldHelper.m_scriptName = "scripts/credits.lua";
    m_autoSpeed = 80.0f;
    m_scrollSpeedIncrease = 5.0f;
    m_creditsPause = 5.0f;
}

/*
================
CreditsScreen::~CreditsScreen

Deletes all credit group entries owned by the screen
================
*/
CreditsScreen::~CreditsScreen()
{
    for (std::vector<ICreditGroup *>::iterator it = m_credits.begin(); it != m_credits.end(); ++it)
    {
        delete *it;
        *it = NULL;
    }
}

/*
================
CreditsScreen::UpdateInput

Back leaves the credits. Up and Down select manual scrolling, with speed proportional to the squared stick travel beyond the threshold in that direction.
Without a direction, only automatic scrolling moves the credits.
================
*/
void CreditsScreen::UpdateInput()
{
    zoePad::Pad *pad = g_FE->GetController(0);
    if (pad != NULL)
    {
        float analogue_y_axis = pad->GetAxisValue(zoePad::Pad::kLeftStick, zoePad::Pad::kYAxis);
        static const float threshold = 0.5f;
        static const float multiplier = 4.0f;
        if (pad->IsPressed(zoePad::Pad::kBack, 0))
        {
            TransitionBack();
        }
        else if (pad->IsPressed(zoePad::Pad::kUp, 0) || pad->IsHeld(zoePad::Pad::kUp))
        {
            m_state = Mode_Manual_Scrolling;
            m_noInputFor = 0.0f;
            if (analogue_y_axis < -threshold)
            {
                analogue_y_axis += threshold;
                analogue_y_axis *= analogue_y_axis;
                analogue_y_axis *= multiplier;
                m_speed = -(m_autoSpeed * m_scrollSpeedIncrease * analogue_y_axis);
            }
            else
            {
                m_speed = -(m_autoSpeed * m_scrollSpeedIncrease);
            }
        }
        else if (pad->IsPressed(zoePad::Pad::kDown, 0) || pad->IsHeld(zoePad::Pad::kDown))
        {
            m_state = Mode_Manual_Scrolling;
            m_noInputFor = 0.0f;
            if (analogue_y_axis > threshold)
            {
                analogue_y_axis -= threshold;
                analogue_y_axis *= analogue_y_axis;
                analogue_y_axis *= multiplier;
                m_speed = fabs(m_autoSpeed * m_scrollSpeedIncrease * analogue_y_axis);
            }
            else
            {
                m_speed = m_autoSpeed * m_scrollSpeedIncrease;
            }
        }
        else if (m_state == Mode_Auto_Scrolling)
        {
            m_speed = m_autoSpeed;
        }
        else
        {
            m_speed = 0.0f;
        }
    }
}

/*
================
CreditsScreen::UpdateActive

Updates each group and wraps the scroll position at either end. Manual scrolling ends when the idle timer crosses the pause duration.
================
*/
void CreditsScreen::UpdateActive(const float elapsed)
{
    Screen::UpdateActive(elapsed);
    for (std::vector<ICreditGroup *>::iterator it = m_credits.begin(); it != m_credits.end(); ++it)
    {
        (*it)->Update(elapsed, m_speed);
    }
    m_height -= m_speed * elapsed;
    if (m_height < 0.0f)
    {
        RestartCredits();
    }
    if (m_height > m_MaxHeight)
    {
        RestartCreditsAtEnd();
    }
    if (m_state != Mode_Auto_Scrolling && m_noInputFor < m_creditsPause)
    {
        m_noInputFor += elapsed;
        if (m_noInputFor > m_creditsPause)
        {
            m_state = Mode_Auto_Scrolling;
        }
    }
}

/*
================
CreditsScreen::Draw

Passes a fade factor to each group during the exit transition, then draws the screen
================
*/
void CreditsScreen::Draw()
{
    float alpha = 1.0f;
    if (m_screenState == Screen_TransitionOff)
    {
        unsigned int color_alpha = GetTransitionAlpha();
        alpha = 1.0f - color_alpha / 255.0f;
        alpha = zoeMath::HermitInterp(alpha);
    }
    for (std::vector<ICreditGroup *>::iterator it = m_credits.begin(); it != m_credits.end(); ++it)
    {
        (*it)->Render(alpha);
    }
    Screen::Draw();
}

/*
================
CreditsScreen::OnEnter

Resets the credits scroll state to automatic scrolling and positions the credits at the start
================
*/
void CreditsScreen::OnEnter()
{
    Screen::OnEnter();
    m_state = Mode_Auto_Scrolling;
    m_noInputFor = 10.0f;
    m_speed = 0.0f;
    RestartCredits();
}

/*
================
CreditsScreen::OnExit
================
*/
void CreditsScreen::OnExit()
{
    Screen::OnExit();
}

/*
================
CreditsScreen::OnActive
================
*/
void CreditsScreen::OnActive()
{
    Screen::OnActive();
}

/*
================
CreditsScreen::OnDeactive
================
*/
void CreditsScreen::OnDeactive()
{
    Screen::OnDeactive();
}

/*
================
CreditsScreen::UnloadAssets

Does nothing
================
*/
void CreditsScreen::UnloadAssets()
{
}

/*
================
CreditsScreen::LoadAssets

Does nothing
================
*/
void CreditsScreen::LoadAssets()
{
}

/*
================
CreditsScreen::AddCreditGroupHeading

Creates a text credit group with the given heading and list of names, translating the heading if it matches a language string ID.
Places the group at the current scroll cursor and advances the cursor past it.
================
*/
void CreditsScreen::AddCreditGroupHeading(const std::string &heading, std::vector<std::string> &people)
{
    std::string string(heading);
    if (string != "")
    {
        int stringID = Language::GetStringId(string.c_str());
        if (stringID != -1)
        {
            string = Language::GetString(stringID);
        }
    }
    CreditGroupHeadingText *pHeading = new CreditGroupHeadingText;
    pHeading->SetHeading(string);
    for (std::vector<std::string>::iterator it = people.begin(); it != people.end(); ++it)
    {
        pHeading->AddTextDescription(*it);
    }
    pHeading->SetPosition(m_position);
    float offset = people.size() * CREDITS_OFFSET_PER_PERSON + CREDITS_SPACING;
    m_position.SetY(m_position.GetY() + offset);
    m_credits.push_back(pHeading);
}

/*
================
CreditsScreen::AddCreditGroupHeadingGroup

Looks up numbered localised lines ("<base_heading>_Line1" onward) and adds them as a credit group with no heading
================
*/
void CreditsScreen::AddCreditGroupHeadingGroup(const std::string &base_heading, int numLines)
{
    std::vector<std::string> people;
    char buf[128];
    int stringID = 0;
    for (int num = 0; num < numLines; num++)
    {
        sprintf(buf, "%s_Line%d", base_heading.c_str(), num + 1);
        stringID = Language::GetStringId(buf);
        people.push_back(Language::GetString(stringID));
    }
    AddCreditGroupHeading("", people);
}

/*
================
CreditsScreen::AddCreditGroupImage

Creates an image credit group for the given texture, places it at the current scroll cursor, and advances the cursor
================
*/
void CreditsScreen::AddCreditGroupImage(const std::string &texture)
{
    CreditGroupImage *pHeading = new CreditGroupImage;
    pHeading->LoadImage(texture);
    pHeading->SetPosition(m_position);
    m_position.SetY(m_position.GetY() + CREDITS_SPACING);
    m_credits.push_back(pHeading);
}

/*
================
CreditsScreen::FillinCredits

Appends the team, production, music and software credits in display order
================
*/
void CreditsScreen::FillinCredits()
{
    FiilinZoeModeDevelopmentTeam();
    FillinZoeModeProductionTeam();
    FillinKuju();
    FillinDisneyInteractivePart1();
    FillinDisneyInteractivePart2();
    FillinSoundDelux();
    FillinMarabouProductions();
    FillinSongsUsed();
    FillinThirdPartySoftware();
}

/*
================
CreditsScreen::FiilinZoeModeDevelopmentTeam

Populates the Zoe Mode development team credit sections (producers, leads, programmers, artists, transcribers, audio, video, and QA)
================
*/
void CreditsScreen::FiilinZoeModeDevelopmentTeam()
{
    std::vector<std::string> names;
    names.reserve(200);
    AddCreditGroupHeading("CREDITS_ZOE_TEAM_DEVELOPMENT", names);
    names.push_back("Nick Rodriguez");
    AddCreditGroupHeading("CREDITS_ZOE_EXEC_PRODUCER", names);
    names.clear();
    names.push_back("Jeff Blattner");
    AddCreditGroupHeading("CREDITS_ZOE_PRODUCER", names);
    names.clear();
    names.push_back("Anna Morris");
    AddCreditGroupHeading("CREDITS_ZOE_ASSISTANT_PRODUCER", names);
    names.clear();
    names.push_back("Stephen Birch");
    names.push_back("Peter Pimley");
    AddCreditGroupHeading("CREDITS_ZOE_LEAD_PROGRAMMERS", names);
    names.clear();
    names.push_back("Jason L S Cunningham");
    AddCreditGroupHeading("CREDITS_ZOE_LEAD_ARTIST", names);
    names.clear();
    names.push_back("Paul 'Moog' Gravett");
    AddCreditGroupHeading("CREDITS_ZOE_LEAD_DESIGNER", names);
    names.clear();
    names.push_back("Jamsheed Master");
    AddCreditGroupHeading("CREDITS_ZOE_LEAD_TRANSCRIBER", names);
    names.clear();
    names.push_back("Richard Adams");
    AddCreditGroupHeading("CREDITS_ZOE_LEAD_AUDIO_ENGINEER", names);
    names.clear();
    names.push_back("Emanuele Bellini");
    AddCreditGroupHeading("CREDITS_ZOE_LEAD_VIDEO_EDITOR", names);
    names.clear();
    names.push_back("Petr Benýšek");
    names.push_back("Charles James");
    AddCreditGroupHeading("CREDITS_ZOE_PLATFORM_LEADS", names);
    names.clear();
    names.push_back("Leo Atreides");
    names.push_back("Sherif Aziz");
    names.push_back("Ted Bradley");
    names.push_back("Martin Capoušek");
    names.push_back("James Gilby");
    names.push_back("Dwain Hill");
    names.push_back("Steve Huckle");
    names.push_back("Tomáš Korčák");
    names.push_back("Paul James Mannering");
    names.push_back("Kingsley Pratt");
    names.push_back("Marek Rabas");
    names.push_back("Aaron Ruiz Mora");
    names.push_back("Tomáš Štěpánek");
    names.push_back("Daniel Vary");
    names.push_back("Christian West");
    names.push_back("Daniel P Wright");
    AddCreditGroupHeading("CREDITS_ZOE_PROGRAMMERS", names);
    names.clear();
    names.push_back("Raj Patrick Kumar");
    names.push_back("Keith Peters");
    names.push_back("Adrian Ventura");
    AddCreditGroupHeading("CREDITS_ZOE_ARTISTS", names);
    names.clear();
    names.push_back("Emily Hudson");
    names.push_back("Eleanor Whittle");
    names.push_back("Richard Wilkinson");
    AddCreditGroupHeading("CREDITS_ZOE_TRANSCRIBERS", names);
    names.clear();
    names.push_back("Steve Brown");
    AddCreditGroupHeading("CREDITS_ZOE_AUDIO_ENGINEER", names);
    names.clear();
    names.push_back("Ross Shepherd");
    names.push_back("Jon 'Stick' Tully");
    AddCreditGroupHeading("CREDITS_ZOE_VIDEO_EDITORS", names);
    names.clear();
    names.push_back("Kayla Bell");
    names.push_back("Eugenie Hammond");
    names.push_back("Jack Marshall");
    names.push_back("Bill Stone");
    AddCreditGroupHeading("CREDITS_ZOE_QA", names);
    names.clear();
    AddCreditGroupHeading("", names);
}

/*
================
CreditsScreen::FillinZoeModeProductionTeam

Populates the Zoe Mode production team credit sections for studio leadership, directors, QA management, and IT support
================
*/
void CreditsScreen::FillinZoeModeProductionTeam()
{
    std::vector<std::string> names;
    AddCreditGroupHeading("CREDITS_ZOE_TEAM_PRODUCTION", names);
    names.push_back("Ed Daly");
    AddCreditGroupHeading("CREDITS_ZOE_STUDIO_HEAD", names);
    names.clear();
    names.push_back("Ben Hebb");
    AddCreditGroupHeading("CREDITS_ZOE_ART_DIRECTOR", names);
    names.clear();
    names.push_back("Ciaran Walsh");
    AddCreditGroupHeading("CREDITS_ZOE_AUDIO_DIRECTOR", names);
    names.clear();
    names.push_back("Richard Heasman");
    AddCreditGroupHeading("CREDITS_ZOE_TECHNICAL_DIRECTOR", names);
    names.clear();
    names.push_back("Ange Fenge");
    AddCreditGroupHeading("CREDITS_ZOE_OMD", names);
    names.clear();
    names.push_back("Phil Rutherford");
    AddCreditGroupHeading("CREDITS_ZOE_RD_DIRECTOR", names);
    names.clear();
    names.push_back("Ste Curran");
    AddCreditGroupHeading("CREDITS_ZOE_CREATIVE_DIRECTOR", names);
    names.clear();
    names.push_back("Dan Jacobs");
    AddCreditGroupHeading("CREDITS_ZOE_QA_MANAGER", names);
    names.clear();
    names.push_back("Paul Smith");
    AddCreditGroupHeading("CREDITS_ZOE_IT_SUPPORT", names);
    names.clear();
    AddCreditGroupHeading("", names);
}

/*
================
CreditsScreen::FillinKuju

Populates the Kuju Ltd credit sections for executive management, corporate production assistance, marketing, and special thanks
================
*/
void CreditsScreen::FillinKuju()
{
    std::vector<std::string> names;
    AddCreditGroupHeading("CREDITS_KUJU_LTD", names);
    names.push_back("Ian Baverstock");
    names.push_back("Jonathan Newth");
    names.push_back("Gerry Tucker");
    AddCreditGroupHeading("CREDITS_KUJU_EXEC_MANAGMENT", names);
    names.clear();
    names.push_back("Anthony Scott");
    AddCreditGroupHeading("CREDITS_KUJU_CORP_PROD_ASSIST", names);
    names.clear();
    names.push_back("Sabrina Gasson");
    AddCreditGroupHeading("CREDITS_KUJU_MARKETING", names);
    names.clear();
    names.push_back("Richard Bates");
    names.push_back("Oscar Birch");
    names.push_back("James Brooksby");
    names.push_back("Rachel Dey");
    names.push_back("Stuart Findlater");
    names.push_back("Karl Fitzhugh");
    names.push_back("Adrian Flack");
    names.push_back("Aidan Kehoe");
    names.push_back("Simon Nicholls");
    names.push_back("Andy Pang");
    names.push_back("Mark Sinclair");
    names.push_back("Jon Vernon");
    AddCreditGroupHeading("CREDITS_KUJU_SPECIAL_THANKS", names);
    names.clear();
    AddCreditGroupHeading("", names);
}

/*
================
CreditsScreen::FillinDisneyInteractivePart1

Populates the first half of the Disney Interactive credit sections, covering production, art, programming, brand, localisation, PR, and creative services
================
*/
void CreditsScreen::FillinDisneyInteractivePart1()
{
    std::vector<std::string> names;
    AddCreditGroupHeading("CREDITS_DISNEY_INTERACTIVE", names);
    names.push_back("Wayne Cline");
    AddCreditGroupHeading("CREDITS_DISNEY_SP", names);
    names.clear();
    names.push_back("Amy Kalson");
    AddCreditGroupHeading("CREDITS_DISNEY_SPGD", names);
    names.clear();
    names.push_back("Joseph Vance");
    AddCreditGroupHeading("CREDITS_DISNEY_ART", names);
    names.clear();
    names.push_back("Janice Balgemino");
    AddCreditGroupHeading("CREDITS_DISNEY_GLOBAL_BRAND", names);
    names.clear();
    names.push_back("Cyndi McGarrah");
    AddCreditGroupHeading("CREDITS_DISNEY_MRA", names);
    names.clear();
    names.push_back("Timothy Rawcliffe");
    AddCreditGroupHeading("CREDITS_DISNEY_PROGRAMMER", names);
    names.clear();
    names.push_back("Charles Bostik");
    AddCreditGroupHeading("CREDITS_DISNEY_SOFTWARE_ENGIN", names);
    names.clear();
    names.push_back("Tadashi Sakashita");
    AddCreditGroupHeading("CREDITS_DISNEY_LEAD_PROGRAMMER", names);
    names.clear();
    names.push_back("Jessica Oifer");
    AddCreditGroupHeading("CREDITS_DISNEY_DIRECTOR_BRAND", names);
    names.clear();
    names.push_back("Flavia Timiani");
    AddCreditGroupHeading("CREDITS_DISNEY_DIR_PRO_OPE", names);
    names.clear();
    names.push_back("Sonia Souto");
    AddCreditGroupHeading("CREDITS_DISNEY_LOC_MAN", names);
    names.clear();
    names.push_back("Corinne Callois");
    AddCreditGroupHeading("CREDITS_DISNEY_LOC_PRO", names);
    names.clear();
    names.push_back("Alison Lau");
    AddCreditGroupHeading("CREDITS_DISNEY_INT_PRO", names);
    names.clear();
    names.push_back("Michelle Jacob");
    AddCreditGroupHeading("CREDITS_DISNEY_SENIOR_MANAGER_PR", names);
    names.clear();
    names.push_back("Sunny Ing");
    AddCreditGroupHeading("CREDITS_DISNEY_ASSOC_MANAGER_PR", names);
    names.clear();
    names.push_back("Melanie Beard");
    AddCreditGroupHeading("CREDITS_DISNEY_SR_MANAGER_CS", names);
    names.clear();
    names.push_back("Jessica Klein");
    AddCreditGroupHeading("CREDITS_DISNEY_ASSOC_TRAFFIC_MANAGER", names);
    names.clear();
    names.push_back("Diane Stainner");
    AddCreditGroupHeading("CREDITS_DISNEY_DIR_CRE_SERVICES", names);
    names.clear();
}

/*
================
CreditsScreen::FillinDisneyInteractivePart2

Populates the second half of the Disney Interactive credit sections, covering first-party relations, QA, certification, and product evaluation
================
*/
void CreditsScreen::FillinDisneyInteractivePart2()
{
    std::vector<std::string> names;
    names.push_back("Jameelah Bealum");
    AddCreditGroupHeading("CREDITS_DISNEY_MAN_FIRSTPARTY_REL", names);
    names.clear();
    names.push_back("Taryn Loo");
    AddCreditGroupHeading("CREDITS_DISNEY_FIRSTPARTY_REL_ASSOC", names);
    names.clear();
    names.push_back("Philip Bailey");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_ASSOC_LEAD", names);
    names.clear();
    names.push_back("Edwin Barahona");
    names.push_back("Vesper Burnett");
    names.push_back("Blair R. McLaughlin");
    names.push_back("Brigido Rodriguez");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_SEN_TESTERS", names);
    names.clear();
    names.push_back("Jennifer Anchia");
    names.push_back("Jeremy Besson");
    names.push_back("Jose Flores");
    names.push_back("Beatriz González");
    names.push_back("Jose Guevara");
    names.push_back("Joe Hellmann");
    names.push_back("Sean Johnson");
    names.push_back("Sarah Manson");
    names.push_back("David Moore");
    names.push_back("Boramy Ngan");
    names.push_back("Giuseppe Rosa");
    names.push_back("Sean Rosas");
    names.push_back("Chase Shirey");
    names.push_back("Sean Tierney");
    names.push_back("Ryan Watton");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_TESTERS", names);
    names.clear();
    names.push_back("Jason Furler");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_CERT_SUPER", names);
    names.clear();
    names.push_back("Conan Chamberlain");
    names.push_back("Saaren Ghazi");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_CERT_LEAD", names);
    names.clear();
    names.push_back("Stephan Reese");
    AddCreditGroupHeading("CREDITS_DISNEY_PRODUCT_EVAL_LEAD", names);
    names.clear();
    names.push_back("Luigi Pardo");
    names.push_back("Tharlie Richardson");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_SUPER", names);
    names.clear();
    names.push_back("Doug Quackenbush");
    AddCreditGroupHeading("CREDITS_DISNEY_PROJECT_QA", names);
    names.clear();
    names.push_back("Gary Stevens");
    AddCreditGroupHeading("CREDITS_DISNEY_DIR_QA", names);
    names.clear();
    names.push_back("Ken Eaton");
    AddCreditGroupHeading("CREDITS_DISNEY_MANAGER_OF_QA", names);
    names.clear();
    names.push_back("Debbie Shields");
    AddCreditGroupHeading("CREDITS_DISNEY_QA_CORDINATOR", names);
    names.clear();
    AddCreditGroupHeading("", names);
}

/*
================
CreditsScreen::FillinSoundDelux

Populates the Sound Delux credit sections for voice-over and audio production
================
*/
void CreditsScreen::FillinSoundDelux()
{
    std::vector<std::string> names;
    AddCreditGroupHeading("CREDITS_DELUX", names);
    names.push_back("William “Chip” Beaman");
    AddCreditGroupHeading("CREDITS_SD_VOBM", names);
    names.clear();
    names.push_back("Erica Mehallo");
    AddCreditGroupHeading("CREDITS_SD_VOC", names);
    names.clear();
    names.push_back("Brian Warwick");
    AddCreditGroupHeading("CREDITS_SD_RE", names);
    names.clear();
    names.push_back("Bob Rankin");
    AddCreditGroupHeading("CREDITS_SD_VOE", names);
    names.clear();
    names.push_back("Eliot Connors");
    names.push_back("Charlie Gondak");
    AddCreditGroupHeading("CREDITS_SD_AM", names);
    names.clear();
    names.push_back("Bobby Campbell");
    AddCreditGroupHeading("CREDITS_SD_PA", names);
    names.clear();
    names.push_back(Language::GetString(Language::GetStringId("CREDITS_RULIN")));
    AddCreditGroupHeading("CREDITS_SD_VTVO", names);
    names.clear();
    AddCreditGroupHeading("", names);
}

/*
================
CreditsScreen::FillinMarabouProductions

Populates the Marabou Productions credit sections, covering crew, camera, sound, talent, music, and special thanks
================
*/
void CreditsScreen::FillinMarabouProductions()
{
    std::vector<std::string> names;
    AddCreditGroupHeading("CREDITS_MARABOU", names);
    names.push_back("Anton Floquette");
    AddCreditGroupHeading("CREDITS_MARABOU_DOC", names);
    names.clear();
    names.push_back("Mike Barnett");
    AddCreditGroupHeading("CREDITS_MARABOU_CAMERA", names);
    names.clear();
    names.push_back("Adam Young");
    AddCreditGroupHeading("CREDITS_MARABOU_SOUND", names);
    names.clear();
    names.push_back("Keith Relkin");
    names.push_back("Karen Falzone");
    AddCreditGroupHeading("CREDITS_MARABOU_TALENT", names);
    names.clear();
    names.push_back("Julie Sessing");
    names.push_back("Wendy Turnbull");
    AddCreditGroupHeading("CREDITS_MARABOU_MUSIC", names);
    names.clear();
    names.push_back("Rick Blanco");
    names.push_back("Holly Browde");
    names.push_back("Rachel Bryant");
    names.push_back("Joe De La Cruz");
    names.push_back("Lisa Dias");
    names.push_back("Angelo Federizo");
    names.push_back("Jose Luis Flores");
    names.push_back("Monica Freeland");
    names.push_back("Dominic Griffin");
    names.push_back("Lisa Hiroshige");
    names.push_back("Scott Holtzman");
    names.push_back("Elmer Navarrete");
    names.push_back("Philippe Paquet");
    names.push_back("Samantha Parker");
    names.push_back("Natalia Ramirez");
    names.push_back("Florencio Rosas");
    names.push_back("Nathan Rose");
    names.push_back("Greg Short");
    names.push_back("Brittany Sponsler");
    names.push_back("D.I.S. Europe");
    names.push_back(Language::GetString(Language::GetStringId("CREDITS_DISNEY_EVERYONE_THANKS")));
    AddCreditGroupHeading("CREDITS_MARABOU_THANKS", names);
    names.clear();
    AddCreditGroupHeading("", names);
}

/*
================
CreditsScreen::FillinSongsUsed

Adds 35 groups of localised music credits followed by a blank heading and the rights heading
================
*/
void CreditsScreen::FillinSongsUsed()
{
    std::vector<std::string> names;
    AddCreditGroupHeading("CREDITS_MUSIC", names);
    AddCreditGroupHeadingGroup("CREDITS_AA_Whoa", 9);
    AddCreditGroupHeadingGroup("CREDITS_AA_PBS", 9);
    AddCreditGroupHeadingGroup("CREDITS_AA_CR", 10);
    AddCreditGroupHeadingGroup("CREDITS_MC_GNO", 5);
    AddCreditGroupHeadingGroup("CREDITS_MC_SYA", 10);
    AddCreditGroupHeadingGroup("CREDITS_MC_SAO", 10);
    AddCreditGroupHeadingGroup("CREDITS_HM_BBW", 4);
    AddCreditGroupHeadingGroup("CREDITS_HM_LWMI", 4);
    AddCreditGroupHeadingGroup("CREDITS_HM_NP", 4);
    AddCreditGroupHeadingGroup("CREDITS_HM_Rock", 5);
    AddCreditGroupHeadingGroup("CREDITS_BRS_RSDG", 5);
    AddCreditGroupHeadingGroup("CREDITS_VH_SayOK", 5);
    AddCreditGroupHeadingGroup("CREDITS_CB_PITL", 4);
    AddCreditGroupHeadingGroup("CREDITS_JM_SNY", 6);
    AddCreditGroupHeadingGroup("CREDITS_JP_JTTR", 4);
    AddCreditGroupHeadingGroup("CREDITS_JP_OLI", 8);
    AddCreditGroupHeadingGroup("CREDITS_EVL_FYIY", 7);
    AddCreditGroupHeadingGroup("CREDITS_EVL_RWC", 4);
    AddCreditGroupHeadingGroup("CREDITS_CH_OW", 4);
    AddCreditGroupHeadingGroup("CREDITS_CH_DWM", 4);
    AddCreditGroupHeadingGroup("CREDITS_CH_PJB", 4);
    AddCreditGroupHeadingGroup("CREDITS_HSM_BF", 4);
    AddCreditGroupHeadingGroup("CREDITS_HSM_GYHG", 5);
    AddCreditGroupHeadingGroup("CREDITS_HSM_SSN", 4);
    AddCreditGroupHeadingGroup("CREDITS_HSM2_BO", 5);
    AddCreditGroupHeadingGroup("CREDITS_HSM2_Fab", 4);
    AddCreditGroupHeadingGroup("CREDITS_HSM2_WT", 4);
    AddCreditGroupHeadingGroup("CREDITS_HSM2_YTM", 4);
    AddCreditGroupHeadingGroup("CREDITS_CR_WR", 4);
    AddCreditGroupHeadingGroup("CREDITS_CR_STP", 4);
    AddCreditGroupHeadingGroup("CREDITS_CR_TIM", 4);
    AddCreditGroupHeadingGroup("CREDITS_CR_GFY", 4);
    AddCreditGroupHeadingGroup("CREDITS_CR_PMM", 5);
    AddCreditGroupHeadingGroup("CREDITS_VR_HLV", 5);
    AddCreditGroupHeadingGroup("CREDITS_CR_HIA", 4);
    AddCreditGroupHeading("", names);
    AddCreditGroupHeading("CREDITS_RIGHTS", names);
}

/*
================
CreditsScreen::FillinThirdPartySoftware

Populates the third-party software credit sections with the localised notices for Bink and FMOD
================
*/
void CreditsScreen::FillinThirdPartySoftware()
{
    std::vector<std::string> names;
    int stringID = 0;
    stringID = Language::GetStringId("CREDITS_BINK_Line1");
    names.push_back(Language::GetString(stringID));
    stringID = Language::GetStringId("CREDITS_BINK_Line2");
    names.push_back(Language::GetString(stringID));
    AddCreditGroupHeading("", names);
    names.clear();
    stringID = Language::GetStringId("CREDITS_FMOD_Line1");
    names.push_back(Language::GetString(stringID));
    stringID = Language::GetStringId("CREDITS_FMOD_Line2");
    names.push_back(Language::GetString(stringID));
    AddCreditGroupHeading("", names);
    names.clear();
}

/*
================
CreditsScreen::RestartCredits

Positions the text groups below the visible credits band and includes one extra page in the scroll height
================
*/
void CreditsScreen::RestartCredits()
{
    m_height = 0.0f;
    m_position = zoeMath::vector3(0.0f, CREDITS_START_POSITION, 0.0f);
    for (std::vector<ICreditGroup *>::iterator it = m_credits.begin(); it != m_credits.end(); ++it)
    {
        if ((*it)->GetType() == 0)
        {
            CreditGroupHeadingText *pHeading = (CreditGroupHeadingText *) *it;
            pHeading->SetPosition(m_position);
            float offset = pHeading->GetNumTextDescriptions() * CREDITS_OFFSET_PER_PERSON + CREDITS_SPACING;
            m_position.SetY(m_position.GetY() + offset);
            m_height += offset;
        }
        else if ((*it)->GetType() == 1)
        {
        }
    }
    m_height += CREDITS_ONEPAGE_HEIGHT;
    m_MaxHeight = m_height;
}

/*
================
CreditsScreen::RestartCreditsAtEnd

Rebuilds the layout, shifts the text groups up by the full scroll height and sets the remaining height to zero
================
*/
void CreditsScreen::RestartCreditsAtEnd()
{
    RestartCredits();
    for (std::vector<ICreditGroup *>::iterator it = m_credits.begin(); it != m_credits.end(); ++it)
    {
        if ((*it)->GetType() == 0)
        {
            CreditGroupHeadingText *pHeading = (CreditGroupHeadingText *) *it;
            zoeMath::vector3 pos = pHeading->GetPosition();
            pos.SetY(pos.GetY() - m_MaxHeight);
            pHeading->SetPosition(pos);
        }
        else if ((*it)->GetType() == 1)
        {
        }
    }
    m_height = 0.0f;
}
}

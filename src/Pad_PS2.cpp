// Pad_PS2.cpp -- PlayStation 2 controller setup

#include "game.h"

/*
================
InitPads

Sets up the controller system and maps the left stick to the directional pad on both controllers
================
*/
void InitPads()
{
    zoePad::PadManager::Init();
    for (int palyer_num = 0; palyer_num < 2; palyer_num++)
    {
        zoePad::Pad *pad = zoePad::PadManager::GetPad(palyer_num);
        pad->MapStickAsDigital(zoePad::Pad::kLeftStick, zoePad::Pad::kDirectionPad);
    }
}


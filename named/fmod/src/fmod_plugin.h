// fmod_plugin.h -- What codecs, DSP units and outputs share: they can be released, and FMOD keeps them in lists.
#ifndef FMOD_PLUGIN_H
#define FMOD_PLUGIN_H

#include "fmod.hpp"
#include "fmod_globals.h"

namespace FMOD
{
class SystemI;

class Plugin : public LinkedListNode // the table of virtual functions stands at +0x00, the node at +0x04
{
public:
    virtual FMOD_RESULT release();

    SystemI *mSystem; // our name; +0x10
    Global *mGlobal;  // our name; +0x14
};
}

#endif

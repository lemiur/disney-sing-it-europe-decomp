// config.cpp -- debug display flags and startup configuration loaded from Config.lua

#include "game.h"

bool g_DrawProfiler = false;
bool g_DrawSafeZone = false;
bool g_WorldListEmpty = false;

/*
================
LoadConfig

Reads the Config table from Config.lua to set the profiler and safe-zone flags
and select the pitch-detection algorithm. Omitted fields default to off and an
invalid algorithm.
================
*/
void LoadConfig()
{
    zoePrintf("LoadConfig\n");
    {
        LuaWrapper lua;
        LoadLua(&lua, "Config.lua");
        if (lua.GlobalExists("Config"))
        {
            lua.PushGlobalTable("Config");
            g_DrawProfiler = false;
            if (lua.FieldExists("draw_profiler"))
            {
                g_DrawProfiler = lua.GetBooleanField("draw_profiler");
            }
            g_DrawSafeZone = false;
            if (lua.FieldExists("draw_safe_zone"))
            {
                g_DrawSafeZone = lua.GetBooleanField("draw_safe_zone");
            }
            Audio::DetectionAlgorithm thisPDA = Audio::PDAInvalid;
            if (lua.FieldExists("pitch_detection_algorithm"))
            {
                thisPDA = (Audio::DetectionAlgorithm) lua.GetNumberField("pitch_detection_algorithm");
            }
            PDA::SetDetectionAlgorithm(thisPDA);
            lua.Pop();
        }
    }
    zoePrintf("LoadConfig exits\n");
}

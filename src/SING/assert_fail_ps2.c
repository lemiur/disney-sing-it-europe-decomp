// assert_fail_ps2.c -- what a failed ASSERT does

// This file is C, so it does not include game.h.
void zoePrintf(const char *format, ...);

/*
================
__assert

Prints the file, the line and the expression, then stops the game with a write to address 0
================
*/
void __assert(const char *file, int line, const char *expression)
{
    int *crash; // our name

    zoePrintf("\n\n");
    zoePrintf("Assert fail:\n");
    zoePrintf("------------\n\n");
    zoePrintf("%s line %d\n", file, line);
    zoePrintf("%s\n", expression);
    crash = 0;
    *crash = 123;
}

// singit_io_loadxml.cpp -- loading XML files from disk into TinyXML documents

#include "game.h"

#include <iostream.inl>

/*
================
LoadXML

Reads the XML file at filename from disk and parses it into doc
================
*/
void LoadXML(const std::string &filename, TiXmlDocument *doc)
{
    ASSERT(23, doc);
    zoeDisk::Loader l(filename);
    unsigned int size = l.Remaining();
    char *buf = new char[size];
    ASSERT(29, buf);
    l.Read(buf, size);
    zoePrintf("Parsing XML file '%s'\n", filename.c_str());
    doc->Parse(buf, NULL, TIXML_ENCODING_UNKNOWN);
    zoePrintf("Done parsing\n");
    // BUG: buf was allocated with new char[], so scalar delete is mismatched (undefined behaviour); should be delete[] buf
    delete buf;
}

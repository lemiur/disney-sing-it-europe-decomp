// fmod_linkedlist.h -- The list that FMOD's objects are linked with: a ring, and its head is a node of its own.
#ifndef FMOD_LINKEDLIST_H
#define FMOD_LINKEDLIST_H

namespace FMOD
{
// our names: 64 bits that some functions read and write as a whole, others in halves
union DSPClock
{
    unsigned long long mValue;
    struct
    {
        unsigned int mLow;  // +0x00
        unsigned int mHigh; // +0x04
    };
};

class LinkedListNode
{
public:
    LinkedListNode *mNodeNext; // our name; +0x00
    LinkedListNode *mNodePrev; // our name; +0x04
    void *mNodeData;           // our name; +0x08

    LinkedListNode()
    {
        mNodeNext = this;
        mNodePrev = this;
        mNodeData = 0;
    }

    bool isEmpty() const // our name
    {
        if (mNodeNext == this && mNodePrev == this)
        {
            return true;
        }
        return false;
    }

    void addAfter(LinkedListNode *node) // our name
    {
        mNodePrev = node;
        mNodeNext = node->mNodeNext;
        mNodeNext->mNodePrev = this;
        mNodePrev->mNodeNext = this;
    }

    LinkedListNode *getNodeByIndex(int index) const // our parameter name
    {
        LinkedListNode *node = mNodeNext;
        if (node == this)
        {
            return 0;
        }
        while (index > 0)
        {
            node = node->mNodeNext;
            if (node == this)
            {
                return 0;
            }
            index--;
        }
        return node;
    }

    bool exists(const LinkedListNode *wanted) const // our name
    {
        const LinkedListNode *node = mNodeNext;
        do
        {
            if (node == wanted)
            {
                return true;
            }
            node = node->mNodeNext;
        } while (node != this);
        return false;
    }
};

// our name: a list whose nodes have a place in an order
class SortedLinkedListNode : public LinkedListNode
{
public:
    SortedLinkedListNode()
    {
        mPriority = -1;
    }

    int mPriority; // our name; +0xc
};
}

#endif

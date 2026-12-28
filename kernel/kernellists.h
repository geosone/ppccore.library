// Copyright (c) 2019, 2020 Dennis van der Boon
// Copyright (C) 2026 SpeedUP PPC 1200 project
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

// List and copy helpers of the kernel and of the PowerPC set-up code. They are the bodies of the
// library's list functions (functionsppc.c); the kernel has its own copies so that it does not
// call through the jump table of the WarpOS front end (step towards ppccore.library).
// The including file sets KLIST_SECTION to its section macro (PPCKERNEL or PPCSETUP) and, to get
// more than kNewList, defines KLIST_ALL.

static KLIST_SECTION VOID kNewList(struct List* list)
{
    list->lh_TailPred = (struct Node*)list;
    list->lh_Tail = 0;
    list->lh_Head = (struct Node*)((ULONG)list+4);
}

#ifdef KLIST_ALL
static KLIST_SECTION VOID kAddTail(struct List* list, struct Node* node)
{
    struct Node* tailpred = list->lh_TailPred;
    list->lh_TailPred = node;
    node->ln_Succ = (struct Node*)&list->lh_Tail;
    node->ln_Pred = tailpred;
    tailpred->ln_Succ = node;
}

static KLIST_SECTION VOID kRemove(struct Node* node)
{
    struct Node* succ = node->ln_Succ;
    struct Node* pred = node->ln_Pred;
    succ->ln_Pred = pred;
    pred->ln_Succ = succ;
}

static KLIST_SECTION struct Node* kRemHead(struct List* list)
{
    struct Node* firstNode = list->lh_Head;
    struct Node* succ = firstNode->ln_Succ;
    if (succ)
    {
        list->lh_Head = succ;
        succ->ln_Pred = (struct Node*)list;
        return firstNode;
    }
    return 0;
}

static KLIST_SECTION VOID kEnqueue(struct List* list, struct Node* node)
{
    LONG myPrio = (LONG)node->ln_Pri;
    struct Node* nextNode = list->lh_Head;
    while(nextNode->ln_Succ)
    {
        LONG cmpPrio = (LONG)nextNode->ln_Pri;
        if (myPrio > cmpPrio)
        {
            break;
        }
        nextNode = nextNode->ln_Succ;
    }
    struct Node* pred = nextNode->ln_Pred;
    nextNode->ln_Pred = node;
    node->ln_Succ = nextNode;
    node->ln_Pred = pred;
    pred->ln_Succ = node;
}

//whole long words only (the kernel copies register blocks)
static KLIST_SECTION VOID kCopyMem(APTR source, APTR dest, ULONG size)
{
    ULONG* s = (ULONG*)source;
    ULONG* d = (ULONG*)dest;
    for (ULONG i = 0; i < (size >> 2); i++)
    {
        d[i] = s[i];
    }
}
#endif

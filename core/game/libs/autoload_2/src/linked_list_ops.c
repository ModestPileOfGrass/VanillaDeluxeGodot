#include "linked_list_ops.h"
#include "linked_list_init.h"

void NNS_FndAppendListObject(NNSFndList *list, void *object) {
    NNSFndLink *c;

    if (list->mHead == 0) {
        SetFirstObject(list, object);
        return;
    }
    c = PTR_AT(NNSFndLink, object, list->mLinkOffset);
    c->mPrevObject = list->mTail;
    c->mNextObject = 0;
    PTR_AT(NNSFndLink, list->mTail, list->mLinkOffset)->mNextObject = object;
    list->mTail = object;
    list->mCount++;
}

void NNS_FndPrependListObject(NNSFndList *list, void *object) {
    NNSFndLink *c;

    if (list->mHead == 0) {
        SetFirstObject(list, object);
        return;
    }
    c = PTR_AT(NNSFndLink, object, list->mLinkOffset);
    c->mPrevObject = 0;
    c->mNextObject = list->mHead;
    PTR_AT(NNSFndLink, list->mHead, list->mLinkOffset)->mPrevObject = object;
    list->mHead = object;
    list->mCount++;
}

void NNS_FndInsertListObject(NNSFndList *list, void *target, void *object) {
    NNSFndLink *d;
    NNSFndLink *e;
    void *f;
    if (target == 0) {
        NNS_FndAppendListObject(list, object);
        return;
    }
    if (target == list->mHead) {
        NNS_FndPrependListObject(list, object);
        return;
    }
    e = PTR_AT(NNSFndLink, object, list->mLinkOffset);
    f = PTR_AT(NNSFndLink, target, list->mLinkOffset)->mPrevObject;
    d = PTR_AT(NNSFndLink, f, list->mLinkOffset);
    e->mPrevObject = f;
    e->mNextObject = target;
    d->mNextObject = object;
    PTR_AT(NNSFndLink, target, list->mLinkOffset)->mPrevObject = object;
    list->mCount++;
}

void NNS_FndRemoveListObject(NNSFndList *list, void *object) {
    NNSFndLink *c;

    c = PTR_AT(NNSFndLink, object, list->mLinkOffset);
    if (c->mPrevObject == 0) {
        list->mHead = c->mNextObject;
    } else {
        PTR_AT(NNSFndLink, c->mPrevObject, list->mLinkOffset)->mNextObject = c->mNextObject;
    }
    if (c->mNextObject == 0) {
        list->mTail = c->mPrevObject;
    } else {
        PTR_AT(NNSFndLink, c->mNextObject, list->mLinkOffset)->mPrevObject = c->mPrevObject;
    }
    c->mPrevObject = 0;
    c->mNextObject = 0;
    list->mCount--;
}

void *NNS_FndGetNextListObject(NNSFndList *list, void *object) {
    if (object == 0) {
        return list->mHead;
    }
    return (PTR_AT(NNSFndLink, object, list->mLinkOffset))->mNextObject;
}

// Returns the element before object, or the last element when object is NULL.
void *NNS_FndGetPrevListObject(NNSFndList *list, void *object) {
    if (object == 0) {
        return list->mTail;
    }
    return (PTR_AT(NNSFndLink, object, list->mLinkOffset))->mPrevObject;
}

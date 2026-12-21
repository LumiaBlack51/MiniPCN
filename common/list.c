#include "common/list.h"
#include "common/base.h"

#include <assert.h>
#include <stdlib.h>

struct ListNode
{
    void *item;
    ListNode *next;
};

struct List
{
    ListNode *first;
    ListNode *last;
    size_t size;
    DestroyItem destroy;
};

List *list_create(DestroyItem destroy)
{
    List *list = mem_alloc(1, sizeof(*list));
    list->destroy = destroy;
    return list;
}

void list_destroy(List *list)
{
    if (!list)
    {
        return;
    }
    ListNode *node = list->first;
    while (node)
    {
        ListNode *next = node->next;
        if (list->destroy)
        {
            list->destroy(node->item);
        }
        free(node);
        node = next;
    }
    free(list);
}

const ListNode *list_append(List *list, void *item)
{
    assert(item);
    ListNode *node = mem_alloc(1, sizeof(*node));
    node->item = item;
    if (list->last)
    {
        list->last->next = node;
    }
    else
    {
        list->first = node;
    }
    list->last = node;
    list->size++;
    return node;
}

size_t list_size(const List *list)
{
    return list->size;
}

const ListNode *list_first(const List *list)
{
    return list->first;
}

const ListNode *list_next(const ListNode *node)
{
    return node ? node->next : NULL;
}

void *list_item(const ListNode *node)
{
    return node ? node->item : NULL;
}

void *list_at(const List *list, size_t index)
{
    const ListNode *node = list_first(list);
    while (node && index > 0)
    {
        node = list_next(node);
        index--;
    }
    return list_item(node);
}

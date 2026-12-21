#ifndef MINIPCN_LIST_H
#define MINIPCN_LIST_H

#include <stddef.h>

/* An ordered singly linked container with stable node addresses. */
typedef struct List List;
/* A list-owned node. Use a node pointer as a forward iterator. */
typedef struct ListNode ListNode;
/* Release one owned payload when the list is destroyed. */
typedef void (*DestroyItem)(void *item);

/* Return an owned empty list. NULL destroy means payloads are borrowed. */
List *list_create(DestroyItem destroy);
/* Release list, nodes and owned items. NULL is safe. */
void list_destroy(List *list);
/* Append a non-null item under the list's ownership policy. Return a borrowed node. */
const ListNode *list_append(List *list, void *item);
/* Return the number of nodes in list. */
size_t list_size(const List *list);
/* Return the borrowed first node or NULL for an empty list. */
const ListNode *list_first(const List *list);
/* Return the borrowed successor, or NULL at or past the end. */
const ListNode *list_next(const ListNode *node);
/* Return the borrowed payload, or NULL for a NULL node. */
void *list_item(const ListNode *node);
/* Return the borrowed item at zero-based index, or NULL out of range. */
void *list_at(const List *list, size_t index);

#endif

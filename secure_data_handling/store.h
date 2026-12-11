#ifndef STORE_H
#define STORE_H

#include "session.h"

/**
 * struct node - a node in the store
 * @s: the session
 * @next: next node
 */
typedef struct node
{
	session_t *s;
	struct node *next;
} node_t;

/**
 * struct store - a store of sessions
 * @head: first node
 * @count: number of sessions
 */
typedef struct store
{
	node_t *head;
	int count;
} store_t;

store_t *store_create(void);
int store_insert(store_t *st, int id, const char *data);
session_t *store_get(store_t *st, int id);
int store_update(store_t *st, int id, const char *data);
int store_delete(store_t *st, int id);
void store_clear(store_t *st);
void store_destroy(store_t *st);

#endif

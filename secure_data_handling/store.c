#include <stdlib.h>
#include <string.h>
#include "store.h"

/**
 * store_init - initializes an empty store
 * @st: the store
 */
void store_init(store_t *st)
{
	if (st != NULL)
		st->head = NULL;
}

/**
 * store_add - adds a session; the store takes ownership of it
 * @st: the store
 * @s: the session (destroyed here if it cannot be added)
 *
 * Return: 1 on success, 0 on failure or duplicate id
 */
int store_add(store_t *st, session_t *s)
{
	node_t *n;

	if (s == NULL)
		return (0);
	if (st == NULL || s->id == NULL || store_get(st, s->id) != NULL)
	{
		session_destroy(s);
		return (0);
	}
	n = malloc(sizeof(*n));
	if (n == NULL)
	{
		session_destroy(s);
		return (0);
	}
	n->sess = s;
	n->next = st->head;
	st->head = n;
	return (1);
}

/**
 * store_get - finds a session by id
 * @st: the store
 * @id: the id to look for
 *
 * Return: the session, or NULL if not found
 */
session_t *store_get(store_t *st, const char *id)
{
	node_t *cur;

	if (st == NULL || id == NULL)
		return (NULL);
	for (cur = st->head; cur != NULL; cur = cur->next)
	{
		if (cur->sess && cur->sess->id && strcmp(cur->sess->id, id) == 0)
			return (cur->sess);
	}
	return (NULL);
}

/**
 * store_delete - removes a session by id
 * @st: the store
 * @id: the id to delete
 * @out: if not NULL, receives the session (caller must destroy it);
 *       if NULL, the session is destroyed here
 *
 * Return: 1 if deleted, 0 if not found
 */
int store_delete(store_t *st, const char *id, session_t **out)
{
	node_t *cur, *prev = NULL;

	if (out != NULL)
		*out = NULL;
	if (st == NULL || id == NULL)
		return (0);
	for (cur = st->head; cur != NULL; prev = cur, cur = cur->next)
	{
		if (cur->sess && cur->sess->id && strcmp(cur->sess->id, id) == 0)
		{
			if (prev != NULL)
				prev->next = cur->next;
			else
				st->head = cur->next;
			if (out != NULL)
				*out = cur->sess;
			else
				session_destroy(cur->sess);
			free(cur);
			return (1);
		}
	}
	return (0);
}

/**
 * store_destroy - frees every node and session in the store
 * @st: the store
 */
void store_destroy(store_t *st)
{
	node_t *cur, *next;

	if (st == NULL)
		return;
	cur = st->head;
	while (cur != NULL)
	{
		next = cur->next;
		session_destroy(cur->sess);
		free(cur);
		cur = next;
	}
	st->head = NULL;
}

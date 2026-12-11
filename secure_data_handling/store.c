#include <stdlib.h>
#include "store.h"

/**
 * store_create - creates an empty store
 *
 * Return: pointer to the store, or NULL on failure
 */
store_t *store_create(void)
{
	store_t *st;

	st = malloc(sizeof(store_t));
	if (st == NULL)
		return (NULL);
	st->head = NULL;
	st->count = 0;
	return (st);
}

/**
 * store_get - finds a session by ID
 * @st: the store
 * @id: session ID
 *
 * Return: the session, or NULL if not found
 */
session_t *store_get(store_t *st, int id)
{
	node_t *n;

	if (st == NULL)
		return (NULL);
	for (n = st->head; n != NULL; n = n->next)
	{
		if (n->s->id == id)
			return (n->s);
	}
	return (NULL);
}

/**
 * store_insert - adds a new session to the store
 * @st: the store
 * @id: session ID
 * @data: session data
 *
 * Return: 0 on success, -1 on failure or duplicate ID
 */
int store_insert(store_t *st, int id, const char *data)
{
	node_t *n;
	session_t *s;

	if (st == NULL || data == NULL)
		return (-1);
	if (store_get(st, id) != NULL)
		return (-1);
	s = session_create(id, data);
	if (s == NULL)
		return (-1);
	n = malloc(sizeof(node_t));
	if (n == NULL)
	{
		session_free(s);
		return (-1);
	}
	n->s = s;
	n->next = st->head;
	st->head = n;
	st->count++;
	return (0);
}

/**
 * store_update - updates the data of a stored session
 * @st: the store
 * @id: session ID
 * @data: new data
 *
 * Return: 0 on success, -1 on failure
 */
int store_update(store_t *st, int id, const char *data)
{
	return (session_update(store_get(st, id), data));
}

/**
 * store_delete - removes a session from the store
 * @st: the store
 * @id: session ID
 *
 * Return: 0 on success, -1 if not found
 */
int store_delete(store_t *st, int id)
{
	node_t *n, *prev = NULL;

	if (st == NULL)
		return (-1);
	for (n = st->head; n != NULL; prev = n, n = n->next)
	{
		if (n->s->id == id)
		{
			if (prev == NULL)
				st->head = n->next;
			else
				prev->next = n->next;
			session_free(n->s);
			free(n);
			st->count--;
			return (0);
		}
	}
	return (-1);
}

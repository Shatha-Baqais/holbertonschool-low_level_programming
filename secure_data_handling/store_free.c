#include <stdlib.h>
#include "store.h"

/**
 * store_clear - removes all sessions (store stays usable)
 * @st: the store
 */
void store_clear(store_t *st)
{
	node_t *n, *next;

	if (st == NULL)
		return;
	n = st->head;
	while (n != NULL)
	{
		next = n->next;
		session_free(n->s);
		free(n);
		n = next;
	}
	st->head = NULL;
	st->count = 0;
}

/**
 * store_destroy - frees the store and everything in it
 * @st: the store
 */
void store_destroy(store_t *st)
{
	if (st == NULL)
		return;
	store_clear(st);
	free(st);
}

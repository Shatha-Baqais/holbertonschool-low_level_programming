#include <stdlib.h>
#include <string.h>
#include "session.h"

/**
 * session_create - creates a new session
 * @id: session ID
 * @data: session data (copied)
 *
 * Return: pointer to the session, or NULL on failure
 */
session_t *session_create(int id, const char *data)
{
	session_t *s;

	if (data == NULL)
		return (NULL);
	s = malloc(sizeof(session_t));
	if (s == NULL)
		return (NULL);
	s->data = strdup(data);
	if (s->data == NULL)
	{
		free(s);
		return (NULL);
	}
	s->id = id;
	return (s);
}

/**
 * session_update - replaces the data of a session
 * @s: the session
 * @data: new data (copied)
 *
 * Return: 0 on success, -1 on failure (old data kept)
 */
int session_update(session_t *s, const char *data)
{
	char *copy;

	if (s == NULL || data == NULL)
		return (-1);
	copy = strdup(data);
	if (copy == NULL)
		return (-1);
	free(s->data);
	s->data = copy;
	return (0);
}

/**
 * session_free - frees a session and its data
 * @s: the session
 */
void session_free(session_t *s)
{
	if (s == NULL)
		return;
	free(s->data);
	free(s);
}

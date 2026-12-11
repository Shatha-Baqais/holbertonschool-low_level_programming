#ifndef SESSION_H
#define SESSION_H

/**
 * struct session - a user session
 * @id: session ID
 * @data: session data (heap string)
 */
typedef struct session
{
	int id;
	char *data;
} session_t;

session_t *session_create(int id, const char *data);
int session_update(session_t *s, const char *data);
void session_free(session_t *s);

#endif

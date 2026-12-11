#include <stdlib.h>
#include <string.h>
#include "session.h"

/**
 * session_create - creates a new session
 * @id: the session identifier (copied)
 * @uid: the user id
 * @data: initial session data (copied), or NULL
 * @data_len: length of data in bytes
 *
 * Return: pointer to the new session, or NULL on failure
 */
session_t *session_create(const char *id, unsigned int uid,
			  const unsigned char *data, size_t data_len)
{
	session_t *s;

	if (id == NULL || (data_len > 0 && data == NULL))
		return (NULL);

	s = malloc(sizeof(*s));
	if (s == NULL)
		return (NULL);

	s->id = strdup(id);
	if (s->id == NULL)
	{
		free(s);
		return (NULL);
	}
	s->uid = uid;

	if (data_len > 0)
	{
		s->data = malloc(data_len);
		if (s->data == NULL)
		{
			free(s->id);
			free(s);
			return (NULL);
		}
		memcpy(s->data, data, data_len);
		s->data_len = data_len;
	}
	else
	{
		s->data = NULL;
		s->data_len = 0;
	}

	return (s);
}

/**
 * session_set_data - replaces the session's data
 * @s: the session
 * @data: the new data (copied)
 * @data_len: length of the new data in bytes (0 frees the data)
 *
 * Return: 1 on success, 0 on failure
 */
int session_set_data(session_t *s, const unsigned char *data, size_t data_len)
{
	unsigned char *tmp;

	if (s == NULL || (data_len > 0 && data == NULL))
		return (0);

	if (data_len == 0)
	{
		free(s->data);
		s->data = NULL;
		s->data_len = 0;
		return (1);
	}

	tmp = realloc(s->data, data_len);
	if (tmp == NULL)
		return (0);              /* s->data still valid, unchanged */

	s->data = tmp;
	memcpy(s->data, data, data_len);
	s->data_len = data_len;
	return (1);
}

/**
 * session_destroy - frees a session and all its owned memory
 * @s: the session to destroy
 *
 * Return: Nothing.
 */
void session_destroy(session_t *s)
{
	if (s == NULL)
		return;

	free(s->id);     /* safe: id was strdup'd in create */
	free(s->data);
	free(s);
}

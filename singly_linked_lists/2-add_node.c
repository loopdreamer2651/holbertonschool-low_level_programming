#include "lists.h"
#include <stdlib.h>

list_t *add_node(list_t **head, const char *str)
{
	list_t *newNode;

	newNode = malloc(sizeof(list_t));

	if (newNode == NULL)
		return (NULL);

	if (str != NULL)
	{
		newNode->str = strdup(str);
		if (newNode-> str == NULL)
		{
			free(newNode);
			return (NULL);
		}
		newNode->next = *head;

		head = newNode;
	}
	return (newNode);
}

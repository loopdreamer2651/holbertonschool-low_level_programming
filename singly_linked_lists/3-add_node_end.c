#include "lists.h"

/**
 * add_node_end - adds a new node at the end of a list_t list
 * @head: double pointer to the head of the list.
 *        We receive the ADDRESS of the caller's head pointer so we can
 *        update it. `head` itself is a local copy (a list_t **); writing
 *        `*head = newNode` modifies the caller's `list_t *` variable.
 *        Writing `head = newNode` would only reassign the local param
 *        and be lost on return — that was the bug.
 * @str: string to store in the new node (must be duplicated; caller keeps
 *       ownership of their buffer)
 *
 * Return: address of the new node, or NULL on failure
 */

list_t *add_node_end(list_t **head, const char *str)
{
	list_t *newNode;
	list_t *temp;
	unsigned int len;

	newNode = malloc(sizeof(list_t));
	len = 0;

	if (newNode == NULL)
		return (NULL);

	if (str != NULL)
	{
		newNode->str = strdup(str);
		if (newNode->str == NULL)
		{
			free(newNode);
			return (NULL);
		}
		while (str[len] != '\0')
			len++;
	}
	newNode->len = len;
	newNode->next = NULL;
	if (*head == NULL)
	{
		*head = newNode;
		return (newNode);
	}

	temp = *head;
	while (temp->next != NULL)
		temp = temp->next;

	temp->next = newNode;

	return (newNode);
}

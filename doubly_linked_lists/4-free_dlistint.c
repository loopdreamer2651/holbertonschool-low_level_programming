#include "lists.h"
/*
 * free_dlistint - free the given node of a dlistint_t list
 * @head: pointer to the node
 *
 * Return: void
*/

void free_dlistint(dlistint_t *head)
{
	dlistint_t *tmp;

	if (head == NULL)
		return;

	while (head != NULL)
	{
		tmp = head->next;
		free(head);
		head = tmp;
	}
}

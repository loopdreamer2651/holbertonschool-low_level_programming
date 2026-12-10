#include "lists.h"

/**
 * delete_dnodeint_at_index - delete the node at a given index of a dlistint_t list
 * @head: double pointer to the head of the list
 * @index: index of the node to be deleted, starting from 0
 *
 * Return: 1 on success, -1 on failure (invalid index or NULL head)
 */
int delete_dnodeint_at_index(dlistint_t **head, unsigned int index)
{
	unsigned int count;
	dlistint_t *tmp;

	count = 0;

	if (*head == NULL || head == NULL)
		return (-1);

	tmp = *head;

	if (index == 0)
	{
		*head = tmp->next;
		if (*head != NULL)
			(*head)->prev = NULL;
		free(tmp);
		return (1);
	}


	while (tmp != NULL && count < index - 1)
	{
		tmp = tmp->next;
		count++;
	}

	if (tmp == NULL)
		return (-1);

	tmp->prev->next = tmp->next;
	if (tmp->next == NULL)
		tmp->next->prev = tmp->prev;

	free(tmp);
	return (1);
}

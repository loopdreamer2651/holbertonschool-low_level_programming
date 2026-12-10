#include "lists.h"
/**
 * insert_dnodeint_at_index - insert a new node at a given index
 * @h: double pointer to the head of the dlistint_t list
 * @idx: index of the list where the new node should be added (starts at 0)
 * @n: integer value to store in the new node
 *
 * Return: pointer to the new node, or NULL on failure or if idx is invalid
 */

dlistint_t *insert_dnodeint_at_index(dlistint_t **h, unsigned int idx, int n)
{
	dlistint_t *newNode;
	dlistint_t *tmp;
	unsigned int count;

	count = 0;

	if (h == NULL)
		return (NULL);

	newNode = malloc(sizeof(dlistint_t));

	if (newNode == NULL)
		return (NULL);

	newNode->n = n;

	tmp = *h;

	if (idx == 0)
		return (add_dnodeint(h, n));

	while (tmp->next != NULL)
	{
		if (count == idx - 1)
		{
			if (tmp->next == NULL)
				return (add_dnodeint_end(h, n));

			newNode->next = tmp->next;
			newNode->prev = tmp;
			tmp->next = newNode;
			return (newNode);
		}
		tmp = tmp->next;
		count++;
	}

	if (tmp->next == NULL)
		return (add_dnodeint_end(h, n));


	return (NULL);
}

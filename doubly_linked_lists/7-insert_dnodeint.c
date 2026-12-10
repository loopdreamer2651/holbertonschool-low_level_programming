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
	dlistint_t *newNode, *tmp;
	unsigned int count = 0;

	if (h == NULL)          /* must be FIRST */
		return (NULL);

	if (idx == 0)
		return (add_dnodeint(h, n));

	tmp = *h;
	while (tmp != NULL && count < idx - 1)
	{
		tmp = tmp->next;
		count++;
	}

	if (tmp == NULL)
		return (NULL);

	if (tmp->next == NULL)
		return (add_dnodeint_end(h, n));

	newNode = malloc(sizeof(dlistint_t));
	if (newNode == NULL)
		return (NULL);

	newNode->n = n;
	newNode->next = tmp->next;
	newNode->prev = tmp;
	tmp->next->prev = newNode;
	tmp->next = newNode;

	return (newNode);
}

#include "lists.h"
/**
 * get_dnodeint_at_index - gets the node which matches the index
 * @head - pointer to the head of the list
 * @index - the index of the wanted node
 *
 * Return - node of type dlistint_t
*/
dlistint_t *get_dnodeint_at_index(dlistint_t *head, unsigned int index)
{
	unsigned int count;

	count = 0;

	if (head == NULL)
		return (NULL);

	while (head != NULL)
	{
		if (count == index)
			return (head);
		head = head->next;
		count++;
	}
	return (NULL);

}

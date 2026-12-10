#include "lists.h"
/**
 * sum_dlistint - sum all the data (n) of a dlistint_t linked list
 * @head: pointer to the head of the list
 *
 * Return: the sum of all elements, 0 if the list is empty
 */
int sum_dlistint(dlistint_t *head)
{
	int sum;

	sum = 0;

	if (head == NULL)
		return (0);

	while (head != NULL)
	{
		sum += head->n;
		head = head->next;
	}
	return (sum);
}

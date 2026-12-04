#include "lists.h"
#include <stddef.h>

/**
 * free_list - frees a list_t list
 * @head: pointer to the first node
 *
 * Walk the list, saving `next` before freeing the current node,
 * and free each node's duplicated `str` before freeing the node.
 * `len` is an unsigned int (not a pointer) so it must NOT be freed.
 */
void free_list(list_t *head)
{
	list_t *tmp;

	while (head != NULL)
	{
		tmp = head->next;      /* save next before we free head */
		free(head->str);       /* free the strdup'd string */
		free(head);            /* free the node itself */
		head = tmp;            /* advance */
	}
}

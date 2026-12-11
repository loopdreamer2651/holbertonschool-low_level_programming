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
        dlistint_t *tmp;
        unsigned int count = 0;

        if (head == NULL || *head == NULL)
                return (-1);

        tmp = *head;

        /* Case 1: Deleting the first node (index 0) */
        if (index == 0)
        {
                *head = tmp->next;
                if (*head != NULL)
                        (*head)->prev = NULL;
                free(tmp);
                return (1);
        }

        /* Walk tmp directly to the node at 'index' */
        while (tmp != NULL && count < index)
        {
                tmp = tmp->next;
                count++;
        }

        /* If index is out of bounds */
        if (tmp == NULL)
                return (-1);

        /* Rewire the previous node to skip tmp */
        tmp->prev->next = tmp->next;

        /* Rewire the next node only if tmp is NOT the last node */
        if (tmp->next != NULL)
                tmp->next->prev = tmp->prev;

        free(tmp);
        return (1);
}

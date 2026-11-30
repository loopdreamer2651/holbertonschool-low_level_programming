#include "main.h"
/**
 * _strlen_recursion - returns the length of a string, using recursion
 * @s: the string to measure
 *
 * Return: the length of s
 */
int _strlen_recursion(char *s)
{
	int i;

	i = 0;

	if (s == NULL)
		return (i);

	if (*s == '\0')
	{
		return (i);
	}
	return (1 + _strlen_recursion(s + 1));
}

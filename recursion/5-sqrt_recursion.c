#include "main.h"
/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: the number to find the square root of
 *
 * Return: the natural square root of n, or -1 if n < 0 or n has no
 *         natural square root
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);
	if (n == 0 || n == 1)
		return (n);
	return (_sqrt_helper(n, 0));
}
/**
 * _sqrt_helper - finds the natural square root by trial
 * @n: the number whose square root is sought
 * @guess: current candidate root
 *
 * Return: the natural square root of n, or -1 if none exists
 */
int _sqrt_helper(int n, int guess)
{
	if (guess * guess == n)
		return (guess);

	if (guess * guess > n)
		return (-1);
	return (_sqrt_helper(n, guess + 1));
}

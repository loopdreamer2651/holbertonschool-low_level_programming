#include "main.h"
/**
 * is_prime_number - returns 1 if n is prime, 0 otherwise
 * @n: the number to test
 *
 * Return: 1 if n is prime, 0 otherwise
 */
int is_prime_number(int n)
{
	if (n < 2)
		return (0);
	return (_is_prime_helper(n, 2));
}
/**
 * _is_prime_helper - checks divisibility from divisor up to n/2
 * @n: the number to test
 * @divisor: current candidate divisor
 *
 * Return: 1 if n is prime, 0 otherwise
 */
int _is_prime_helper(int n, int divisor)
{
	if (divisor * divisor > n)
		return (1);
	if (n % divisor == 0)
		return (0);
	return (_is_prime_helper(n, divisor + 1));
}

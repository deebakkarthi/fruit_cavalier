/**
 * Include this file if you are using the "static" keyword
 * It has 3 different meanings and we don't want to confuse them.
 */

/**
 * This is to declare a private function that shouldn't be called from
 * other files
*/
#define internal static

/**
 * This is to declare a variable that has persistant storage across
 * function calls.
 * Example: strtok() uses this to remember the pointer of the string.
 */
#define local_persist static

/**
 * This is for global variables that should accessable to all files
 */
#define global static

#define ARR_SIZE(array) (sizeof(array) / sizeof(array[0]))

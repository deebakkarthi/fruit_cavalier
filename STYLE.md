# Order of Includes

Include headers in the following order:
- Related header (`foo.c` would include `foo.h`)
- C system headers
- Project headers


# Function docs

Javadoc-style
```c
/**
 * Documentation about the function
 *
 * @param documentation about the parameter
 * @return documentation about the return value
 */
 int foo(int bar);
```

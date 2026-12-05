#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* multi-line 's' --> t[0], t[1], etc */
int split(char *s, char **t)
{
	char *u, *v, *w, *x;
	int n = 0;

	u = malloc(strlen(s) + 1);
	v = strcpy(u, s);

	while (v && (*v != '\0'))
	{
		while (isspace(*v))
			v++;

		w = strchr(v, '\n');
		if (w)
		{
			x = w + 1;
			while ((w > v) && isspace(*(w-1)))
			{
				w--;
			}
			*w = '\0';
		}
		else
		{
			x = NULL;
		}

		if (v && (*v != '\0'))
		{
			t[n] = malloc(strlen(v) + 1);
			strcpy(t[n], v);
			n++;
		}

		v = x;
	}

	free(u);

	return n;
}

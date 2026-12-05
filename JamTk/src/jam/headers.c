/*
 * Copyright 1993, 2000 Christopher Seiwald.
 *
 * This file is part of Jam - see jam.c for Copyright information.
 */

# include "jam.h"
# include "filesys.h"
# include "hash.h"
# include "lists.h"
# include "parse.h"
# include "compile.h"
# include "rules.h"
# include "variable.h"
# include "regexp.h"
# include "headers.h"
# include "newstr.h"

/*
 * headers.c - handle #includes in source files
 *
 * Using regular expressions provided as the variable $(HDRSCAN), 
 * headers() searches a file for #include files and phonies up a
 * rule invocation:
 * 
 *	$(HDRRULE) <target> : <include files> ;
 *
 * External routines:
 *    headers() - scan a target for include files and call HDRRULE
 *
 * Internal routines:
 *    headers1() - using regexp, scan a file and build include LIST
 *
 * 04/13/94 (seiwald) - added shorthand L0 for null list pointer
 * 09/10/00 (seiwald) - replaced call to compile_rule with evaluate_rule,
 *		so that headers() doesn't have to mock up a parse structure
 *		just to invoke a rule.
 */

static LIST *headers1( LIST *l, char *file, int rec, regexp *re[] );

/*
 * headers() - scan a target for include files and call HDRRULE
 */

# define MAXINC 10

typedef struct _hdr HDR;

struct _hdr {
	char	*file;
	time_t	time;
	LIST	*head;
	HDR		*next;
	HDR		*tail;
};

static struct hash *hdrhash = 0;
static HDR *hdrlist = 0;

static HDR *hdr_append( HDR *l, HDR *nl )
{
	if( !nl )
	{
	}
	else if( !l )
	{
		l = nl;
	}
	else
	{
		l->tail->next = nl;
		l->tail = nl->tail;
	}

	return l;
}

static HDR *hdr_enter( char *file )
{
	HDR hdr, *h = &hdr;

	if( !hdrhash )
	    hdrhash = hashinit( sizeof( HDR ), "headers" );

	h->file = file;
	h->time = 0;
	h->head = 0;
	h->next = 0;
	h->tail = 0;

	if( hashenter( hdrhash, (HASHDATA **)&h ) )
	{
/* printf( "hdr_enter %s\n", file ); fflush( stdout ); */
		h->file = newstr( file );	/* never freed */
		h->tail = h;
		hdrlist = hdr_append( hdrlist, h );
	}

	return h;
}

static HDR *hdr_check( char *file )
{
	HDR hdr, *h = &hdr;

	h->file = file;
	if( hdrhash && hashcheck( hdrhash, (HASHDATA **)&h ) )
		return h;
	return 0;
}

void
headers( TARGET *t )
{
	LIST	*hdrscan;
	LIST	*hdrrule;
	LIST	*headlist = 0;
	LOL	lol;
	regexp	*re[ MAXINC ];
	int	rec = 0;
	HDR *h;
	time_t time;

	if( !( hdrscan = var_get( "HDRSCAN" ) ) || 
	    !( hdrrule = var_get( "HDRRULE" ) ) )
	        return;

	if( DEBUG_HEADER )
	    printf( "header scan %s\n", t->name );

	h = hdr_enter( t->boundname );
/*	if( file_time( h->file, &time ) < 0) return; */
	time = t->timestamp;
	if( h->time == time )
	{
/* printf( "header NOT scan %s\n", h->file ); fflush( stdout ); */
		if( !h->head ) return;

		lol_init( &lol );
		lol_add( &lol, list_new( L0, t->name ) );
		lol_add( &lol, h->head );
	
		evaluate_rule( hdrrule->string, &lol );

		lol.list[1] = 0;
		lol_free( &lol );

		return;
	}

	/* Compile all regular expressions in HDRSCAN */

	while( rec < MAXINC && hdrscan )
	{
	    re[rec++] = regcomp( hdrscan->string );
	    hdrscan = list_next( hdrscan );
	}

	/* Doctor up call to HDRRULE rule */
	/* Call headers1() to get LIST of included files. */

	lol_init( &lol );
	lol_add( &lol, list_new( L0, t->name ) );
	lol_add( &lol, headers1( headlist, t->boundname, rec, re ) );

	if( lol_get( &lol, 1 ) )
	    evaluate_rule( hdrrule->string, &lol );

	h->time = time;
	if( lol_get( &lol, 1 ) )
	{
		h->head = lol.list[1];
		lol.list[1] = 0;
	}

	/* Clean up */

	lol_free( &lol );

	while( rec )
	    free( (char *)re[--rec] );
}

/*
 * headers1() - using regexp, scan a file and build include LIST
 */

static LIST *
headers1( 
	LIST	*l,
	char	*file,
	int	rec,
	regexp	*re[] )
{
	FILE	*f;
	char	buf[ 1024 ];
	int		i;

	if( !( f = fopen( file, "r" ) ) )
	    return l;

	while( fgets( buf, sizeof( buf ), f ) )
	{
	    for( i = 0; i < rec; i++ )
		if( regexec( re[i], buf ) && re[i]->startp[1] )
	    {
		re[i]->endp[1][0] = '\0';

		if( DEBUG_HEADER )
		    printf( "header found: %s\n", re[i]->startp[1] );

		l = list_new( l, newstr( re[i]->startp[1] ) );
	    }
	}

	fclose( f );

	return l;
}

void
regerror( char *s )
{
	printf( "re error %s\n", s );
}

void hdr_read( FILE *f )
{
	char buf[ 1024 ];
	HDR *h = 0;
	int n;
	time_t timeval;

	while( fgets( buf, sizeof( buf ), f ) )
	{
		buf[ strlen( buf ) - 1 ] = '\0'; /* zap newline */

		if( !buf[0] )
			continue;

		if( buf[0] == '\t' )
		{
			h->head = list_new( h->head, newstr( buf + 1 ) );
			continue;
		}
		
		sscanf( buf, "%ld %n", &timeval, &n );
		h = hdr_enter( buf + n );
		h->time = timeval;
	}
}

void hdr_write( FILE *f )
{
	HDR *h;

	for( h = hdrlist; h; h = h->next )
	{
		LIST *l;
		fprintf( f, "%ld %s\n", h->time, h->file );
		for( l = h->head; l; l = list_next( l ) )
		{
			fprintf( f, "\t%s\n", l->string );
		}
		fprintf( f, "\n" );
	}
}

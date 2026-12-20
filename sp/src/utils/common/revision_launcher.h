#pragma once

#include <stdlib.h>

// The editor profiles share bin with the stock tools. Never search the
// working directory or fall back to a stock DLL for a Revision launcher.
static bool GetRevisionCompanion( const char *launcher, char *dll, int size )
{
	char exe[MAX_PATH];
	DWORD length = GetModuleFileNameA( NULL, exe, sizeof( exe ) );
	if ( !length || length >= sizeof( exe ) )
	{
		fprintf( stderr, "Cannot resolve compiler executable path.\n" );
		exit( 1 );
	}

	if ( Q_stricmp( Q_UnqualifiedFileName( exe ), launcher ) )
		return false;

	Q_StripExtension( exe, dll, size );
	Q_strncat( dll, "_dll.dll", size, COPY_ALL_CHARACTERS );
	printf( "Revision compiler: %s\n", exe );
	return true;
}

static void PrintRevisionCompanion( CSysModule *module )
{
	char path[512];
	DWORD length = GetModuleFileNameA( reinterpret_cast<HMODULE>( module ), path, sizeof( path ) );
	if ( length && length < sizeof( path ) )
		printf( "Revision module: %s\n", path );
}

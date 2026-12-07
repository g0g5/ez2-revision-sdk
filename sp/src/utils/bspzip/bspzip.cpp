//========= Mapbase - https://github.com/mapbase-source/source-sdk-2013 ============//
//
// Purpose: Implementation of BSPZIP
// Author: Nooodles
//
//=============================================================================//
#include "tier0/platform.h"
#include <windows.h>
#include "../common/cmdlib.h"
#include "../common/bsplib.h"
#include "tier2/tier2.h"
#include "zip_utils.h"

static int Usage()
{
	Msg( "bspzip [-game <path>] <command>\n"
	     "  -dir <bsp>\n"
	     "  -extract <bsp> <zip>\n"
	     "  -extractfiles <bsp> <directory>\n"
	     "  -addfile <bsp> <pak-path> <file> <output-bsp>\n"
	     "  -addfiles <bsp> <pak-directory> <list> <output-bsp>\n"
	     "  -addlist <bsp> <list> <output-bsp>\n"
	     "  -addorupdatelist <bsp> <list> <output-bsp>\n"
	     "  -extractcubemaps <bsp> <directory>\n"
	     "  -deletecubemaps <bsp>\n"
	     "  -repack [-compress] <bsp>\n" );
	return 1;
}

// Reject Windows aliases (including device names) as well as rooted paths and ..
static bool IsPakPath( const char *pName )
{
	while ( *pName )
	{
		const char *pEnd = pName + strcspn( pName, "/\\" );
		int length = pEnd - pName;
		if ( !length || pEnd[-1] == '.' || pEnd[-1] == ' ' )
			return false;

		for ( const char *p = pName; p != pEnd; ++p )
		{
			if ( static_cast<unsigned char>( *p ) < 32 || strchr( ":*?<>|\"", *p ) )
				return false;
		}

		// DOS device names are reserved even when they have an extension.
		int stemLength = 0;
		while ( stemLength < length && pName[stemLength] != '.' )
			++stemLength;
		while ( stemLength > 0 && pName[stemLength - 1] == ' ' )
			--stemLength;
		if ( ( stemLength == 3 && ( !V_strnicmp( pName, "con", 3 ) || !V_strnicmp( pName, "prn", 3 ) ||
		                           !V_strnicmp( pName, "aux", 3 ) || !V_strnicmp( pName, "nul", 3 ) ) ) ||
		     ( stemLength == 4 && ( !V_strnicmp( pName, "com", 3 ) || !V_strnicmp( pName, "lpt", 3 ) ) ) )
			return false;

		if ( !*pEnd )
			return true;
		pName = pEnd + 1;
	}
	return false;
}

static bool IsCubemap( const char *pName, const char *pPrefix )
{
	const int length = V_strlen( pPrefix );
	if ( V_strnicmp( pName, pPrefix, length ) )
		return false;
	const char *pFile = pName + length;
	if ( !V_stricmp( pFile, "cubemapdefault.vtf" ) || !V_stricmp( pFile, "cubemapdefault.hdr.vtf" ) )
		return true;
	if ( *pFile++ != 'c' )
		return false;

	// Baked cubemap filenames use the three signed cubemap coordinates.
	for ( int i = 0; i < 3; ++i )
	{
		if ( *pFile == '-' )
			++pFile;
		if ( *pFile < '0' || *pFile > '9' )
			return false;
		while ( *pFile >= '0' && *pFile <= '9' )
			++pFile;
		if ( i < 2 && *pFile++ != '_' )
			return false;
	}
	return !V_stricmp( pFile, ".vtf" ) || !V_stricmp( pFile, ".hdr.vtf" );
}

static bool WriteExtractedEntry( const char *pOutput, const CUtlBuffer &data )
{
	HANDLE file = CreateFileA( pOutput, GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
	                           FILE_FLAG_OPEN_REPARSE_POINT, NULL );
	if ( file == INVALID_HANDLE_VALUE )
		return false;

	BY_HANDLE_FILE_INFORMATION info;
	DWORD written;
	const bool success = GetFileInformationByHandle( file, &info ) && info.nNumberOfLinks == 1 &&
	                     !( info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT ) &&
	                     WriteFile( file, data.Base(), data.TellPut(), &written, NULL ) &&
	                     written == data.TellPut() && SetEndOfFile( file );
	CloseHandle( file );
	return success;
}

static bool ExtractEntry( const char *pRoot, const char *pName )
{
	char output[MAX_PATH];
	if ( !IsPakPath( pName ) || V_snprintf( output, sizeof( output ), "%s\\%s", pRoot, pName ) >= sizeof( output ) )
		return false;
	V_FixSlashes( output );

	// Check every destination component before writing. Do not follow a link out of the selected directory.
	for ( char *p = output + V_strlen( pRoot ) + 1; ; ++p )
	{
		if ( *p != '\\' && *p != '\0' )
			continue;
		const bool directory = *p != '\0';
		*p = '\0';
		const DWORD attributes = GetFileAttributesA( output );
		if ( attributes == INVALID_FILE_ATTRIBUTES )
		{
			if ( directory && !CreateDirectoryA( output, NULL ) )
				return false;
		}
		else if ( ( attributes & FILE_ATTRIBUTE_REPARSE_POINT ) ||
		          directory != ( ( attributes & FILE_ATTRIBUTE_DIRECTORY ) != 0 ) )
			return false;
		if ( !directory )
			break;
		*p = '\\';
	}

	CUtlBuffer data;
	return GetPakFile()->ReadFileFromZip( pName, false, data ) &&
	       WriteExtractedEntry( output, data );
}

static int ExtractFiles( const char *pRoot, const char *pCubemapPrefix )
{
	char root[MAX_PATH];
	const DWORD length = GetFullPathNameA( pRoot, sizeof( root ), root, NULL );
	if ( !length || length >= sizeof( root ) )
		return 1;
	g_pFullFileSystem->CreateDirHierarchy( root );
	if ( !g_pFullFileSystem->IsDirectory( root ) )
	{
		Warning( "Cannot create extraction directory: %s\n", root );
		return 1;
	}

	bool success = true;
	int id = -1;
	int size;
	char name[MAX_PATH];
	while ( ( id = GetPakFile()->GetNextFilename( id, name, sizeof( name ), size ) ) != -1 )
	{
		if ( pCubemapPrefix && !IsCubemap( name, pCubemapPrefix ) )
			continue;
		if ( !ExtractEntry( root, name ) )
		{
			Warning( "Cannot extract pak entry: %s\n", name );
			success = false;
		}
	}
	return success ? 0 : 1;
}

// Keep the previous destination intact unless the complete replacement was written.
class CMapOutput
{
public:
	explicit CMapOutput( const char *pDestination )
	{
		m_Temporary[0] = '\0';
		char *pFilename;
		DWORD length = GetFullPathNameA( pDestination, sizeof( m_Destination ), m_Destination, &pFilename );
		if ( length && length < sizeof( m_Destination ) && pFilename )
		{
			char directory[MAX_PATH];
			V_strncpy( directory, m_Destination, sizeof( directory ) );
			directory[pFilename - m_Destination] = '\0';
			if ( !GetTempFileNameA( directory, "bsp", 0, m_Temporary ) )
				m_Temporary[0] = '\0';
		}
		if ( !m_Temporary[0] )
			Warning( "Cannot create temporary output for %s\n", pDestination );
	}

	~CMapOutput()
	{
		if ( m_Temporary[0] )
			DeleteFileA( m_Temporary );
	}

	bool IsReady() const { return m_Temporary[0] != '\0'; }
	const char *Path() const { return m_Temporary; }

	bool Commit()
	{
		if ( !MoveFileExA( m_Temporary, m_Destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH ) )
		{
			Warning( "Cannot replace %s\n", m_Destination );
			return false;
		}
		m_Temporary[0] = '\0';
		return true;
	}

private:
	char m_Temporary[MAX_PATH];
	char m_Destination[MAX_PATH];
};

static bool SavePak( const char *pBSP, const char *pOutput )
{
	CMapOutput output( pOutput );
	if ( !output.IsReady() )
		return false;

	CUtlBuffer data;
	GetPakFile()->SaveToBuffer( data );
	return SetPakFileLump( pBSP, output.Path(), data.Base(), data.TellPut() ) && output.Commit();
}

static bool AddEntry( const char *pName, const char *pFile )
{
	CUtlBuffer data;
	if ( !IsPakPath( pName ) || !g_pFileSystem->ReadFile( pFile, NULL, data ) )
	{
		Warning( "Cannot add %s as %s\n", pFile, pName );
		return false;
	}
	GetPakFile()->AddBufferToZip( pName, data.Base(), data.TellPut(), false );
	return true;
}

static bool ReadListLine( CUtlBuffer &list, char *pLine, int capacity )
{
	const char *pStart = static_cast<const char *>( list.Base() ) + list.TellGet();
	const int remaining = list.GetBytesRemaining();
	const char *pNewline = static_cast<const char *>( memchr( pStart, '\n', remaining ) );
	int length = pNewline ? pNewline - pStart : remaining;
	list.SeekGet( CUtlBuffer::SEEK_CURRENT, length + ( pNewline ? 1 : 0 ) );
	while ( length && isspace( static_cast<unsigned char>( pStart[length - 1] ) ) )
		--length;
	if ( !length || length >= capacity || memchr( pStart, '\0', length ) )
		return false;
	memcpy( pLine, pStart, length );
	pLine[length] = '\0';
	return true;
}

static bool AddList( const char *pList, const char *pPrefix )
{
	CUtlBuffer list;
	if ( !g_pFileSystem->ReadFile( pList, NULL, list ) )
	{
		Warning( "Cannot read file list: %s\n", pList );
		return false;
	}

	while ( list.GetBytesRemaining() )
	{
		char name[MAX_PATH];
		char path[MAX_PATH];
		if ( ( !pPrefix && !ReadListLine( list, name, sizeof( name ) ) ) ||
		     !ReadListLine( list, path, sizeof( path ) ) ||
		     ( pPrefix && V_snprintf( name, sizeof( name ), "%s/%s", pPrefix, V_GetFileName( path ) ) >= sizeof( name ) ) )
		{
			Warning( "Invalid entry in file list: %s\n", pList );
			return false;
		}
		if ( !AddEntry( name, path ) )
			return false;
	}
	return true;
}

static int Repack( const char *pBSP, bool compress )
{
	CUtlBuffer input;
	CUtlBuffer output;
	CMapOutput replacement( pBSP );
	if ( !replacement.IsReady() ||
	     !g_pFileSystem->ReadFile( pBSP, NULL, input ) ||
	     !RepackBSP( input, output, compress ) ||
	     !g_pFileSystem->WriteFile( replacement.Path(), NULL, output ) ||
	     !replacement.Commit() )
	{
		Warning( "Cannot repack %s\n", pBSP );
		return 1;
	}

	Msg( "Successfully %s %s -- %d -> %d\n", compress ? "compressed" : "repacked", pBSP,
	     input.TellPut(), output.TellPut() );
	return 0;
}

int main( int argc, char **argv )
{
	--argc;
	++argv;
	const char *pGame = NULL;
	if ( argc >= 2 && !V_stricmp( argv[0], "-game" ) )
	{
		pGame = argv[1];
		argc -= 2;
		argv += 2;
	}
	if ( argc < 2 )
		return Usage();

	MathLib_Init( 2.2f, 2.2f, 0.0f, 2.0f );
	InitDefaultFileSystem();
	g_pFileSystem = g_pFullFileSystem;
	if ( pGame )
	{
		char gameDirectory[MAX_PATH];
		DWORD length = GetFullPathNameA( pGame, sizeof( gameDirectory ), gameDirectory, NULL );
		if ( !length || length >= sizeof( gameDirectory ) || !g_pFullFileSystem->IsDirectory( gameDirectory ) )
		{
			Warning( "Game directory not found: %s\n", pGame );
			return 1;
		}
		g_pFullFileSystem->AddSearchPath( gameDirectory, "GAME" );
	}

	const char *pCommand = argv[0];
	const bool repack = !V_stricmp( pCommand, "-repack" );
	const bool compress = repack && argc == 3 && !V_stricmp( argv[1], "-compress" );
	if ( repack && !compress && ( argc != 2 || !V_stricmp( argv[1], "-compress" ) ) )
		return Usage();

	const char *pInput = argv[compress ? 2 : 1];
	char bsp[MAX_PATH];
	const char *pBSP = g_pFullFileSystem->GetLocalPath( pInput, bsp, sizeof( bsp ) );
	if ( !pBSP )
	{
		Warning( "BSP not found: %s\n", pInput );
		return 1;
	}
	if ( repack )
		return Repack( pBSP, compress );
	if ( !V_stricmp( pCommand, "-extract" ) && argc == 3 )
	{
		void *pData;
		int size;
		if ( !GetPakFileLump( pBSP, &pData, &size ) )
			return 1;
		CUtlBuffer zip;
		zip.SetExternalBuffer( pData, size, size, CUtlBuffer::READ_ONLY );
		const bool written = size > 0 && g_pFileSystem->WriteFile( argv[2], NULL, zip );
		free( pData );
		if ( !written )
			Warning( "Cannot write pakfile: %s\n", argv[2] );
		return written ? 0 : 1;
	}

	if ( !LoadBSPFile_FileSystemOnly( pBSP ) )
		return 1;
	if ( !V_stricmp( pCommand, "-dir" ) && argc == 2 )
	{
		PrintBSPPackDirectory();
		return 0;
	}
	if ( !V_stricmp( pCommand, "-extractfiles" ) && argc == 3 )
		return ExtractFiles( argv[2], NULL );
	if ( !V_stricmp( pCommand, "-addfile" ) && argc == 5 )
		return AddEntry( argv[2], argv[3] ) && SavePak( pBSP, argv[4] ) ? 0 : 1;
	if ( !V_stricmp( pCommand, "-addfiles" ) && argc == 5 )
		return AddList( argv[3], argv[2] ) && SavePak( pBSP, argv[4] ) ? 0 : 1;
	if ( ( !V_stricmp( pCommand, "-addlist" ) || !V_stricmp( pCommand, "-addorupdatelist" ) ) && argc == 4 )
		return AddList( argv[2], NULL ) && SavePak( pBSP, argv[3] ) ? 0 : 1;

	const bool extractCubemaps = !V_stricmp( pCommand, "-extractcubemaps" ) && argc == 3;
	const bool deleteCubemaps = !V_stricmp( pCommand, "-deletecubemaps" ) && argc == 2;
	if ( extractCubemaps || deleteCubemaps )
	{
		char mapName[MAX_PATH];
		V_FileBase( pBSP, mapName, sizeof( mapName ) );
		char prefix[MAX_PATH];
		if ( V_snprintf( prefix, sizeof( prefix ), "materials/maps/%s/", mapName ) >= sizeof( prefix ) )
			return 1;
		if ( extractCubemaps )
			return ExtractFiles( argv[2], prefix );

		CUtlVector<CUtlString> names;
		int id = -1;
		int size;
		char name[MAX_PATH];
		while ( ( id = GetPakFile()->GetNextFilename( id, name, sizeof( name ), size ) ) != -1 )
		{
			if ( IsCubemap( name, prefix ) )
				names.AddToTail( CUtlString( name ) );
		}
		FOR_EACH_VEC( names, i )
			GetPakFile()->RemoveFileFromZip( names[i].String() );
		return SavePak( pBSP, pBSP ) ? 0 : 1;
	}
	return Usage();
}

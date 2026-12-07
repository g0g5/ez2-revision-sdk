//========= Copyright Valve Corporation, All rights reserved. ============//
#include "tier0/platform.h"
#include "tier1/lzmaDecoder.h"
#include "bsp_lzma.h"
#include "C/LzmaEnc.h"

#include "tier0/memdbgon.h"

static void *Alloc( void *, size_t size ) { return malloc( size ); }
static void Free( void *, void *pMemory ) { free( pMemory ); }
static ISzAlloc s_Allocator = { Alloc, Free };

unsigned char *LZMA_Compress( const unsigned char *pInput, unsigned int inputSize, unsigned int *pOutputSize )
{
	*pOutputSize = 0;
	// LZMA SDK work buffer estimate: 105% of the source size plus 64 KiB.
	size_t compressedSize = inputSize + inputSize / 20 + ( 1 << 16 );
	unsigned char *pOutput = static_cast<unsigned char *>( malloc( sizeof( lzma_header_t ) + compressedSize ) );
	if ( !pOutput )
		return NULL;

	lzma_header_t *pHeader = reinterpret_cast<lzma_header_t *>( pOutput );
	size_t propertySize = sizeof( pHeader->properties );
	CLzmaEncProps props;
	LzmaEncProps_Init( &props );
	props.numThreads = 1;
	props.reduceSize = inputSize;
	if ( LzmaEncode( pOutput + sizeof( *pHeader ), &compressedSize, pInput, inputSize, &props,
	                 pHeader->properties, &propertySize, 0, NULL, &s_Allocator, &s_Allocator ) != SZ_OK )
	{
		free( pOutput );
		return NULL;
	}

	pHeader->id = LZMA_ID;
	pHeader->actualSize = LittleLong( inputSize );
	pHeader->lzmaSize = LittleLong( compressedSize );
	*pOutputSize = sizeof( *pHeader ) + compressedSize;
	return pOutput;
}

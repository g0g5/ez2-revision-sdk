//========= Copyright Valve Corporation, All rights reserved. ============//
#ifndef BSP_LZMA_H
#define BSP_LZMA_H

// Returns a Source-format LZMA block. The caller owns the returned buffer.
unsigned char *LZMA_Compress( const unsigned char *pInput, unsigned int inputSize, unsigned int *pOutputSize );

#endif

#ifndef REVISION_LUX_COMPAT_H
#define REVISION_LUX_COMPAT_H

#include "../lux/stdshaders/BaseVSShader.h"

// Map the legacy spelling to LUX's base-parameter layout.
const ShaderMaterialVars_t BASETEXTURE = BaseTexture;
const ShaderMaterialVars_t BASETEXTURETRANSFORM = BaseTextureTransform;
const ShaderMaterialVars_t FRAME = Frame;
const ShaderMaterialVars_t FLASHLIGHTTEXTURE = FlashlightTexture;

#define SET_PARAM_STRING_IF_NOT_DEFINED( var, value ) \
	do { if ( (var) != -1 && !IsDefined( var ) ) SetString( var, value ); } while ( 0 )
#define SET_PARAM_FLOAT_IF_NOT_DEFINED( var, value ) \
	do { if ( (var) != -1 ) DefaultFloat( var, value ); } while ( 0 )
#define SET_PARAM_INT_IF_NOT_DEFINED( var, value ) \
	do { if ( (var) != -1 ) DefaultInt( var, value ); } while ( 0 )

#endif

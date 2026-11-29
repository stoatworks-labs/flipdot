#pragma once

#include <FFGLSDK.h>

namespace flipdot
{
/**
    Everything of the host's GL state the plugin touches, saved on the way in
    and put back on every way out: the fleet's `HostGLState`, carried from
    splitflap.

    The passes reset state to the FFGL default rather than to what the host
    had. Every `ffglex::Scoped*` clears to 0 on exit (texture, program, VAO,
    buffer), so the board pass left units 0 and 1 empty and unit 0 active,
    whatever the host had bound there; a buffer allocation cleared with its
    own clear colour and left that set; the quad left no VAO and no array
    buffer bound. A host that keeps any of it across a plugin call found it
    changed (`fdtest --glstate`).

    It also sets, for the passes only, what would silently change them if a
    host left it otherwise: blending off (it would blend the clip into the
    copy, the means into their buffer and the board into the host's frame),
    the depth test, culling and scissor off, no pixel buffer bound (a host's
    pack buffer would turn the read-back of the means into a write into it,
    and an unpack buffer every upload's pointer into an offset), and the pack
    and unpack alignment at 4. The read-back is one float a disc, Columns x 4
    bytes a row; at a pack alignment of 8 and an odd Columns every row after
    the first lands 4 bytes further on, the targets are read skewed, and the
    last rows are written past the end of the buffer. Cheap: a few dozen
    state queries a frame.

    `enabled = false` is the negative control (`Debug::noStateGuard`): the
    host gets the state the passes leave.
*/
struct HostGLState
{
	static constexpr int kUnits = 8;///< the board pass binds units 0 and 1; a host may use more

	explicit HostGLState( bool enabled ) : active( enabled )
	{
		if( !active )
			return;
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		glGetFloatv( GL_BLEND_COLOR, blendColour );
		blend       = glIsEnabled( GL_BLEND );
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		glGetIntegerv( GL_BLEND_SRC_RGB, &blendSrcRGB );
		glGetIntegerv( GL_BLEND_DST_RGB, &blendDstRGB );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &blendSrcAlpha );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &blendDstAlpha );
		glGetIntegerv( GL_BLEND_EQUATION_RGB, &blendEqRGB );
		glGetIntegerv( GL_BLEND_EQUATION_ALPHA, &blendEqAlpha );
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_PACK_ALIGNMENT, &packAlignment );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		for( int u = 0; u < kUnits; ++u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ u ] );
		}
		glActiveTexture( GL_TEXTURE0 );

		// Our passes, as FFGL's default state draws them.
		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, 0 );
		glPixelStorei( GL_PACK_ALIGNMENT, 4 );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
	}

	~HostGLState()
	{
		if( !active )
			return;
		for( int u = kUnits - 1; u >= 0; --u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ u ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, static_cast< GLuint >( packBuffer ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glPixelStorei( GL_PACK_ALIGNMENT, packAlignment );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		glBlendColor( blendColour[ 0 ], blendColour[ 1 ], blendColour[ 2 ], blendColour[ 3 ] );
		glBlendFuncSeparate( static_cast< GLenum >( blendSrcRGB ), static_cast< GLenum >( blendDstRGB ),
		                     static_cast< GLenum >( blendSrcAlpha ), static_cast< GLenum >( blendDstAlpha ) );
		glBlendEquationSeparate( static_cast< GLenum >( blendEqRGB ), static_cast< GLenum >( blendEqAlpha ) );
		Set( GL_BLEND, blend );
		Set( GL_DEPTH_TEST, depthTest );
		Set( GL_CULL_FACE, cullFace );
		Set( GL_SCISSOR_TEST, scissorTest );
	}

	HostGLState( const HostGLState& )            = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void Set( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}

	bool active = false;
	GLint viewport[ 4 ]      = {};
	GLfloat clearColour[ 4 ] = {};
	GLfloat blendColour[ 4 ] = {};
	GLboolean blend = GL_FALSE, depthTest = GL_FALSE, cullFace = GL_FALSE, scissorTest = GL_FALSE;
	GLint blendSrcRGB = 0, blendDstRGB = 0, blendSrcAlpha = 0, blendDstAlpha = 0, blendEqRGB = 0, blendEqAlpha = 0;
	GLint program = 0, vertexArray = 0, arrayBuffer = 0, packBuffer = 0, unpackBuffer = 0;
	GLint drawFramebuffer = 0, readFramebuffer = 0;
	GLint packAlignment = 4, unpackAlignment = 4;
	GLint activeTexture = GL_TEXTURE0;
	GLint textures[ kUnits ] = {};
};

} // namespace flipdot

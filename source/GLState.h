#pragma once

#include <FFGLSDK.h>

namespace valvefx
{
/**
	The host's GL state, taken on the way into a GL call and put back on every
	way out: the fleet's `HostGLState`, cut to what this plugin touches.
	Declared first in InitGL, ProcessOpenGL and DeInitGL, so it is destroyed
	after every `ffglex::Scoped*` and has the last word.

	Why it is needed here (all measured by `vatest --glstate`):

	- Every `ffglex::Scoped*` CLEARS its binding to 0 on exit rather than
	  restoring it. The display pass binds the program, textures on units 0,
	  1 and 2 and (inside `FFGLScreenQuad::Draw`) the vertex array, so each
	  frame left the host with no program, no texture on those units, unit 0
	  active and no vertex array; binding the host's FBO for the display left
	  its READ framebuffer at the host's draw target. InitGL's quad left no
	  vertex array and no array buffer.
	- The table upload set GL_UNPACK_ALIGNMENT to 4 and left it there, and it
	  and `PassBuffer::Ensure` bound textures on whatever unit the host had
	  active (unit 3 in the check), clearing it to 0. `PassBuffer::Clear`, on
	  the first frame, left the clear colour at transparent black.
	- A host's unpack buffer would turn every CPU pointer handed to
	  glTex*Image into an offset into it: InitGL's table allocation and every
	  row upload failed, the describing-function buffer could not be made, and
	  the effect drew nothing. Its row length and skips would shift the tables.
	  So no unpack buffer, alignment 4 and no row length or skips while drawing.
	- Every pass REPLACES what is in its target, so blending, a depth test,
	  face culling and a scissor are off while it draws: with a host's
	  additive blend left on, the describing-function table was added to the
	  last frame's (Composite moved by 0.135); with its scissor the picture was
	  clipped; with both faces culled nothing was drawn at all.

	The host's active unit is taken and unit 0 made active straight away, so
	nothing this plugin does reaches a unit beyond 0, 1 and 2.
*/
class HostGLState
{
public:
	HostGLState()
	{
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &unpackRowLength );
		glGetIntegerv( GL_UNPACK_SKIP_PIXELS, &unpackSkipPixels );
		glGetIntegerv( GL_UNPACK_SKIP_ROWS, &unpackSkipRows );
		for( GLint u = 0; u < kUnits; ++u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &textures[ u ] );
		}
		glActiveTexture( GL_TEXTURE0 );

		blend       = glIsEnabled( GL_BLEND );
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_CULL_FACE );
		glDisable( GL_SCISSOR_TEST );

		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 4 );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, 0 );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, 0 );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, 0 );
	}

	~HostGLState()
	{
		for( GLint u = kUnits - 1; u >= 0; --u )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + u ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textures[ u ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glPixelStorei( GL_UNPACK_ROW_LENGTH, unpackRowLength );
		glPixelStorei( GL_UNPACK_SKIP_PIXELS, unpackSkipPixels );
		glPixelStorei( GL_UNPACK_SKIP_ROWS, unpackSkipRows );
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

	static constexpr GLint kUnits = 3;///< the display pass binds 0, 1 and 2
	GLint program          = 0;
	GLint activeTexture    = GL_TEXTURE0;
	GLint vertexArray      = 0;
	GLint arrayBuffer      = 0;
	GLint unpackBuffer     = 0;
	GLint drawFramebuffer  = 0;
	GLint readFramebuffer  = 0;
	GLint viewport[ 4 ]    = {};
	GLfloat clearColour[ 4 ] = {};
	GLint unpackAlignment  = 4;
	GLint unpackRowLength  = 0;
	GLint unpackSkipPixels = 0;
	GLint unpackSkipRows   = 0;
	GLint textures[ kUnits ] = {};
	GLboolean blend = GL_FALSE, depthTest = GL_FALSE, cullFace = GL_FALSE, scissorTest = GL_FALSE;
};

} // namespace valvefx

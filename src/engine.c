#include "engine.h"
#include <GL/glew.h>
#include "matrix.h"
#include <SDL2/SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>

#define SHADER_TYPE_VERTEX   0x00
#define SHADER_TYPE_FRAGMENT 0x01
#define MAX_SPRITES 256

typedef struct shader_t
{
	const char * src;
	unsigned int type;
}
shader_t;

typedef struct sprite_internal_t
{
	float model[ 6 ];
	float srcx, srcy, srcw, srch;
}
sprite_internal_t;

static SDL_Window * window;
static unsigned int magnification = 4;
static unsigned int screen_width;
static unsigned int screen_height;
static unsigned int canvas_width;
static unsigned int canvas_height;
static GLuint palette_texture;
static GLuint graphics_texture;
static GLuint bg_program;
static GLuint bg_vao;
static GLuint bg_flat_program;
static GLuint bg_flat_vao;
static GLint bg_palette_uniform;
static GLint bg_selected_palette_uniform;
static GLuint bg_gradient_program;
static GLuint bg_gradient_vao;
static GLuint bg_gradient_vbo;
static GLuint sprite_program;
static GLuint sprite_vao;
static GLuint sprite_instances_vbo;
static uint8_t sprite_count = 0;
static sprite_internal_t sprites[ MAX_SPRITES ];
static sprite_t sprite_data[ MAX_SPRITES ];

static GLuint compile_shader( const shader_t * shaders, size_t count );
static void render();
static void update_screen();
static void update_sprite_graphics();
static void update_viewport();

void engine_add_sprite( float x, float y, float w, float h, float srcx, float srcy )
{
	if ( sprite_count >= MAX_SPRITES )
	{
		fprintf( stderr, "Maximum number of sprites reached.\n" );
		return;
	}
	sprite_data[ sprite_count ].x = x;
	sprite_data[ sprite_count ].y = y;
	sprite_data[ sprite_count ].w = w;
	sprite_data[ sprite_count ].h = h;
	sprite_data[ sprite_count ].rotx = 0.0f;
	sprite_data[ sprite_count ].roty = 0.0f;
	sprite_data[ sprite_count ].rotz = 0.0f;
	sprites[ sprite_count ].srcx = srcx / ( float )( TEXTURE_WIDTH );
	sprites[ sprite_count ].srcy = srcy / ( float )( TEXTURE_HEIGHT );
	sprites[ sprite_count ].srcw = w / ( float )( TEXTURE_WIDTH );
	sprites[ sprite_count ].srch = h / ( float )( TEXTURE_HEIGHT );
	sprite_count++;
};

void engine_close()
{
	SDL_DestroyWindow( window );
	SDL_Quit();
}

int engine_init( unsigned int canvas_width_, unsigned int canvas_height_ )
{
	// Init SDL
	SDL_Init( SDL_INIT_VIDEO );
	if ( SDL_Init( SDL_INIT_VIDEO ) < 0 )
	{
		fprintf( stderr, "Could not initialize SDL: %s\n", SDL_GetError() );
		return 0;
	}

	// Set up window.
	canvas_width = canvas_width_;
	canvas_height = canvas_height_;
	window = SDL_CreateWindow
	(
		"Test Window",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		canvas_width * magnification,
		canvas_height * magnification,
		SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
	);
	if ( ! window )
	{
		fprintf( stderr, "Could not create window: %s\n", SDL_GetError() );
		SDL_Quit();
		return 0;
	}

	// Set up OpenGL.
	SDL_GL_SetAttribute( SDL_GL_CONTEXT_MAJOR_VERSION, 3 );
	SDL_GL_SetAttribute( SDL_GL_CONTEXT_MINOR_VERSION, 3 );
	SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE );
	SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
	SDL_GLContext context = SDL_GL_CreateContext( window );
	glewInit();

	// Enable blending.
	glEnable( GL_BLEND );
	glBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );

	// Set up viewport.
	screen_width = canvas_width * magnification;
	screen_height = canvas_height * magnification;
	update_viewport();

	// Set up palette texture.
	glGenTextures( 1, &palette_texture );
	glBindTexture( GL_TEXTURE_2D, palette_texture );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );

	// Set up main graphics texture.
	glGenTextures( 1, &graphics_texture );
	glBindTexture( GL_TEXTURE_2D, graphics_texture );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );

	// Set up bg shader program.
	const char * bg_vertex_shader_src =
		"#version 330 core\n"
		"layout(location = 0) in vec2 i_position;\n"
		"void main()\n"
		"{\n"
		"   gl_Position = vec4(i_position, 0.0, 1.0);\n"
		"}\n";
	const char * bg_fragment_shader_src =
		"#version 330 core\n"
		"out vec4 o_color;\n"
		"uniform sampler2D u_palette;\n"
		"uniform float u_selected_palette;\n"
		"void main()\n"
		"{\n"
		"   o_color = texture( u_palette, vec2( 0.0, u_selected_palette ) );\n"
		"}\n";
	shader_t shaders[] =
	{
		{ bg_vertex_shader_src, SHADER_TYPE_VERTEX },
		{ bg_fragment_shader_src, SHADER_TYPE_FRAGMENT }
	};
	bg_flat_program = compile_shader( shaders, 2 );
	if ( ! bg_flat_program )
	{
		fprintf( stderr, "Failed to compile bg shader program\n" );
		return 0;
	}
	glUseProgram( bg_flat_program );
	bg_palette_uniform = glGetUniformLocation( bg_flat_program, "u_palette" );
	glUniform1i( bg_palette_uniform, 0 );
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, palette_texture );
	bg_selected_palette_uniform = glGetUniformLocation( bg_flat_program, "u_selected_palette" );
	glUniform1f( bg_selected_palette_uniform, 0.0 );

	// Set up bg geometry.
	float vertices[] = {
		-1.0f, -1.0f,
		1.0f, -1.0f,
		1.0f, 1.0f,
		-1.0f, 1.0f
	};
	unsigned int indices[] = {
		0, 1, 2,
		2, 3, 0
	};
	glGenVertexArrays( 1, &bg_flat_vao );
	glBindVertexArray( bg_flat_vao );
	GLuint vbo, ebo;
	glGenBuffers( 1, &vbo );
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 0, 0 );
	glEnableVertexAttribArray( 0 );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	// Set up bg gradient shader program.
	const char * bg_gradient_vertex_shader =
		"#version 330 core\n"
		"layout (location = 0) in vec2 i_position;\n"
		"layout (location = 1) in vec3 i_color;\n"
		"out vec3 o_color;\n"
		"void main()\n"
		"{\n"
		"   gl_Position = vec4(i_position, 0.0, 1.0);\n"
		"   o_color = i_color;\n"
		"}\n";
	const char * bg_gradient_fragment_shader =
		"#version 330 core\n"
		"in vec3 o_color;\n"
		"out vec4 f_color;\n"
		"void main()\n"
		"{\n"
		"   f_color = vec4( o_color, 1.0 );\n"
		"}\n";
	shader_t bg_gradient_shaders[] =
	{
		{ bg_gradient_vertex_shader, SHADER_TYPE_VERTEX },
		{ bg_gradient_fragment_shader, SHADER_TYPE_FRAGMENT }
	};
	bg_gradient_program = compile_shader( bg_gradient_shaders, 2 );
	if ( ! bg_gradient_program )
	{
		fprintf( stderr, "Failed to compile bg gradient shader program\n" );
		return 0;
	}

	// Set up bg gradient geometry.
	float bg_gradient_vertices[] = {
		-1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, -1.0f, 1.0f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
		-1.0f, 1.0f, 1.0f, 1.0f, 1.0f
	};
	glGenVertexArrays( 1, &bg_gradient_vao );
	glBindVertexArray( bg_gradient_vao );
	glGenBuffers( 1, &bg_gradient_vbo );
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ARRAY_BUFFER, bg_gradient_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( bg_gradient_vertices ), bg_gradient_vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, sizeof( float ) * 5, 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, sizeof( float ) * 5, ( void * )( sizeof( float ) * 2 ) );
	glEnableVertexAttribArray( 1 );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	// Default to flat bg
	bg_program = bg_flat_program;
	bg_vao = bg_flat_vao;

	// Set up sprite shader program.
	const char * sprite_vertex_shader = "#version 330\n"
		"\n"
		"layout(location = 0) in vec2 i_position;\n"
		"layout(location = 1) in vec2 i_texcoord;\n"
		"layout(location = 2) in vec3 i_modelx;\n"
		"layout(location = 3) in vec3 i_modely;\n"
		"layout(location = 4) in vec4 i_src;\n"
		"out vec2 o_texcoord;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	mat3 model = mat3(\n"
		"		i_modelx,\n"
		"		i_modely,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 texture_model = mat3\n"
		"	(\n"
		"		vec3( i_src.z, 0.0, i_src.x ),\n"
		"		vec3( 0.0, i_src.w, i_src.y ),\n"
		"		vec3( 0.0, 0.0, 1.0 )\n"
		"	);\n"
		"   gl_Position = vec4( vec3( i_position, 1.0 ) * model, 1.0);\n"
		"   o_texcoord = ( vec3( i_texcoord, 1.0 ) * texture_model ).xy;\n"
		"}\n";
	const char * sprite_fragment_shader = "#version 330\n"
		"\n"
		"in vec2 o_texcoord;\n"
		"\n"
		"out vec4 f_color;\n"
		"\n"
		"uniform sampler2D u_palette_texture;\n"
		"uniform sampler2D u_graphics_texture;\n"
		"\n"
		"void main()\n"
		"{\n"
		"   f_color = texture( u_palette_texture, vec2( texture( u_graphics_texture, o_texcoord ).r, 0.0 ) );\n"
		"}\n";
	shader_t sprite_shaders[] =
	{
		{ sprite_vertex_shader, SHADER_TYPE_VERTEX },
		{ sprite_fragment_shader, SHADER_TYPE_FRAGMENT }
	};
	sprite_program = compile_shader( sprite_shaders, 2 );
	if ( ! sprite_program )
	{
		fprintf( stderr, "Failed to compile sprite shader program\n" );
		return 0;
	}
	glUseProgram( sprite_program );
	glUniform1i( glGetUniformLocation( sprite_program, "u_palette_texture" ), 0 );
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, palette_texture );
	glUniform1i( glGetUniformLocation( sprite_program, "u_graphics_texture" ), 1 );
	glActiveTexture( GL_TEXTURE1 );
	glBindTexture( GL_TEXTURE_2D, graphics_texture );

	// Set up sprite geometry.
	float sprite_vertices[] = {
		-1.0f, -1.0f, 0.0f, 1.0f,
		1.0f, -1.0f, 1.0f, 1.0f,
		1.0f, 1.0f, 1.0f, 0.0f,
		-1.0f, 1.0f, 0.0f, 0.0f
	};
	GLint sprite_vbo, sprite_ebo;
	glGenVertexArrays( 1, &sprite_vao );
	glBindVertexArray( sprite_vao );
	glGenBuffers( 1, &sprite_vbo );
	glGenBuffers( 1, &sprite_ebo );
	glBindBuffer( GL_ARRAY_BUFFER, sprite_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( sprite_vertices ), sprite_vertices, GL_STATIC_DRAW );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, sprite_ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, sizeof( float ) * 4, 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, sizeof( float ) * 4, ( void * )( sizeof( float ) * 2 ) );
	glEnableVertexAttribArray( 1 );
	glGenBuffers( 1, &sprite_instances_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, sprite_instances_vbo );
	glVertexAttribPointer( 2, 3, GL_FLOAT, GL_FALSE, sizeof( sprite_internal_t ), 0 );
	glEnableVertexAttribArray( 2 );
	glVertexAttribDivisor( 2, 1 );
	glVertexAttribPointer( 3, 3, GL_FLOAT, GL_FALSE, sizeof( sprite_internal_t ), ( void * )( sizeof( float ) * 3 ) );
	glEnableVertexAttribArray( 3 );
	glVertexAttribDivisor( 3, 1 );
	glVertexAttribPointer( 4, 4, GL_FLOAT, GL_FALSE, sizeof( sprite_internal_t ), ( void * )( sizeof( float ) * 6 ) );
	glEnableVertexAttribArray( 4 );
	glVertexAttribDivisor( 4, 1 );
	glBufferData( GL_ARRAY_BUFFER, sizeof( sprite_internal_t ) * MAX_SPRITES, sprites, GL_DYNAMIC_DRAW );

	return 1;
}

void engine_set_graphics( uint8_t * pixels )
{
	glBindTexture( GL_TEXTURE_2D, graphics_texture );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_R8, TEXTURE_WIDTH, TEXTURE_HEIGHT, 0, GL_RED, GL_UNSIGNED_BYTE, pixels );
}

void engine_set_palette( highcolor_t * palettes )
{
	glBindTexture( GL_TEXTURE_2D, palette_texture );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB5_A1, 8, 256, 0, GL_RGBA, GL_UNSIGNED_SHORT_5_5_5_1, palettes );
};

void engine_set_selected_palette( uint8_t index )
{
	glUseProgram( bg_flat_program );
	glUniform1f( bg_selected_palette_uniform, ( float )( index ) / 255.0f );
};

void engine_set_bg_gradient( uint16_t c1, uint16_t c2, uint8_t dir )
{
	bg_program = bg_gradient_program;
	bg_vao = bg_gradient_vao;
	glUseProgram( bg_gradient_program );
	float r1 = ( ( c1 >> 11 ) & 0x1F ) / 31.0f;
	float g1 = ( ( c1 >> 5 ) & 0x3F ) / 63.0f;
	float b1 = ( ( c1 >> 0 ) & 0x1F ) / 31.0f;
	float r2 = ( ( c2 >> 11 ) & 0x1F ) / 31.0f;
	float g2 = ( ( c2 >> 5 ) & 0x3F ) / 63.0f;
	float b2 = ( ( c2 >> 0 ) & 0x1F ) / 31.0f;
	float bg_gradient_vertices[] = {
		-1.0f, -1.0f, r1, g1, b1,
		1.0f, -1.0f, r1, g1, b1,
		1.0f, 1.0f, r2, g2, b2,
		-1.0f, 1.0f, r2, g2, b2
	};
	if ( dir & DIR_UP )
	{
		bg_gradient_vertices[ 2 + 2 ] = r2;
		bg_gradient_vertices[ 2 + 3 ] = g2;
		bg_gradient_vertices[ 2 + 4 ] = b2;
		bg_gradient_vertices[ 7 + 2 ] = r2;
		bg_gradient_vertices[ 7 + 3 ] = g2;
		bg_gradient_vertices[ 7 + 4 ] = b2;
		bg_gradient_vertices[ 12 + 2 ] = r1;
		bg_gradient_vertices[ 12 + 3 ] = g1;
		bg_gradient_vertices[ 12 + 4 ] = b1;
		bg_gradient_vertices[ 17 + 2 ] = r1;
		bg_gradient_vertices[ 17 + 3 ] = g1;
		bg_gradient_vertices[ 17 + 4 ] = b1;
	}
	if ( dir & DIR_DOWN )
	{
		bg_gradient_vertices[ 2 + 2 ] = r1;
		bg_gradient_vertices[ 2 + 3 ] = g1;
		bg_gradient_vertices[ 2 + 4 ] = b1;
		bg_gradient_vertices[ 7 + 2 ] = r1;
		bg_gradient_vertices[ 7 + 3 ] = g1;
		bg_gradient_vertices[ 7 + 4 ] = b1;
		bg_gradient_vertices[ 12 + 2 ] = r2;
		bg_gradient_vertices[ 12 + 3 ] = g2;
		bg_gradient_vertices[ 12 + 4 ] = b2;
		bg_gradient_vertices[ 17 + 2 ] = r2;
		bg_gradient_vertices[ 17 + 3 ] = g2;
		bg_gradient_vertices[ 17 + 4 ] = b2;
	}
	if ( dir & DIR_LEFT )
	{
		bg_gradient_vertices[ 0 + 2 ] = r2;
		bg_gradient_vertices[ 0 + 3 ] = g2;
		bg_gradient_vertices[ 0 + 4 ] = b2;
		bg_gradient_vertices[ 5 + 2 ] = r1;
		bg_gradient_vertices[ 5 + 3 ] = g1;
		bg_gradient_vertices[ 5 + 4 ] = b1;
		bg_gradient_vertices[ 10 + 2 ] = r1;
		bg_gradient_vertices[ 10 + 3 ] = g1;
		bg_gradient_vertices[ 10 + 4 ] = b1;
		bg_gradient_vertices[ 15 + 2 ] = r2;
		bg_gradient_vertices[ 15 + 3 ] = g2;
		bg_gradient_vertices[ 15 + 4 ] = b2;
	}
	if ( dir & DIR_RIGHT )
	{
		bg_gradient_vertices[ 0 + 2 ] = r1;
		bg_gradient_vertices[ 0 + 3 ] = g1;
		bg_gradient_vertices[ 0 + 4 ] = b1;
		bg_gradient_vertices[ 5 + 2 ] = r2;
		bg_gradient_vertices[ 5 + 3 ] = g2;
		bg_gradient_vertices[ 5 + 4 ] = b2;
		bg_gradient_vertices[ 10 + 2 ] = r2;
		bg_gradient_vertices[ 10 + 3 ] = g2;
		bg_gradient_vertices[ 10 + 4 ] = b2;
		bg_gradient_vertices[ 15 + 2 ] = r1;
		bg_gradient_vertices[ 15 + 3 ] = g1;
		bg_gradient_vertices[ 15 + 4 ] = b1;
	}
	glBindVertexArray( bg_gradient_vao );
	glGenBuffers( 1, &bg_gradient_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, bg_gradient_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( bg_gradient_vertices ), bg_gradient_vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, sizeof( float ) * 5, 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 3, GL_FLOAT, GL_FALSE, sizeof( float ) * 5, ( void * )( sizeof( float ) * 2 ) );
	glEnableVertexAttribArray( 1 );
};

int engine_update( float dt )
{
	SDL_Event event;
	while ( SDL_PollEvent( &event ) )
	{
		switch ( event.type )
		{
			case ( SDL_QUIT ):
				return 0;
			break;
			case SDL_WINDOWEVENT:
				// On window resize.
				if ( event.window.event == SDL_WINDOWEVENT_RESIZED )
				{
					screen_width = event.window.data1;
					screen_height = event.window.data2;
					update_screen();
				}
			break;
		}
	}

	render();

	return 1;
}

static GLuint compile_shader( const shader_t * shaders, size_t count )
{
	GLuint program = glCreateProgram();
	GLuint * shader_ids = malloc( sizeof( GLuint ) * count );

	for ( size_t i = 0; i < count; i++ )
	{
		GLenum shader_type = shaders[i].type == SHADER_TYPE_FRAGMENT
			? GL_FRAGMENT_SHADER
			: GL_VERTEX_SHADER;
		GLuint shader = glCreateShader( shader_type );

		glShaderSource( shader, 1, &shaders[i].src, NULL );
		glCompileShader( shader );

		GLint success;
		glGetShaderiv( shader, GL_COMPILE_STATUS, &success );
		if ( ! success )
		{
			char info_log[512];
			glGetShaderInfoLog( shader, 512, NULL, info_log );
			fprintf( stderr, "Shader compilation failed: %s\n", info_log );
			glDeleteShader( shader );
			continue;
		}

		glAttachShader( program, shader );
		shader_ids[i] = shader;
	}

	glLinkProgram( program );

	GLint success;
	glGetProgramiv( program, GL_LINK_STATUS, &success );
	if ( ! success )
	{
		char info_log[512];
		glGetProgramInfoLog( program, 512, NULL, info_log );
		fprintf( stderr, "Program linking failed: %s\n", info_log );
		glDeleteProgram( program );
		program = 0;
	}

	for ( size_t i = 0; i < count; i++ )
	{
		glDetachShader( program, shader_ids[i] );
		glDeleteShader( shader_ids[i] );
	}
	free( shader_ids );

	return program;
}

static void render()
{
	update_sprite_graphics();

	// Clear the screen.
	glClearColor( 0.0f, 0.0f, 0.0f, 1.0f );
	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

	// Draw bg.
	glUseProgram( bg_program );
	glBindVertexArray( bg_vao );
	glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );

	// Draw sprites.
	glUseProgram( sprite_program );
	glBindVertexArray( sprite_vao );
	glDrawElementsInstanced( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, sprite_count );

	SDL_GL_SwapWindow( window );
}

static void update_sprite_graphics()
{
	for ( size_t i = 0; i < sprite_count; i++ )
	{
		matrix_identity( sprites[ i ].model );
		matrix_translate
		(
			sprites[ i ].model,
			-1.0f + ( ( sprite_data[ i ].x + sprite_data[ i ].w / 2.0f ) / ( float )( canvas_width ) ) * 2.0f,
			1.0f - ( ( sprite_data[ i ].y + sprite_data[ i ].h / 2.0f ) / ( float )( canvas_height ) ) * 2.0f
		);
		matrix_scale( sprites[ i ].model, sprite_data[ i ].w / ( float )( canvas_width ), sprite_data[ i ].h / ( float )( canvas_height ) );
		matrix_rotate_x( sprites[ i ].model, sprite_data[ i ].rotx );
		matrix_rotate_y( sprites[ i ].model, sprite_data[ i ].roty );
		matrix_rotate_z( sprites[ i ].model, sprite_data[ i ].rotz );
	}
	glBindBuffer( GL_ARRAY_BUFFER, sprite_instances_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( sprite_internal_t ) * MAX_SPRITES, sprites, GL_DYNAMIC_DRAW );
}

static void update_screen()
{
	const double screen_aspect_ratio = ( double )( canvas_width ) / ( double )( canvas_height );
	const double monitor_aspect_ratio = ( double )( screen_width ) / ( double )( screen_height );

	// Base magnification on max that fits in window.
	magnification = 
		( unsigned int )( floor(
			( monitor_aspect_ratio > screen_aspect_ratio )
				? ( double )( screen_height ) / ( double )( canvas_height )
				: ( double )( screen_width ) / ( double )( canvas_width )
		));

	// Clamp minimum magnification to 1.
	if ( magnification < 1 )
	{
		magnification = 1;
	}

	update_viewport();
}

static void update_viewport()
{
	float viewportw = canvas_width * magnification;
	float viewporth = canvas_height * magnification;
	float viewportx = floor( ( double )( screen_width - viewportw ) / 2.0 );
	float viewporty = floor( ( double )( screen_height - viewporth ) / 2.0 );
	glViewport( viewportx, viewporty, viewportw, viewporth );
}


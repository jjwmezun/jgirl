#include "engine.h"
#include <stdio.h>
#include <SDL2/SDL.h>

static float deltas[ 1000 ] = { 0 };

int main()
{
	if ( ! engine_init( 512, 288 ) )
	{
		fprintf( stderr, "Could not initialize engine.\n" );
		return 1;
	};

	highcolor_t palette[ PALETTE_COUNT * PALETTE_COLOR_COUNT ] = { 0x01 };

	palette[ 0 ] = 0b0000000000000000;
	palette[ 1 ] = 0b0000000000000001;
	palette[ 2 ] = 0b1111111111111111;
	palette[ 3 ] = 0b1111100000000001;
	palette[ 4 ] = 0b0000011111000001;
	palette[ 5 ] = 0b0000000000111111;

	/*
	for ( size_t y = 0; y < PALETTE_COUNT; y++ )
	{
		for ( size_t x = 0; x < PALETTE_COLOR_COUNT; x++ )
		{
			//printf( "%zu\n", y ^ ( ( y * 4 ) << 5 ) ) | 0b11111;
			palette[ y * PALETTE_COLOR_COUNT + x ] = 0x01;
			palette[ y * PALETTE_COLOR_COUNT + x ] ^= ( ( ( x * 4 ) << 1 ) );
			palette[ y * PALETTE_COLOR_COUNT + x ] ^= ( ( y << 6 ) );
		}
	}*/

	engine_set_palette( palette );
	engine_set_selected_palette( 0 );
	engine_set_bg_gradient( 0b0000011111111111, 0b1111100000111111, DIR_RIGHT );

	uint8_t pixels[ TEXTURE_WIDTH * TEXTURE_HEIGHT ];
	memset( pixels, 0x00, sizeof( pixels ) );
	uint8_t tile[] =
	{
		0x20, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
		0x20, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
		0x20, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x60,
		0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20,
		0x60, 0x60, 0x60, 0x60, 0x20, 0x60, 0x60, 0x60,
		0x60, 0x60, 0x60, 0x60, 0x20, 0x60, 0x60, 0x60,
		0x60, 0x60, 0x60, 0x60, 0x20, 0x60, 0x60, 0x60,
		0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20
	};
	for ( size_t y = 0; y < 8; ++y )
	{
		const size_t i = y * TEXTURE_WIDTH + 8;
		memcpy( &pixels[ i ], &tile[ y * 8 ], sizeof( uint8_t ) * 8 );
	}
	engine_set_graphics( pixels );

	for ( size_t y = 0; y < 8; y++ )
	{
		for ( size_t x = 0; x < 8; x++ )
		{
			engine_add_sprite( x * 8.0f + 16.0f, y * 8.0f + 16.0f, 8.0f, 8.0f, 8.0f, 0.0f );
		}
	}

	Uint32 prev_time = SDL_GetTicks();
	size_t frame = 0;
	float delta_time = 0.0f;
	while ( engine_update( delta_time ) )
	{
		// Update game state.
		Uint32 current_time = SDL_GetTicks();
		delta_time = ( current_time - prev_time ) / 1000.f;
		if ( frame < 1000 )
		{
			deltas[ frame++ ] = delta_time;
		}
		prev_time = current_time;
	};

	float maxdelta = 0.f;
	float avgdelta = 0.f;
	for ( size_t i = 0; i < frame; i++ )
	{
		if ( deltas[ i ] > maxdelta ) maxdelta = deltas[ i ];
		avgdelta += deltas[ i ];
	}
	avgdelta /= ( float )frame;
	printf( "Frames: %zu\nMax delta: %f\nAvg delta: %f\n", frame, maxdelta, avgdelta );

	engine_close();
	return 0;
}

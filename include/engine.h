#ifndef ENGINE_H
#define ENGINE_H

#include <inttypes.h>

#define PALETTE_COUNT 256
#define PALETTE_COLOR_COUNT 8

#define TEXTURE_WIDTH 1024
#define TEXTURE_HEIGHT 1024

#define DIR_UP    0x01
#define DIR_DOWN  0x02
#define DIR_LEFT  0x04
#define DIR_RIGHT 0x08

typedef uint16_t highcolor_t;

typedef struct sprite_t
{
	float x;
	float y;
	float w;
	float h;
	float rotx;
	float roty;
	float rotz;
}
sprite_t;

void engine_add_sprite( float x, float y, float w, float h, float srcx, float srcy );
void engine_close();
int engine_init( unsigned int canvas_width_, unsigned int canvas_height_ );
int engine_update( float dt );
void engine_set_bg_gradient( uint16_t c1, uint16_t c2, uint8_t dir );
void engine_set_graphics( uint8_t * pixels );
void engine_set_palette( highcolor_t * palettes );
void engine_set_selected_palette( uint8_t index );

#endif // ENGINE_H
#include <math.h>
#include "matrix.h"
#include <string.h>

static void matrix_multiply( float * a, float * b );

static float identity_matrix[ 6 ] =
{
	1.0f, 0.0f, 0.0f,
	0.0f, 1.0f, 0.0f
};

void matrix_identity( float * matrix )
{
	memcpy( matrix, identity_matrix, sizeof( float ) * 6 );
}

void matrix_rotate_x( float * matrix, float angle )
{
	float c = cosf( angle );
	float rotate_matrix[ 6 ] =
	{
		c, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f
	};
	matrix_multiply( matrix, rotate_matrix );
}

void matrix_rotate_y( float * matrix, float angle )
{
	float c = cosf( angle );
	float rotate_matrix[ 6 ] =
	{
		1.0f, 0.0f, 0.0f,
		0.0f, c, 0.0f
	};
	matrix_multiply( matrix, rotate_matrix );
}

void matrix_rotate_z( float * matrix, float angle )
{
	float c = cosf( angle );
	float s = sinf( angle );
	float rotate_matrix[ 6 ] =
	{
		c, -s, 0.0f,
		s, c, 0.0f
	};
	matrix_multiply( matrix, rotate_matrix );
}

void matrix_scale( float * matrix, float x, float y )
{
	float scale_matrix[ 6 ] =
	{
		x, 0.0f, 0.0f,
		0.0f, y, 0.0f
	};
	matrix_multiply( matrix, scale_matrix );
}

void matrix_translate( float * matrix, float x, float y )
{
	float translate_matrix[ 6 ] =
	{
		1.0f, 0.0f, x,
		0.0f, 1.0f, y
	};
	matrix_multiply( matrix, translate_matrix );
}

static void matrix_multiply( float * a, float * b )
{
	float result[ 6 ] =
	{
		a[ 0 ] * b[ 0 ] + a[ 1 ] * b[ 3 ],
		a[ 0 ] * b[ 1 ] + a[ 1 ] * b[ 4 ],
		a[ 0 ] * b[ 2 ] + a[ 1 ] * b[ 5 ] + a[ 2 ],

		a[ 3 ] * b[ 0 ] + a[ 4 ] * b[ 3 ],
		a[ 3 ] * b[ 1 ] + a[ 4 ] * b[ 4 ],
		a[ 3 ] * b[ 2 ] + a[ 4 ] * b[ 5 ] + a[ 5 ]
	};
	memcpy( a, result, sizeof( float ) * 6 );
}

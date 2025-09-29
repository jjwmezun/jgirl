#ifndef MATRIX_H
#define MATRIX_H

void matrix_identity( float * matrix );
void matrix_rotate_x( float * matrix, float angle );
void matrix_rotate_y( float * matrix, float angle );
void matrix_rotate_z( float * matrix, float angle );
void matrix_scale( float * matrix, float x, float y );
void matrix_translate( float * matrix, float x, float y );

#endif // MATRIX_H
//to extract header info of tga files used as textures in the code

#ifndef TGA_H
#define TGA_H

#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

	typedef struct {
		long           width;
		long           height;
		unsigned char *data;
		int            alpha;
	} tTGA;

	int    load_TGA(tTGA *tga, const char *filename);
	void   free_TGA(tTGA *tga);
	GLuint load_texture_TGA(const char *filename, long *width, long *height, GLint wrap_s, GLint wrap_t);


#ifdef __cplusplus
}
#endif

#endif

/* end tga.h */

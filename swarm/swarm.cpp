#define _CRT_SECURE_NO_DEPRECATE
#include <vector>
#include <GL/glut.h>
#include "math.h"
#include "tga.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tga.h"

#define then
#ifndef TRUE
#define TRUE  (1)
#define FALSE (0)
#endif

using namespace std;
const int numBoids = 100;
const unsigned int width = 512;
const unsigned int height = 512;
double timeStep = 1;
GLfloat ctrlpoints[numBoids][3];
float boidSize = 5.0;
float boidWidth = boidSize / sqrtf(3);
double zMove = 0.0, xMove = 0.0;
double camzz = 1024.0, camxx = 0.0;
double cohesionDist = 200, cohesionRatio = 0.001, alignmentDist = 70, alignmentRatio = 0.02, separationDist = 30 , separationRatio =-0.005;



static GLuint texName, texName1;



class dvec3{
public:
	double x, y, z;
	dvec3() { x = 0.0; y = 0.0; z = 0.0; }
	dvec3(double xx, double yy, double zz) { x = xx; y = yy; z = zz; }
	dvec3 negative() { return dvec3(-x, -y, -z); }
	dvec3 vectAdd(dvec3 v) { return dvec3(x + v.x, y + v.y, z + v.z); }
	dvec3 vectMult(double scalar) { return dvec3(x*scalar, y*scalar, z*scalar); }
	double length(){ return sqrt(x*x + y*y + z*z); }
};

class ivec3{
public:
	int x, y, z;
	ivec3() { x = 0; y = 0; z = 0; }
	ivec3(int xx, int yy, int zz) { x = xx; y = yy; z = zz; }
	ivec3 negative() { return ivec3(-x, -y, -z); }
	ivec3 vectAdd(ivec3 v) { return ivec3(x + v.x, y + v.y, z + v.z); }
	ivec3 vectAdd(dvec3 v) { return ivec3((int)(x + v.x), (int)(y + v.y), (int)(z + v.z)); }
	ivec3 vectMult(double scalar) { return ivec3((int)x*scalar, (int)y*scalar, (int)z*scalar); }
};





/*--------------------------------------------------------------------------+/
load_TGA
/+--------------------------------------------------------------------------*/
tTGA   tga, floor_data,sky_data;
int load_TGA(tTGA *tga, const char *filename) {

#define SIZEOF_TGA_HEADER 18

	unsigned char   buffer[256];

	int             size_of_image_id;
	int             is_colormap;
	int             targa_type;
	int             colormap_origin;
	unsigned int    colormap_length;
	int             colormap_entry_size;
	int             image_pixel_size;
	int             image_descriptor;
	int             is_inverted;

	int             image_width;
	int             image_height;

	unsigned char  *colormap;
	FILE           *f;
	unsigned char  *data;
	int             x, y, i, j;
	int             raster_width;

	if ((f = fopen(filename, "rb")) == NULL) return FALSE;

	/* header info */
	if (fread(buffer, 1, SIZEOF_TGA_HEADER, f) != SIZEOF_TGA_HEADER) return FALSE;

	size_of_image_id = buffer[0];
	is_colormap = buffer[1];
	targa_type = buffer[2];

	colormap_origin = buffer[3] + ((int)(buffer[4]) << 8);
	colormap_length = buffer[5] + ((int)(buffer[6]) << 8);
	colormap_entry_size = buffer[7];

	image_width = buffer[12] + ((unsigned)(buffer[13]) << 8);
	image_height = buffer[14] + ((unsigned)(buffer[15]) << 8);
	image_pixel_size = buffer[16];
	image_descriptor = buffer[17];

	printf(" pixel size: %d\n", image_pixel_size);
	printf(" color map: %d\n", is_colormap);
	printf(" wid gei: %d, %d\n", image_width, image_height);

	/* valid type? */
	if ((targa_type != 1) && (targa_type != 2)) return FALSE;

	/* colormap required but missing? */
	if ((targa_type == 1) && !is_colormap) return FALSE;

	/* cannot load direct-color images */
	if ((targa_type == 2) && is_colormap) return FALSE;

	/* image id */
	if (size_of_image_id)
	if ((int)fread(buffer, 1, size_of_image_id, f) != size_of_image_id)
		return FALSE;

	is_inverted = (image_descriptor & 0x10) != 0;

	/* cannot handle interlacing */
	if ((image_descriptor & 0xC0))
		return FALSE;

	/* assume that targa 32 contains alpha (image_descriptor bits 0..3) */

	/* load colormap, if any */
	if (is_colormap)
	{
		/* must be targa 24 or targa 32 */
		if ((colormap_entry_size != 24) && (colormap_entry_size != 32)) return FALSE;

		/* convert to number of bytes/color entry */
		colormap_entry_size >>= 3;

		colormap = (unsigned char*)malloc(colormap_length *colormap_entry_size);
		if (colormap == NULL) return FALSE;

		if (fread(colormap, colormap_entry_size, colormap_length, f) != colormap_length)
		{
		lerror:
			free(colormap);
			return FALSE;
		}

		/* initializations */
		image_pixel_size = (image_pixel_size + 7) >> 3;
		raster_width = image_width *colormap_entry_size;
	}
	else {
		/* must be targa 24 or targa 32 */
		if ((image_pixel_size != 24) && (image_pixel_size != 32)) return FALSE;
		image_pixel_size >>= 3;
		raster_width = image_width *image_pixel_size;
	}

	data = (unsigned char*)malloc(raster_width *image_height);
	if (data == NULL)
		goto lerror;

	/* load image data */
	for (y = (is_inverted ? (image_height - 1) : 0);
		(is_inverted ? (y >= 0) : (y < (int)image_height));
		(is_inverted ? (--y) : (++y)))
	for (x = 0; x < image_width; x++) {

		/* get the next pixel */
		if ((int)fread(buffer, 1, image_pixel_size, f) != image_pixel_size)
			goto lerror;

		/* store it */
		if (is_colormap)
		{
			/* colormapped */
			i = ((buffer[0] + ((unsigned)(buffer[1]) << 8)) - colormap_origin)
				*colormap_entry_size;
			j = (y *raster_width) + (x *colormap_entry_size);

			data[j] = colormap[i + 2];
			data[j + 1] = colormap[i + 1];
			data[j + 2] = colormap[i];

			if (colormap_entry_size > 3)
				data[j + 3] = colormap[i + 3];
		}
		else {
			/* non-colormapped */
			j = (y *raster_width) + (x *image_pixel_size);

			data[j] = buffer[2];
			data[j + 1] = buffer[1];
			data[j + 2] = buffer[0];

			if (image_pixel_size > 3)
				data[j + 3] = buffer[3];
		}
	}

	/* free the colormap if we had loaded it */
	if (is_colormap)
		free(colormap);

	/* store the result */
	tga->width = image_width;
	tga->height = image_height;
	tga->data = data;
	tga->alpha = (is_colormap ? (colormap_entry_size > 3) : (image_pixel_size > 3));

#undef SIZEOF_TGA_HEADER

	return TRUE;
}

/*--------------------------------------------------------------------------+/
free_TGA
/+--------------------------------------------------------------------------*/
void free_TGA(tTGA *tga) {

	if (tga->data)
		free(tga->data);

	tga->data = NULL;
	tga->height =
		tga->width = 0;
	tga->alpha = 0;
}

/*--------------------------------------------------------------------------+/
load_texture_TGA
/+--------------------------------------------------------------------------*/
GLuint load_texture_TGA(const char *filename, long *width, long *height, GLint wrap_s, GLint wrap_t) {

	GLuint result;


	//  glEnable( GL_TEXTURE_2D );

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glGenTextures(1, &result);

	if (!load_TGA(&tga, filename))
	{
		glDeleteTextures(1, &result);
		return 0;
	}


	/*glBindTexture(GL_TEXTURE_2D, result);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap_s);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap_t);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	glTexImage2D(
	GL_TEXTURE_2D,
	0,
	(tga.alpha) ? (GL_RGBA) : (GL_RGB),
	tga.width,
	tga.height,
	0,
	(tga.alpha) ? (GL_RGBA) : (GL_RGB),
	GL_UNSIGNED_BYTE,
	tga.data
	);*/

	if (width)
		*width = tga.width;
	if (height)
		*height = tga.height;

	//free_TGA(&tga);

	return result;
}

/* end tga.c */



class Boid {
public:
	dvec3 vel;
	dvec3 pos;
	dvec3 col;
	dvec3 center;
	float psi;
	int count;


	Boid() {
		pos = dvec3(rand() % 512, rand() % 512, rand() % 512);
		vel = dvec3(rand() % 4 - 2, rand() % 4 - 2, rand() % 4 - 2);
		col = dvec3((rand() % 100) / 100.0, (rand() % 100) / 100.0, (rand() % 100) / 100.0);
		 
	}

	vector<Boid*> getNeighbours(vector <Boid*> boidArray, dvec3 position, int radius) {
		vector<Boid*> neighbours;
		for (int i = 0; i < numBoids; i++) {
			Boid* other = boidArray[i];
			dvec3 posOther = other->pos;
			double distanceBetween = (posOther.vectAdd(position.negative())).length();
			if (distanceBetween < radius) {
				neighbours.push_back(other);
			}
		}
		return neighbours;
	}

	void updateForces(vector <Boid*> boidArray) {
		dvec3 force = dvec3(0, 0, 0);
		dvec3 distanceFromCenter;
		vector<Boid*> neighbours;
		//++++ COHESION +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		center = dvec3();
		neighbours = getNeighbours(boidArray, pos, cohesionDist);
		for (int j = 0; j< neighbours.size(); j++) {
			center = center.vectAdd(neighbours[j]->pos);
		}
		center = center.vectMult(1 / (double)neighbours.size());
		distanceFromCenter = center.vectAdd(pos.negative());
		force = force.vectAdd(distanceFromCenter.vectMult(cohesionRatio));

		//++++ SEPARATION +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		center = dvec3();
		neighbours = getNeighbours(boidArray, pos, separationDist);
		for (int j = 0; j< neighbours.size(); j++) {
			center = center.vectAdd(neighbours[j]->pos);
		}
		center = center.vectMult(1 / (double)neighbours.size());
		distanceFromCenter = center.vectAdd(pos.negative());
		force = force.vectAdd(distanceFromCenter.vectMult(separationRatio));

		//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		vel = vel.vectAdd(force.vectMult(timeStep));
	}

	void alignVel(vector<Boid*> boidArray) {
		dvec3 avgVel = dvec3(0, 0, 0);
		dvec3 velocityDifference;
		vector<Boid*> neighbours;
		//++++ ALIGNMENT ++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		avgVel = dvec3();
		neighbours = getNeighbours(boidArray, pos, alignmentDist);
		for (int j = 0; j< neighbours.size(); j++) {
			avgVel = avgVel.vectAdd(neighbours[j]->vel);
		}
		avgVel = avgVel.vectMult(1 / (double)neighbours.size());
		velocityDifference = avgVel.vectAdd(vel.negative());
		vel = vel.vectAdd(velocityDifference.vectMult(alignmentRatio));

		//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		updatePos();
	}

	void updatePos(void){ 
		pos = pos.vectAdd(vel.vectMult(timeStep)); 
	}
};
vector <Boid*> boids;

/*||||| insert comment here to describe next logical code block. if no description |||||*/
/*||||| - yet, then retain this comment as a separator to make code reading easier |||||*/

void update(void) {
	for (int i = 0; i<numBoids; i++) boids.at(i)->updateForces(boids);
	for (int i = 0; i<numBoids; i++) boids.at(i)->alignVel(boids);

	glutPostRedisplay();
}

void render(void) {
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();  // glFrustum(-1.0, 1.0, -1.0, 1.0, 0.01, 512.0);
	gluPerspective(45.0, 1.0, 0.0, 1.0);  				// parameters = (vertical FOV degrees, aspect ratio, near clipping, far clipping)
	camzz = camzz - zMove;
	camxx = camxx - xMove;
	gluLookAt(0, 0, camzz,    0, 0, 255.0,   0.0, 1.0, 0.0);  // parameters = (eye x-y-z,  center x-y-z,  up_direction x-y-z)

	glClear(GL_COLOR_BUFFER_BIT);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_TEXTURE_2D);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
	glBindTexture(GL_TEXTURE_2D, texName);


	glBegin(GL_QUADS);
	glTexCoord2f(0.0, 0.0); glVertex3f(-1000.0, -1000.0, 0.0);
	glTexCoord2f(0.0, 1.0); glVertex3f(-1000.0, -1000.0, 2000.0);
	glTexCoord2f(1.0, 1.0); glVertex3f(1000.0, -1000.0, 2000.0);
	glTexCoord2f(1.0, 0.0); glVertex3f(1000.0, -1000.0, 0.0);

	glEnd();
	glFlush();
	glDisable(GL_TEXTURE_2D);
	

	glEnable(GL_TEXTURE_2D);
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
	glBindTexture(GL_TEXTURE_2D, texName1);
	glBegin(GL_QUADS);
	glTexCoord2f(0.0, 0.0); glVertex3f(-1000.0, -1000.0, 0.0);
	glTexCoord2f(0.0, 1.0); glVertex3f(-1000.0, 1000.0, 0.0);
	glTexCoord2f(1.0, 1.0); glVertex3f(1000.0, 1000.0, 0.0);
	glTexCoord2f(1.0, 0.0); glVertex3f(1000.0, -1000.0, 0.0);

	glEnd();

	glBegin(GL_QUADS);
	glTexCoord2f(0.0, 0.0); glVertex3f(-1000.0, -1000.0, 0.0);
	glTexCoord2f(0.0, 1.0); glVertex3f(-1000.0, 1000.0, 0.0);
	glTexCoord2f(1.0, 1.0); glVertex3f(-1000.0, 1000.0, 1000.0);
	glTexCoord2f(1.0, 0.0); glVertex3f(-1000.0, -1000.0,1000.0);

	glEnd();

	glBegin(GL_QUADS);
	glTexCoord2f(0.0, 0.0); glVertex3f(1000.0, -1000.0, 0.0);
	glTexCoord2f(0.0, 1.0); glVertex3f(1000.0, 1000.0, 0.0);
	glTexCoord2f(1.0, 1.0); glVertex3f(1000.0, 1000.0, 1000.0);
	glTexCoord2f(1.0, 0.0); glVertex3f(1000.0, -1000.0, 1000.0);

	glEnd();
	glFlush();
	glDisable(GL_TEXTURE_2D);


	

	for (int i = 0; i<numBoids; i++) {
		ctrlpoints[i][0] = (((int)(boids.at(i)->pos.x)) % 512) - 256;  if(ctrlpoints[i][0] < -256.0) ctrlpoints[i][0]=ctrlpoints[i][0] +512.0;
		ctrlpoints[i][1] = (((int)(boids.at(i)->pos.y)) % 512) - 256;  if(ctrlpoints[i][1] < -256.0) ctrlpoints[i][1]=ctrlpoints[i][1] +512.0;
		ctrlpoints[i][2] = ((int)(boids.at(i)->pos.z)) % 512;          if(ctrlpoints[i][2] < 0)      ctrlpoints[i][2]=ctrlpoints[i][2] +512.0;

		glColor3f(boids.at(i)->col.x, boids.at(i)->col.y, boids.at(i)->col.z);
		dvec3 direction = boids.at(i)->vel.vectMult(1 / boids.at(i)->vel.length());
		GLfloat theta = acos(direction.z);
		GLfloat phi = atan(direction.y / direction.x);
		//glPushMatrix();
		//glRotatef(theta, 1, 0, 0);	glRotatef(phi, 0, 1, 0);
		//glBegin(GL_TRIANGLES);
		//glVertex3f(ctrlpoints[i][0] , ctrlpoints[i][1] +2 *boidWidth, ctrlpoints[i][2]);
		//glVertex3f(ctrlpoints[i][0] - boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		//glVertex3f(ctrlpoints[i][0] + boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		//glEnd();
		////glRotatef(theta, 0, 0, 1);	glRotatef(phi, 1, 0, 0);
		//glBegin(GL_TRIANGLES);
		//glVertex3f(ctrlpoints[i][0], ctrlpoints[i][1] + 2 * boidWidth, ctrlpoints[i][2]);
		//glVertex3f(ctrlpoints[i][0] - boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		//glVertex3f(ctrlpoints[i][0], ctrlpoints[i][1], ctrlpoints[i][2]+8*boidSize);
		//glEnd();
		////glRotatef(theta, 0, 0, 1);	glRotatef(phi, 1, 0, 0);
		//glBegin(GL_TRIANGLES);
		//glVertex3f(ctrlpoints[i][0], ctrlpoints[i][1] + 2 * boidWidth, ctrlpoints[i][2]);
		//glVertex3f(ctrlpoints[i][0], ctrlpoints[i][1], ctrlpoints[i][2] + 8 * boidSize);
		//glVertex3f(ctrlpoints[i][0] + boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		//glEnd();
		////glRotatef(theta, 0, 0, 1);	glRotatef(phi, 1, 0, 0);
		//glBegin(GL_TRIANGLES);
		//glVertex3f(ctrlpoints[i][0], ctrlpoints[i][1], ctrlpoints[i][2] + 8 * boidSize);
		//glVertex3f(ctrlpoints[i][0] - boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		//glVertex3f(ctrlpoints[i][0] + boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		//glEnd();
		////glRotatef(theta, 0, 0, 1);	glRotatef(phi, 1, 0, 0);
		//
		//glPopMatrix();

		glBegin(GL_TRIANGLES);
		glVertex3f(ctrlpoints[i][0] - boidWidth, ctrlpoints[i][1] + 2 * boidWidth, ctrlpoints[i][2]);
		glVertex3f(ctrlpoints[i][0] - boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		glVertex3f(ctrlpoints[i][0] + boidSize, ctrlpoints[i][1] - boidWidth, ctrlpoints[i][2]);
		glEnd();


		//glLineWidth(1.0);
		//if(1) {		// display bounding box
		//	glColor3f(1.0, 0.0, 0.0);
		//	glBegin(GL_LINES); glVertex3f(-256, 256, 0);    glVertex3f(256, 256, 0);  glEnd();
		//	glBegin(GL_LINES); glVertex3f(-256, -256, 0);      glVertex3f(256, -256, 0);    glEnd();
		//	glBegin(GL_LINES); glVertex3f(-256, 256, 0);    glVertex3f(-256, -256, 0);      glEnd();
		//	glBegin(GL_LINES); glVertex3f(256, 256, 0);  glVertex3f(256, -256, 0);    glEnd();
		//	glColor3f(0.0, 1.0, 0.0);
		//	glBegin(GL_LINES); glVertex3f(-256, 256, 0);    glVertex3f(-256, 256, 512);  glEnd();
		//	glBegin(GL_LINES); glVertex3f(-256, -256, 0);      glVertex3f(-256, -256, 512);    glEnd();
		//	glBegin(GL_LINES); glVertex3f(256, -256, 0);    glVertex3f(256, -256, 512);  glEnd();
		//	glBegin(GL_LINES); glVertex3f(256, 256, 0);  glVertex3f(256, 256, 512);glEnd();
		//	glColor3f(0.0, 0.0, 1.0);
		//	glBegin(GL_LINES); glVertex3f(-256, 256, 512);  glVertex3f(256, 256, 512);glEnd();
		//	glBegin(GL_LINES); glVertex3f(-256, -256, 512);    glVertex3f(256, -256, 512);  glEnd();
		//	glBegin(GL_LINES); glVertex3f(-256, 256, 512);  glVertex3f(-256, -256, 512);    glEnd();
		//	glBegin(GL_LINES); glVertex3f(256, 256, 512);glVertex3f(256, -256, 512);  glEnd();
		//}
		//else {		// display co-ordinate axes
		//	glColor3f(1.0, 0.0, 0.0); glBegin(GL_LINES); glVertex3f(256, 0, 0); glVertex3f(-256, 0, 0); glEnd();
		//	glColor3f(0.0, 1.0, 0.0); glBegin(GL_LINES); glVertex3f(0, 256, 0); glVertex3f(0, -256, 0); glEnd();
		//	glColor3f(0.0, 0.0, 1.0); glBegin(GL_LINES); glVertex3f(0, 0, 512); glVertex3f(0, 0, 0); glEnd();
		//}
	}
	glFlush();
	free_TGA(&tga);
	//glDisable(GL_TEXTURE_2D);
}

/*||||| insert comment here to describe next logical code block. if no description |||||*/
/*||||| - yet, then retain this comment as a separator to make code reading easier |||||*/

double xDeltaAngle = 0.0;
double yDeltaAngle = 0.0;
int isDragging = 0;
int xDragStart = 0;
int yDragStart = 0;
void mouseMove(int xx, int yy) {
    if (isDragging) {
        xDeltaAngle = (xx - xDragStart) * 0.5;
        yDeltaAngle = (yy - yDragStart) * 0.5;
    }
}
void mouseButton(int button, int state, int xx, int yy) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            isDragging = 1;
            xDragStart = xx;
            yDragStart = yy;
        }
        else  {
            glMatrixMode(GL_MODELVIEW);
            glTranslatef(0, 0, 255);
			glRotatef(xDeltaAngle, 0, 1, 0);
			glRotatef(yDeltaAngle, 1, 0, 0);
			glTranslatef(0, 0, -255);
            isDragging = 0;
        }
    }
    if (button == 3) { camzz = camzz - 15.0; }
    if (button == 4) { camzz = camzz + 15.0; }
}

void pressKey(int key, int xx, int yy) {
	printf("in press key");
    switch (key) {
        case GLUT_KEY_UP : 
            glMatrixMode(GL_MODELVIEW);
            glTranslatef(0, 0, 255);
			glRotatef(9, 1, 0, 0);
			glTranslatef(0, 0, -255);
        break;
        case GLUT_KEY_DOWN :
            glMatrixMode(GL_MODELVIEW);
            glTranslatef(0, 0, 255);
			glRotatef(-9, 1, 0, 0);
			glTranslatef(0, 0, -255);
        break;
        case GLUT_KEY_LEFT : 
            glMatrixMode(GL_MODELVIEW);
            glTranslatef(0, 0, 255);
			glRotatef(9, 0, 1, 0);
			glTranslatef(0, 0, -255);
        break;
        case GLUT_KEY_RIGHT : 
            glMatrixMode(GL_MODELVIEW);
            glTranslatef(0, 0, 255);
			glRotatef(-9, 0, 1, 0);
			glTranslatef(0, 0, -255);
        break;
		
    }
} 


void keyboard(unsigned char key, int x, int y)
{
	printf("in press key");
	switch (key) {
	case 'c':
		cohesionDist = cohesionDist + 5;
		cohesionRatio = cohesionRatio - 0.001;
		printf("%f%f", cohesionDist, cohesionRatio);
		break;

	case 'C':
		cohesionDist = cohesionDist - 5;
		cohesionRatio = cohesionRatio + 0.001;
		break;

	case 'a':
		cohesionDist = cohesionDist + 5;
		cohesionRatio = cohesionRatio + 0.001;
		printf("%f%f", cohesionDist, cohesionRatio);
		break;

	case 'A':
		cohesionDist = cohesionDist - 5;
		cohesionRatio = cohesionRatio - 0.001;
		break;

	case 's':
		cohesionDist = cohesionDist + 5;
		cohesionRatio = cohesionRatio + 0.001;
		printf("%f%f", cohesionDist, cohesionRatio);
		break;

	case 'S':
		cohesionDist = cohesionDist - 5;
		cohesionRatio = cohesionRatio - 0.001;
		break;
		glutPostRedisplay();

	}
}


void init(void)
{
	long * width = NULL, *height = NULL;
	texName = load_texture_TGA("image2.tga", width, height, GL_REPEAT, GL_REPEAT);
	floor_data = tga;
	//free_TGA(&tga);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	//texName = LoadTexture("image1.bmp");
	glGenTextures(1, &texName);


	glBindTexture(GL_TEXTURE_2D, texName);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		(floor_data.alpha) ? (GL_RGBA) : (GL_RGB),
		floor_data.width,
		floor_data.height,
		0,
		(floor_data.alpha) ? (GL_RGBA) : (GL_RGB),
		GL_UNSIGNED_BYTE,
		floor_data.data
		);


	//for sky

	texName1 = load_texture_TGA("sky.tga", width, height, GL_REPEAT, GL_REPEAT);
	sky_data = tga;
	//free_TGA(&tga);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	//texName = LoadTexture("image1.bmp");
	glGenTextures(1, &texName1);


	glBindTexture(GL_TEXTURE_2D, texName1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		(sky_data.alpha) ? (GL_RGBA) : (GL_RGB),
		sky_data.width,
		sky_data.height,
		0,
		(sky_data.alpha) ? (GL_RGBA) : (GL_RGB),
		GL_UNSIGNED_BYTE,
		sky_data.data
		);

}

/*||||| insert comment here to describe next logical code block. if no description |||||*/
/*||||| - yet, then retain this comment as a separator to make code reading easier |||||*/

int main(int argc, char *argv[]) {
	srand (time(NULL));
	for (int i = 0; i<numBoids; i++) boids.push_back(new Boid());
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
	glutInitWindowPosition(100, 100);
	glutInitWindowSize(width, height);
	glutCreateWindow("swarm");
	init();
	glClearColor(0.0, 0.0, 0.0, 0.0);
	glShadeModel(GL_FLAT);
	glutDisplayFunc(render);
	glutIdleFunc(update);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMove);
    glutSpecialFunc(pressKey);
	glutKeyboardFunc(keyboard);
	glutMainLoop();
	return 0;
}

/*||||| insert comment here to describe next logical code block. if no description |||||*/
/*||||| - yet, then retain this comment as a separator to make code reading easier |||||*/
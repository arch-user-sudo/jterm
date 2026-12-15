/*
 * fcft.c - Amalgamation of fcft 3.3.3 (https://codeberg.org/dnkl/fcft)
 *
 * Vendored into jterm so that jterm no longer depends on a system
 * libfcft. This single file contains the whole fcft library:
 *
 *   - log.h                               (logging macros)
 *   - 3rd-party/nanosvg/src/nanosvg.h     (SVG parser, implementation)
 *   - 3rd-party/nanosvg/src/nanosvgrast.h (SVG rasterizer, implementation)
 *   - svg-backend-nanosvg.c               (FreeType OTSVG backend)
 *   - fcft/stride.h
 *   - generated emoji-data.h              (from unicode/emoji-data.txt)
 *   - generated unicode-compose-table.h   (from unicode/UnicodeData.txt)
 *   - fcft.c                              (the library itself)
 *   - log.c                               (logging implementation, last:
 *                                         its <syslog.h> LOG_* priority
 *                                         macros must not clobber the
 *                                         LOG_*() macros used above)
 *
 * The public API declarations are in fcft.h (upstream fcft/fcft.h).
 * Build configuration matches the Arch Linux fcft package
 * (grapheme-shaping=enabled, run-shaping=enabled,
 * svg-backend=nanosvg): FCFT_HAVE_HARFBUZZ, FCFT_HAVE_UTF8PROC and
 * FCFT_ENABLE_SVG_NANOSVG are defined below. Dependencies are
 * fontconfig, freetype2, harfbuzz, libutf8proc and pixman-1
 * (see Makefile).
 *
 * [amalgamation] Local `#include`s of the inlined files above have
 * been removed; everything else is verbatim upstream code, in
 * dependency order. Exceptions, each marked at its section: the
 * `#include "nanosvg.h"` inside nanosvgrast.h (already included),
 * and `#pragma once` lines.
 *
 * The generated tables were produced by upstream's
 * generate-emoji-data.py and generate-unicode-precompose.sh from
 * Unicode data files (Unicode License Agreement; see upstream
 * unicode/license.txt). nanosvg is by Mikko Mononen, zlib-style
 * license in its own banner below.
 *
 * MIT License
 *
 * Copyright (c) 2019 Daniel Eklöf
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/* ---- build configuration (upstream meson options) ---- */
#define FCFT_HAVE_HARFBUZZ 1
#define FCFT_HAVE_UTF8PROC 1
#define FCFT_ENABLE_SVG_NANOSVG 1

/* Upstream defines FCFT_EXPORT via the compiler command line
 * (-DFCFT_EXPORT=__attribute__((visibility("default")))); with no
 * shared library being built here, an empty definition is enough. */
#ifndef FCFT_EXPORT
#define FCFT_EXPORT
#endif

#include "fcft.h"

/* tllist is header-only and vendored in tllist.c (see there). */
#include "tllist.c"

/* ---- inlined: log.h ---- */



void fcft_log_msg(enum fcft_log_class log_class, const char *module,
                  const char *file, int lineno,
                  const char *fmt, ...) __attribute__((format (printf, 5, 6)));

void fcft_log_errno(enum fcft_log_class log_class, const char *module,
                    const char *file, int lineno,
                    const char *fmt, ...) __attribute__((format (printf, 5, 6)));

void fcft_log_errno_provided(
    enum fcft_log_class log_class, const char *module,
    const char *file, int lineno, int _errno,
    const char *fmt, ...) __attribute__((format (printf, 6, 7)));

#define LOG_ERR(...)  \
    fcft_log_msg(FCFT_LOG_CLASS_ERROR, LOG_MODULE, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERRNO(...) \
    fcft_log_errno(FCFT_LOG_CLASS_ERROR, LOG_MODULE, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_ERRNO_P(_errno, ...)                                        \
    fcft_log_errno_provided(FCFT_LOG_CLASS_ERROR, LOG_MODULE, __FILE__, __LINE__, \
                            _errno, __VA_ARGS__)
#define LOG_WARN(...)  \
    fcft_log_msg(FCFT_LOG_CLASS_WARNING, LOG_MODULE, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_INFO(...)  \
    fcft_log_msg(FCFT_LOG_CLASS_INFO, LOG_MODULE, __FILE__, __LINE__, __VA_ARGS__)

#if defined(LOG_ENABLE_DBG) && LOG_ENABLE_DBG
 #define LOG_DBG(...)  \
    fcft_log_msg(FCFT_LOG_CLASS_DEBUG, LOG_MODULE, __FILE__, __LINE__, __VA_ARGS__)
#else
 #define LOG_DBG(...)
#endif

/* ---- inlined: 3rd-party/nanosvg/src/nanosvg.h ----
 * [amalgamation] Preamble from upstream nanosvg.c, then the header
 * verbatim with NANOSVG_IMPLEMENTATION defined. */

#include <stdio.h>
#include <string.h>
#include <math.h>
#define NANOSVG_ALL_COLOR_KEYWORDS
#define NANOSVG_IMPLEMENTATION

/*
 * Copyright (c) 2013-14 Mikko Mononen memon@inside.org
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 * claim that you wrote the original software. If you use this software
 * in a product, an acknowledgment in the product documentation would be
 * appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 * misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 * The SVG parser is based on Anti-Grain Geometry 2.4 SVG example
 * Copyright (C) 2002-2004 Maxim Shemanarev (McSeem) (http://www.antigrain.com/)
 *
 * Arc calculation code based on canvg (https://code.google.com/p/canvg/)
 *
 * Bounding box calculation based on http://blog.hackers-cafe.net/2009/06/how-to-calculate-bezier-curves-bounding.html
 *
 */

#ifndef NANOSVG_H
#define NANOSVG_H

#ifndef NANOSVG_CPLUSPLUS
#ifdef __cplusplus
extern "C" {
#endif
#endif

// NanoSVG is a simple stupid single-header-file SVG parse. The output of the parser is a list of cubic bezier shapes.
//
// The library suits well for anything from rendering scalable icons in your editor application to prototyping a game.
//
// NanoSVG supports a wide range of SVG features, but something may be missing, feel free to create a pull request!
//
// The shapes in the SVG images are transformed by the viewBox and converted to specified units.
// That is, you should get the same looking data as your designed in your favorite app.
//
// NanoSVG can return the paths in few different units. For example if you want to render an image, you may choose
// to get the paths in pixels, or if you are feeding the data into a CNC-cutter, you may want to use millimeters.
//
// The units passed to NanoSVG should be one of: 'px', 'pt', 'pc' 'mm', 'cm', or 'in'.
// DPI (dots-per-inch) controls how the unit conversion is done.
//
// If you don't know or care about the units stuff, "px" and 96 should get you going.


/* Example Usage:
	// Load SVG
	NSVGimage* image;
	image = nsvgParseFromFile("test.svg", "px", 96);
	printf("size: %f x %f\n", image->width, image->height);
	// Use...
	for (NSVGshape *shape = image->shapes; shape != NULL; shape = shape->next) {
		for (NSVGpath *path = shape->paths; path != NULL; path = path->next) {
			for (int i = 0; i < path->npts-1; i += 3) {
				float* p = &path->pts[i*2];
				drawCubicBez(p[0],p[1], p[2],p[3], p[4],p[5], p[6],p[7]);
			}
		}
	}
	// Delete
	nsvgDelete(image);
*/

enum NSVGpaintType {
	NSVG_PAINT_UNDEF = -1,
	NSVG_PAINT_NONE = 0,
	NSVG_PAINT_COLOR = 1,
	NSVG_PAINT_LINEAR_GRADIENT = 2,
	NSVG_PAINT_RADIAL_GRADIENT = 3
};

enum NSVGspreadType {
	NSVG_SPREAD_PAD = 0,
	NSVG_SPREAD_REFLECT = 1,
	NSVG_SPREAD_REPEAT = 2
};

enum NSVGlineJoin {
	NSVG_JOIN_MITER = 0,
	NSVG_JOIN_ROUND = 1,
	NSVG_JOIN_BEVEL = 2
};

enum NSVGlineCap {
	NSVG_CAP_BUTT = 0,
	NSVG_CAP_ROUND = 1,
	NSVG_CAP_SQUARE = 2
};

enum NSVGfillRule {
	NSVG_FILLRULE_NONZERO = 0,
	NSVG_FILLRULE_EVENODD = 1
};

enum NSVGflags {
	NSVG_FLAGS_VISIBLE = 0x01
};

typedef struct NSVGgradientStop {
	unsigned int color;
	float offset;
} NSVGgradientStop;

typedef struct NSVGgradient {
	float xform[6];
	char spread;
	float fx, fy;
	int nstops;
	NSVGgradientStop stops[1];
} NSVGgradient;

typedef struct NSVGpaint {
	signed char type;
	union {
		unsigned int color;
		NSVGgradient* gradient;
	};
} NSVGpaint;

typedef struct NSVGpath
{
	float* pts;					// Cubic bezier points: x0,y0, [cpx1,cpx1,cpx2,cpy2,x1,y1], ...
	int npts;					// Total number of bezier points.
	char closed;				// Flag indicating if shapes should be treated as closed.
	float bounds[4];			// Tight bounding box of the shape [minx,miny,maxx,maxy].
	struct NSVGpath* next;		// Pointer to next path, or NULL if last element.
} NSVGpath;

typedef struct NSVGshape
{
	char id[64];				// Optional 'id' attr of the shape or its group
	NSVGpaint fill;				// Fill paint
	NSVGpaint stroke;			// Stroke paint
	float opacity;				// Opacity of the shape.
	float strokeWidth;			// Stroke width (scaled).
	float strokeDashOffset;		// Stroke dash offset (scaled).
	float strokeDashArray[8];	// Stroke dash array (scaled).
	char strokeDashCount;		// Number of dash values in dash array.
	char strokeLineJoin;		// Stroke join type.
	char strokeLineCap;			// Stroke cap type.
	float miterLimit;			// Miter limit
	char fillRule;				// Fill rule, see NSVGfillRule.
	unsigned char flags;		// Logical or of NSVG_FLAGS_* flags
	float bounds[4];			// Tight bounding box of the shape [minx,miny,maxx,maxy].
	char fillGradient[64];		// Optional 'id' of fill gradient
	char strokeGradient[64];	// Optional 'id' of stroke gradient
	float xform[6];				// Root transformation for fill/stroke gradient
	NSVGpath* paths;			// Linked list of paths in the image.
	struct NSVGshape* next;		// Pointer to next shape, or NULL if last element.
} NSVGshape;

typedef struct NSVGimage
{
	float width;				// Width of the image.
	float height;				// Height of the image.
	NSVGshape* shapes;			// Linked list of shapes in the image.
} NSVGimage;

// Parses SVG file from a file, returns SVG image as paths.
NSVGimage* nsvgParseFromFile(const char* filename, const char* units, float dpi);

// Parses SVG file from a null terminated string, returns SVG image as paths.
// Important note: changes the string.
NSVGimage* nsvgParse(char* input, const char* units, float dpi);

// Duplicates a path.
NSVGpath* nsvgDuplicatePath(NSVGpath* p);

// Deletes an image.
void nsvgDelete(NSVGimage* image);

#ifndef NANOSVG_CPLUSPLUS
#ifdef __cplusplus
}
#endif
#endif

#ifdef NANOSVG_IMPLEMENTATION

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define NSVG_PI (3.14159265358979323846264338327f)
#define NSVG_KAPPA90 (0.5522847493f)	// Length proportional to radius of a cubic bezier handle for 90deg arcs.

#define NSVG_ALIGN_MIN 0
#define NSVG_ALIGN_MID 1
#define NSVG_ALIGN_MAX 2
#define NSVG_ALIGN_NONE 0
#define NSVG_ALIGN_MEET 1
#define NSVG_ALIGN_SLICE 2

#define NSVG_NOTUSED(v) do { (void)(1 ? (void)0 : ( (void)(v) ) ); } while(0)
#define NSVG_RGB(r, g, b) (((unsigned int)r) | ((unsigned int)g << 8) | ((unsigned int)b << 16))

#ifdef _MSC_VER
	#pragma warning (disable: 4996) // Switch off security warnings
	#pragma warning (disable: 4100) // Switch off unreferenced formal parameter warnings
	#ifdef __cplusplus
	#define NSVG_INLINE inline
	#else
	#define NSVG_INLINE
	#endif
#else
	#define NSVG_INLINE inline
#endif


static int nsvg__isspace(char c)
{
	return strchr(" \t\n\v\f\r", c) != 0;
}

static int nsvg__isdigit(char c)
{
	return c >= '0' && c <= '9';
}

static NSVG_INLINE float nsvg__minf(float a, float b) { return a < b ? a : b; }
static NSVG_INLINE float nsvg__maxf(float a, float b) { return a > b ? a : b; }


// Simple XML parser

#define NSVG_XML_TAG 1
#define NSVG_XML_CONTENT 2
#define NSVG_XML_MAX_ATTRIBS 256

static void nsvg__parseContent(char* s,
							   void (*contentCb)(void* ud, const char* s),
							   void* ud)
{
	// Trim start white spaces
	while (*s && nsvg__isspace(*s)) s++;
	if (!*s) return;

	if (contentCb)
		(*contentCb)(ud, s);
}

static void nsvg__parseElement(char* s,
							   void (*startelCb)(void* ud, const char* el, const char** attr),
							   void (*endelCb)(void* ud, const char* el),
							   void* ud)
{
	const char* attr[NSVG_XML_MAX_ATTRIBS];
	int nattr = 0;
	char* name;
	int start = 0;
	int end = 0;
	char quote;

	// Skip white space after the '<'
	while (*s && nsvg__isspace(*s)) s++;

	// Check if the tag is end tag
	if (*s == '/') {
		s++;
		end = 1;
	} else {
		start = 1;
	}

	// Skip comments, data and preprocessor stuff.
	if (!*s || *s == '?' || *s == '!')
		return;

	// Get tag name
	name = s;
	while (*s && !nsvg__isspace(*s)) s++;
	if (*s) { *s++ = '\0'; }

	// Get attribs
	while (!end && *s && nattr < NSVG_XML_MAX_ATTRIBS-3) {
		char* name = NULL;
		char* value = NULL;

		// Skip white space before the attrib name
		while (*s && nsvg__isspace(*s)) s++;
		if (!*s) break;
		if (*s == '/') {
			end = 1;
			break;
		}
		name = s;
		// Find end of the attrib name.
		while (*s && !nsvg__isspace(*s) && *s != '=') s++;
		if (*s) { *s++ = '\0'; }
		// Skip until the beginning of the value.
		while (*s && *s != '\"' && *s != '\'') s++;
		if (!*s) break;
		quote = *s;
		s++;
		// Store value and find the end of it.
		value = s;
		while (*s && *s != quote) s++;
		if (*s) { *s++ = '\0'; }

		// Store only well formed attributes
		if (name && value) {
			attr[nattr++] = name;
			attr[nattr++] = value;
		}
	}

	// List terminator
	attr[nattr++] = 0;
	attr[nattr++] = 0;

	// Call callbacks.
	if (start && startelCb)
		(*startelCb)(ud, name, attr);
	if (end && endelCb)
		(*endelCb)(ud, name);
}

int nsvg__parseXML(char* input,
				   void (*startelCb)(void* ud, const char* el, const char** attr),
				   void (*endelCb)(void* ud, const char* el),
				   void (*contentCb)(void* ud, const char* s),
				   void* ud)
{
	char* s = input;
	char* mark = s;
	int state = NSVG_XML_CONTENT;
	while (*s) {
		if (*s == '<' && state == NSVG_XML_CONTENT) {
			// Start of a tag
			*s++ = '\0';
			nsvg__parseContent(mark, contentCb, ud);
			mark = s;
			state = NSVG_XML_TAG;
		} else if (*s == '>' && state == NSVG_XML_TAG) {
			// Start of a content or new tag.
			*s++ = '\0';
			nsvg__parseElement(mark, startelCb, endelCb, ud);
			mark = s;
			state = NSVG_XML_CONTENT;
		} else {
			s++;
		}
	}

	return 1;
}


/* Simple SVG parser. */

#define NSVG_MAX_ATTR 128

enum NSVGgradientUnits {
	NSVG_USER_SPACE = 0,
	NSVG_OBJECT_SPACE = 1
};

#define NSVG_MAX_DASHES 8

enum NSVGunits {
	NSVG_UNITS_USER,
	NSVG_UNITS_PX,
	NSVG_UNITS_PT,
	NSVG_UNITS_PC,
	NSVG_UNITS_MM,
	NSVG_UNITS_CM,
	NSVG_UNITS_IN,
	NSVG_UNITS_PERCENT,
	NSVG_UNITS_EM,
	NSVG_UNITS_EX
};

typedef struct NSVGcoordinate {
	float value;
	int units;
} NSVGcoordinate;

typedef struct NSVGlinearData {
	NSVGcoordinate x1, y1, x2, y2;
} NSVGlinearData;

typedef struct NSVGradialData {
	NSVGcoordinate cx, cy, r, fx, fy;
} NSVGradialData;

typedef struct NSVGgradientData
{
	char id[64];
	char ref[64];
	signed char type;
	union {
		NSVGlinearData linear;
		NSVGradialData radial;
	};
	char spread;
	char units;
	float xform[6];
	int nstops;
	NSVGgradientStop* stops;
	struct NSVGgradientData* next;
} NSVGgradientData;

typedef struct NSVGattrib
{
	char id[64];
	float xform[6];
	unsigned int fillColor;
	unsigned int strokeColor;
	float opacity;
	float fillOpacity;
	float strokeOpacity;
	char fillGradient[64];
	char strokeGradient[64];
	float strokeWidth;
	float strokeDashOffset;
	float strokeDashArray[NSVG_MAX_DASHES];
	int strokeDashCount;
	char strokeLineJoin;
	char strokeLineCap;
	float miterLimit;
	char fillRule;
	float fontSize;
	unsigned int stopColor;
	float stopOpacity;
	float stopOffset;
	char hasFill;
	char hasStroke;
	char visible;
} NSVGattrib;

typedef struct NSVGparser
{
	NSVGattrib attr[NSVG_MAX_ATTR];
	int attrHead;
	float* pts;
	int npts;
	int cpts;
	NSVGpath* plist;
	NSVGimage* image;
	NSVGgradientData* gradients;
	NSVGshape* shapesTail;
	float viewMinx, viewMiny, viewWidth, viewHeight;
	int alignX, alignY, alignType;
	float dpi;
	char pathFlag;
	char defsFlag;
} NSVGparser;

static void nsvg__xformIdentity(float* t)
{
	t[0] = 1.0f; t[1] = 0.0f;
	t[2] = 0.0f; t[3] = 1.0f;
	t[4] = 0.0f; t[5] = 0.0f;
}

static void nsvg__xformSetTranslation(float* t, float tx, float ty)
{
	t[0] = 1.0f; t[1] = 0.0f;
	t[2] = 0.0f; t[3] = 1.0f;
	t[4] = tx; t[5] = ty;
}

static void nsvg__xformSetScale(float* t, float sx, float sy)
{
	t[0] = sx; t[1] = 0.0f;
	t[2] = 0.0f; t[3] = sy;
	t[4] = 0.0f; t[5] = 0.0f;
}

static void nsvg__xformSetSkewX(float* t, float a)
{
	t[0] = 1.0f; t[1] = 0.0f;
	t[2] = tanf(a); t[3] = 1.0f;
	t[4] = 0.0f; t[5] = 0.0f;
}

static void nsvg__xformSetSkewY(float* t, float a)
{
	t[0] = 1.0f; t[1] = tanf(a);
	t[2] = 0.0f; t[3] = 1.0f;
	t[4] = 0.0f; t[5] = 0.0f;
}

static void nsvg__xformSetRotation(float* t, float a)
{
	float cs = cosf(a), sn = sinf(a);
	t[0] = cs; t[1] = sn;
	t[2] = -sn; t[3] = cs;
	t[4] = 0.0f; t[5] = 0.0f;
}

static void nsvg__xformMultiply(float* t, float* s)
{
	float t0 = t[0] * s[0] + t[1] * s[2];
	float t2 = t[2] * s[0] + t[3] * s[2];
	float t4 = t[4] * s[0] + t[5] * s[2] + s[4];
	t[1] = t[0] * s[1] + t[1] * s[3];
	t[3] = t[2] * s[1] + t[3] * s[3];
	t[5] = t[4] * s[1] + t[5] * s[3] + s[5];
	t[0] = t0;
	t[2] = t2;
	t[4] = t4;
}

static void nsvg__xformInverse(float* inv, float* t)
{
	double invdet, det = (double)t[0] * t[3] - (double)t[2] * t[1];
	if (det > -1e-6 && det < 1e-6) {
		nsvg__xformIdentity(t);
		return;
	}
	invdet = 1.0 / det;
	inv[0] = (float)(t[3] * invdet);
	inv[2] = (float)(-t[2] * invdet);
	inv[4] = (float)(((double)t[2] * t[5] - (double)t[3] * t[4]) * invdet);
	inv[1] = (float)(-t[1] * invdet);
	inv[3] = (float)(t[0] * invdet);
	inv[5] = (float)(((double)t[1] * t[4] - (double)t[0] * t[5]) * invdet);
}

static void nsvg__xformPremultiply(float* t, float* s)
{
	float s2[6];
	memcpy(s2, s, sizeof(float)*6);
	nsvg__xformMultiply(s2, t);
	memcpy(t, s2, sizeof(float)*6);
}

static void nsvg__xformPoint(float* dx, float* dy, float x, float y, float* t)
{
	*dx = x*t[0] + y*t[2] + t[4];
	*dy = x*t[1] + y*t[3] + t[5];
}

static void nsvg__xformVec(float* dx, float* dy, float x, float y, float* t)
{
	*dx = x*t[0] + y*t[2];
	*dy = x*t[1] + y*t[3];
}

#define NSVG_EPSILON (1e-12)

static int nsvg__ptInBounds(float* pt, float* bounds)
{
	return pt[0] >= bounds[0] && pt[0] <= bounds[2] && pt[1] >= bounds[1] && pt[1] <= bounds[3];
}


static double nsvg__evalBezier(double t, double p0, double p1, double p2, double p3)
{
	double it = 1.0-t;
	return it*it*it*p0 + 3.0*it*it*t*p1 + 3.0*it*t*t*p2 + t*t*t*p3;
}

static void nsvg__curveBounds(float* bounds, float* curve)
{
	int i, j, count;
	double roots[2], a, b, c, b2ac, t, v;
	float* v0 = &curve[0];
	float* v1 = &curve[2];
	float* v2 = &curve[4];
	float* v3 = &curve[6];

	// Start the bounding box by end points
	bounds[0] = nsvg__minf(v0[0], v3[0]);
	bounds[1] = nsvg__minf(v0[1], v3[1]);
	bounds[2] = nsvg__maxf(v0[0], v3[0]);
	bounds[3] = nsvg__maxf(v0[1], v3[1]);

	// Bezier curve fits inside the convex hull of it's control points.
	// If control points are inside the bounds, we're done.
	if (nsvg__ptInBounds(v1, bounds) && nsvg__ptInBounds(v2, bounds))
		return;

	// Add bezier curve inflection points in X and Y.
	for (i = 0; i < 2; i++) {
		a = -3.0 * v0[i] + 9.0 * v1[i] - 9.0 * v2[i] + 3.0 * v3[i];
		b = 6.0 * v0[i] - 12.0 * v1[i] + 6.0 * v2[i];
		c = 3.0 * v1[i] - 3.0 * v0[i];
		count = 0;
		if (fabs(a) < NSVG_EPSILON) {
			if (fabs(b) > NSVG_EPSILON) {
				t = -c / b;
				if (t > NSVG_EPSILON && t < 1.0-NSVG_EPSILON)
					roots[count++] = t;
			}
		} else {
			b2ac = b*b - 4.0*c*a;
			if (b2ac > NSVG_EPSILON) {
				t = (-b + sqrt(b2ac)) / (2.0 * a);
				if (t > NSVG_EPSILON && t < 1.0-NSVG_EPSILON)
					roots[count++] = t;
				t = (-b - sqrt(b2ac)) / (2.0 * a);
				if (t > NSVG_EPSILON && t < 1.0-NSVG_EPSILON)
					roots[count++] = t;
			}
		}
		for (j = 0; j < count; j++) {
			v = nsvg__evalBezier(roots[j], v0[i], v1[i], v2[i], v3[i]);
			bounds[0+i] = nsvg__minf(bounds[0+i], (float)v);
			bounds[2+i] = nsvg__maxf(bounds[2+i], (float)v);
		}
	}
}

static NSVGparser* nsvg__createParser(void)
{
	NSVGparser* p;
	p = (NSVGparser*)malloc(sizeof(NSVGparser));
	if (p == NULL) goto error;
	memset(p, 0, sizeof(NSVGparser));

	p->image = (NSVGimage*)malloc(sizeof(NSVGimage));
	if (p->image == NULL) goto error;
	memset(p->image, 0, sizeof(NSVGimage));

	// Init style
	nsvg__xformIdentity(p->attr[0].xform);
	memset(p->attr[0].id, 0, sizeof p->attr[0].id);
	p->attr[0].fillColor = NSVG_RGB(0,0,0);
	p->attr[0].strokeColor = NSVG_RGB(0,0,0);
	p->attr[0].opacity = 1;
	p->attr[0].fillOpacity = 1;
	p->attr[0].strokeOpacity = 1;
	p->attr[0].stopOpacity = 1;
	p->attr[0].strokeWidth = 1;
	p->attr[0].strokeLineJoin = NSVG_JOIN_MITER;
	p->attr[0].strokeLineCap = NSVG_CAP_BUTT;
	p->attr[0].miterLimit = 4;
	p->attr[0].fillRule = NSVG_FILLRULE_NONZERO;
	p->attr[0].hasFill = 1;
	p->attr[0].visible = 1;

	return p;

error:
	if (p) {
		if (p->image) free(p->image);
		free(p);
	}
	return NULL;
}

static void nsvg__deletePaths(NSVGpath* path)
{
	while (path) {
		NSVGpath *next = path->next;
		if (path->pts != NULL)
			free(path->pts);
		free(path);
		path = next;
	}
}

static void nsvg__deletePaint(NSVGpaint* paint)
{
	if (paint->type == NSVG_PAINT_LINEAR_GRADIENT || paint->type == NSVG_PAINT_RADIAL_GRADIENT)
		free(paint->gradient);
}

static void nsvg__deleteGradientData(NSVGgradientData* grad)
{
	NSVGgradientData* next;
	while (grad != NULL) {
		next = grad->next;
		free(grad->stops);
		free(grad);
		grad = next;
	}
}

static void nsvg__deleteParser(NSVGparser* p)
{
	if (p != NULL) {
		nsvg__deletePaths(p->plist);
		nsvg__deleteGradientData(p->gradients);
		nsvgDelete(p->image);
		free(p->pts);
		free(p);
	}
}

static void nsvg__resetPath(NSVGparser* p)
{
	p->npts = 0;
}

static void nsvg__addPoint(NSVGparser* p, float x, float y)
{
	if (p->npts+1 > p->cpts) {
		p->cpts = p->cpts ? p->cpts*2 : 8;
		p->pts = (float*)realloc(p->pts, p->cpts*2*sizeof(float));
		if (!p->pts) return;
	}
	p->pts[p->npts*2+0] = x;
	p->pts[p->npts*2+1] = y;
	p->npts++;
}

static void nsvg__moveTo(NSVGparser* p, float x, float y)
{
	if (p->npts > 0) {
		p->pts[(p->npts-1)*2+0] = x;
		p->pts[(p->npts-1)*2+1] = y;
	} else {
		nsvg__addPoint(p, x, y);
	}
}

static void nsvg__lineTo(NSVGparser* p, float x, float y)
{
	float px,py, dx,dy;
	if (p->npts > 0) {
		px = p->pts[(p->npts-1)*2+0];
		py = p->pts[(p->npts-1)*2+1];
		dx = x - px;
		dy = y - py;
		nsvg__addPoint(p, px + dx/3.0f, py + dy/3.0f);
		nsvg__addPoint(p, x - dx/3.0f, y - dy/3.0f);
		nsvg__addPoint(p, x, y);
	}
}

static void nsvg__cubicBezTo(NSVGparser* p, float cpx1, float cpy1, float cpx2, float cpy2, float x, float y)
{
	if (p->npts > 0) {
		nsvg__addPoint(p, cpx1, cpy1);
		nsvg__addPoint(p, cpx2, cpy2);
		nsvg__addPoint(p, x, y);
	}
}

static NSVGattrib* nsvg__getAttr(NSVGparser* p)
{
	return &p->attr[p->attrHead];
}

static void nsvg__pushAttr(NSVGparser* p)
{
	if (p->attrHead < NSVG_MAX_ATTR-1) {
		p->attrHead++;
		memcpy(&p->attr[p->attrHead], &p->attr[p->attrHead-1], sizeof(NSVGattrib));
	}
}

static void nsvg__popAttr(NSVGparser* p)
{
	if (p->attrHead > 0)
		p->attrHead--;
}

static float nsvg__actualOrigX(NSVGparser* p)
{
	return p->viewMinx;
}

static float nsvg__actualOrigY(NSVGparser* p)
{
	return p->viewMiny;
}

static float nsvg__actualWidth(NSVGparser* p)
{
	return p->viewWidth;
}

static float nsvg__actualHeight(NSVGparser* p)
{
	return p->viewHeight;
}

static float nsvg__actualLength(NSVGparser* p)
{
	float w = nsvg__actualWidth(p), h = nsvg__actualHeight(p);
	return sqrtf(w*w + h*h) / sqrtf(2.0f);
}

static float nsvg__convertToPixels(NSVGparser* p, NSVGcoordinate c, float orig, float length)
{
	NSVGattrib* attr = nsvg__getAttr(p);
	switch (c.units) {
		case NSVG_UNITS_USER:		return c.value;
		case NSVG_UNITS_PX:			return c.value;
		case NSVG_UNITS_PT:			return c.value / 72.0f * p->dpi;
		case NSVG_UNITS_PC:			return c.value / 6.0f * p->dpi;
		case NSVG_UNITS_MM:			return c.value / 25.4f * p->dpi;
		case NSVG_UNITS_CM:			return c.value / 2.54f * p->dpi;
		case NSVG_UNITS_IN:			return c.value * p->dpi;
		case NSVG_UNITS_EM:			return c.value * attr->fontSize;
		case NSVG_UNITS_EX:			return c.value * attr->fontSize * 0.52f; // x-height of Helvetica.
		case NSVG_UNITS_PERCENT:	return orig + c.value / 100.0f * length;
		default:					return c.value;
	}
	return c.value;
}

static NSVGgradientData* nsvg__findGradientData(NSVGparser* p, const char* id)
{
	NSVGgradientData* grad = p->gradients;
	if (id == NULL || *id == '\0')
		return NULL;
	while (grad != NULL) {
		if (strcmp(grad->id, id) == 0)
			return grad;
		grad = grad->next;
	}
	return NULL;
}

static NSVGgradient* nsvg__createGradient(NSVGparser* p, const char* id, const float* localBounds, float *xform, signed char* paintType)
{
	NSVGgradientData* data = NULL;
	NSVGgradientData* ref = NULL;
	NSVGgradientStop* stops = NULL;
	NSVGgradient* grad;
	float ox, oy, sw, sh, sl;
	int nstops = 0;
	int refIter;

	data = nsvg__findGradientData(p, id);
	if (data == NULL) return NULL;

	// TODO: use ref to fill in all unset values too.
	ref = data;
	refIter = 0;
	while (ref != NULL) {
		NSVGgradientData* nextRef = NULL;
		if (stops == NULL && ref->stops != NULL) {
			stops = ref->stops;
			nstops = ref->nstops;
			break;
		}
		nextRef = nsvg__findGradientData(p, ref->ref);
		if (nextRef == ref) break; // prevent infite loops on malformed data
		ref = nextRef;
		refIter++;
		if (refIter > 32) break; // prevent infite loops on malformed data
	}
	if (stops == NULL) return NULL;

	grad = (NSVGgradient*)malloc(sizeof(NSVGgradient) + sizeof(NSVGgradientStop)*(nstops-1));
	if (grad == NULL) return NULL;

	// The shape width and height.
	if (data->units == NSVG_OBJECT_SPACE) {
		ox = localBounds[0];
		oy = localBounds[1];
		sw = localBounds[2] - localBounds[0];
		sh = localBounds[3] - localBounds[1];
	} else {
		ox = nsvg__actualOrigX(p);
		oy = nsvg__actualOrigY(p);
		sw = nsvg__actualWidth(p);
		sh = nsvg__actualHeight(p);
	}
	sl = sqrtf(sw*sw + sh*sh) / sqrtf(2.0f);

	if (data->type == NSVG_PAINT_LINEAR_GRADIENT) {
		float x1, y1, x2, y2, dx, dy;
		x1 = nsvg__convertToPixels(p, data->linear.x1, ox, sw);
		y1 = nsvg__convertToPixels(p, data->linear.y1, oy, sh);
		x2 = nsvg__convertToPixels(p, data->linear.x2, ox, sw);
		y2 = nsvg__convertToPixels(p, data->linear.y2, oy, sh);
		// Calculate transform aligned to the line
		dx = x2 - x1;
		dy = y2 - y1;
		grad->xform[0] = dy; grad->xform[1] = -dx;
		grad->xform[2] = dx; grad->xform[3] = dy;
		grad->xform[4] = x1; grad->xform[5] = y1;
	} else {
		float cx, cy, fx, fy, r;
		cx = nsvg__convertToPixels(p, data->radial.cx, ox, sw);
		cy = nsvg__convertToPixels(p, data->radial.cy, oy, sh);
		fx = nsvg__convertToPixels(p, data->radial.fx, ox, sw);
		fy = nsvg__convertToPixels(p, data->radial.fy, oy, sh);
		r = nsvg__convertToPixels(p, data->radial.r, 0, sl);
		// Calculate transform aligned to the circle
		grad->xform[0] = r; grad->xform[1] = 0;
		grad->xform[2] = 0; grad->xform[3] = r;
		grad->xform[4] = cx; grad->xform[5] = cy;
		grad->fx = fx / r;
		grad->fy = fy / r;
	}

	nsvg__xformMultiply(grad->xform, data->xform);
	nsvg__xformMultiply(grad->xform, xform);

	grad->spread = data->spread;
	memcpy(grad->stops, stops, nstops*sizeof(NSVGgradientStop));
	grad->nstops = nstops;

	*paintType = data->type;

	return grad;
}

static float nsvg__getAverageScale(float* t)
{
	float sx = sqrtf(t[0]*t[0] + t[2]*t[2]);
	float sy = sqrtf(t[1]*t[1] + t[3]*t[3]);
	return (sx + sy) * 0.5f;
}

static void nsvg__getLocalBounds(float* bounds, NSVGshape *shape, float* xform)
{
	NSVGpath* path;
	float curve[4*2], curveBounds[4];
	int i, first = 1;
	for (path = shape->paths; path != NULL; path = path->next) {
		nsvg__xformPoint(&curve[0], &curve[1], path->pts[0], path->pts[1], xform);
		for (i = 0; i < path->npts-1; i += 3) {
			nsvg__xformPoint(&curve[2], &curve[3], path->pts[(i+1)*2], path->pts[(i+1)*2+1], xform);
			nsvg__xformPoint(&curve[4], &curve[5], path->pts[(i+2)*2], path->pts[(i+2)*2+1], xform);
			nsvg__xformPoint(&curve[6], &curve[7], path->pts[(i+3)*2], path->pts[(i+3)*2+1], xform);
			nsvg__curveBounds(curveBounds, curve);
			if (first) {
				bounds[0] = curveBounds[0];
				bounds[1] = curveBounds[1];
				bounds[2] = curveBounds[2];
				bounds[3] = curveBounds[3];
				first = 0;
			} else {
				bounds[0] = nsvg__minf(bounds[0], curveBounds[0]);
				bounds[1] = nsvg__minf(bounds[1], curveBounds[1]);
				bounds[2] = nsvg__maxf(bounds[2], curveBounds[2]);
				bounds[3] = nsvg__maxf(bounds[3], curveBounds[3]);
			}
			curve[0] = curve[6];
			curve[1] = curve[7];
		}
	}
}

static void nsvg__addShape(NSVGparser* p)
{
	NSVGattrib* attr = nsvg__getAttr(p);
	float scale = 1.0f;
	NSVGshape* shape;
	NSVGpath* path;
	int i;

	if (p->plist == NULL)
		return;

	shape = (NSVGshape*)malloc(sizeof(NSVGshape));
	if (shape == NULL) goto error;
	memset(shape, 0, sizeof(NSVGshape));

	memcpy(shape->id, attr->id, sizeof shape->id);
	memcpy(shape->fillGradient, attr->fillGradient, sizeof shape->fillGradient);
	memcpy(shape->strokeGradient, attr->strokeGradient, sizeof shape->strokeGradient);
	memcpy(shape->xform, attr->xform, sizeof shape->xform);
	scale = nsvg__getAverageScale(attr->xform);
	shape->strokeWidth = attr->strokeWidth * scale;
	shape->strokeDashOffset = attr->strokeDashOffset * scale;
	shape->strokeDashCount = (char)attr->strokeDashCount;
	for (i = 0; i < attr->strokeDashCount; i++)
		shape->strokeDashArray[i] = attr->strokeDashArray[i] * scale;
	shape->strokeLineJoin = attr->strokeLineJoin;
	shape->strokeLineCap = attr->strokeLineCap;
	shape->miterLimit = attr->miterLimit;
	shape->fillRule = attr->fillRule;
	shape->opacity = attr->opacity;

	shape->paths = p->plist;
	p->plist = NULL;

	// Calculate shape bounds
	shape->bounds[0] = shape->paths->bounds[0];
	shape->bounds[1] = shape->paths->bounds[1];
	shape->bounds[2] = shape->paths->bounds[2];
	shape->bounds[3] = shape->paths->bounds[3];
	for (path = shape->paths->next; path != NULL; path = path->next) {
		shape->bounds[0] = nsvg__minf(shape->bounds[0], path->bounds[0]);
		shape->bounds[1] = nsvg__minf(shape->bounds[1], path->bounds[1]);
		shape->bounds[2] = nsvg__maxf(shape->bounds[2], path->bounds[2]);
		shape->bounds[3] = nsvg__maxf(shape->bounds[3], path->bounds[3]);
	}

	// Set fill
	if (attr->hasFill == 0) {
		shape->fill.type = NSVG_PAINT_NONE;
	} else if (attr->hasFill == 1) {
		shape->fill.type = NSVG_PAINT_COLOR;
		shape->fill.color = attr->fillColor;
		shape->fill.color |= (unsigned int)(attr->fillOpacity*255) << 24;
	} else if (attr->hasFill == 2) {
		shape->fill.type = NSVG_PAINT_UNDEF;
	}

	// Set stroke
	if (attr->hasStroke == 0) {
		shape->stroke.type = NSVG_PAINT_NONE;
	} else if (attr->hasStroke == 1) {
		shape->stroke.type = NSVG_PAINT_COLOR;
		shape->stroke.color = attr->strokeColor;
		shape->stroke.color |= (unsigned int)(attr->strokeOpacity*255) << 24;
	} else if (attr->hasStroke == 2) {
		shape->stroke.type = NSVG_PAINT_UNDEF;
	}

	// Set flags
	shape->flags = (attr->visible ? NSVG_FLAGS_VISIBLE : 0x00);

	// Add to tail
	if (p->image->shapes == NULL)
		p->image->shapes = shape;
	else
		p->shapesTail->next = shape;
	p->shapesTail = shape;

	return;

error:
	if (shape) free(shape);
}

static void nsvg__addPath(NSVGparser* p, char closed)
{
	NSVGattrib* attr = nsvg__getAttr(p);
	NSVGpath* path = NULL;
	float bounds[4];
	float* curve;
	int i;

	if (p->npts < 4)
		return;

	if (closed)
		nsvg__lineTo(p, p->pts[0], p->pts[1]);

	// Expect 1 + N*3 points (N = number of cubic bezier segments).
	if ((p->npts % 3) != 1)
		return;

	path = (NSVGpath*)malloc(sizeof(NSVGpath));
	if (path == NULL) goto error;
	memset(path, 0, sizeof(NSVGpath));

	path->pts = (float*)malloc(p->npts*2*sizeof(float));
	if (path->pts == NULL) goto error;
	path->closed = closed;
	path->npts = p->npts;

	// Transform path.
	for (i = 0; i < p->npts; ++i)
		nsvg__xformPoint(&path->pts[i*2], &path->pts[i*2+1], p->pts[i*2], p->pts[i*2+1], attr->xform);

	// Find bounds
	for (i = 0; i < path->npts-1; i += 3) {
		curve = &path->pts[i*2];
		nsvg__curveBounds(bounds, curve);
		if (i == 0) {
			path->bounds[0] = bounds[0];
			path->bounds[1] = bounds[1];
			path->bounds[2] = bounds[2];
			path->bounds[3] = bounds[3];
		} else {
			path->bounds[0] = nsvg__minf(path->bounds[0], bounds[0]);
			path->bounds[1] = nsvg__minf(path->bounds[1], bounds[1]);
			path->bounds[2] = nsvg__maxf(path->bounds[2], bounds[2]);
			path->bounds[3] = nsvg__maxf(path->bounds[3], bounds[3]);
		}
	}

	path->next = p->plist;
	p->plist = path;

	return;

error:
	if (path != NULL) {
		if (path->pts != NULL) free(path->pts);
		free(path);
	}
}

// We roll our own string to float because the std library one uses locale and messes things up.
static double nsvg__atof(const char* s)
{
	char* cur = (char*)s;
	char* end = NULL;
	double res = 0.0, sign = 1.0;
	long long intPart = 0, fracPart = 0;
	char hasIntPart = 0, hasFracPart = 0;

	// Parse optional sign
	if (*cur == '+') {
		cur++;
	} else if (*cur == '-') {
		sign = -1;
		cur++;
	}

	// Parse integer part
	if (nsvg__isdigit(*cur)) {
		// Parse digit sequence
		intPart = strtoll(cur, &end, 10);
		if (cur != end) {
			res = (double)intPart;
			hasIntPart = 1;
			cur = end;
		}
	}

	// Parse fractional part.
	if (*cur == '.') {
		cur++; // Skip '.'
		if (nsvg__isdigit(*cur)) {
			// Parse digit sequence
			fracPart = strtoll(cur, &end, 10);
			if (cur != end) {
				res += (double)fracPart / pow(10.0, (double)(end - cur));
				hasFracPart = 1;
				cur = end;
			}
		}
	}

	// A valid number should have integer or fractional part.
	if (!hasIntPart && !hasFracPart)
		return 0.0;

	// Parse optional exponent
	if (*cur == 'e' || *cur == 'E') {
		long expPart = 0;
		cur++; // skip 'E'
		expPart = strtol(cur, &end, 10); // Parse digit sequence with sign
		if (cur != end) {
			res *= pow(10.0, (double)expPart);
		}
	}

	return res * sign;
}


static const char* nsvg__parseNumber(const char* s, char* it, const int size)
{
	const int last = size-1;
	int i = 0;

	// sign
	if (*s == '-' || *s == '+') {
		if (i < last) it[i++] = *s;
		s++;
	}
	// integer part
	while (*s && nsvg__isdigit(*s)) {
		if (i < last) it[i++] = *s;
		s++;
	}
	if (*s == '.') {
		// decimal point
		if (i < last) it[i++] = *s;
		s++;
		// fraction part
		while (*s && nsvg__isdigit(*s)) {
			if (i < last) it[i++] = *s;
			s++;
		}
	}
	// exponent
	if ((*s == 'e' || *s == 'E') && (s[1] != 'm' && s[1] != 'x')) {
		if (i < last) it[i++] = *s;
		s++;
		if (*s == '-' || *s == '+') {
			if (i < last) it[i++] = *s;
			s++;
		}
		while (*s && nsvg__isdigit(*s)) {
			if (i < last) it[i++] = *s;
			s++;
		}
	}
	it[i] = '\0';

	return s;
}

static const char* nsvg__getNextPathItemWhenArcFlag(const char* s, char* it)
{
	it[0] = '\0';
	while (*s && (nsvg__isspace(*s) || *s == ',')) s++;
	if (!*s) return s;
	if (*s == '0' || *s == '1') {
		it[0] = *s++;
		it[1] = '\0';
		return s;
	}
	return s;
}

static const char* nsvg__getNextPathItem(const char* s, char* it)
{
	it[0] = '\0';
	// Skip white spaces and commas
	while (*s && (nsvg__isspace(*s) || *s == ',')) s++;
	if (!*s) return s;
	if (*s == '-' || *s == '+' || *s == '.' || nsvg__isdigit(*s)) {
		s = nsvg__parseNumber(s, it, 64);
	} else {
		// Parse command
		it[0] = *s++;
		it[1] = '\0';
		return s;
	}

	return s;
}

static unsigned int nsvg__parseColorHex(const char* str)
{
	unsigned int r=0, g=0, b=0;
	if (sscanf(str, "#%2x%2x%2x", &r, &g, &b) == 3 )		// 2 digit hex
		return NSVG_RGB(r, g, b);
	if (sscanf(str, "#%1x%1x%1x", &r, &g, &b) == 3 )		// 1 digit hex, e.g. #abc -> 0xccbbaa
		return NSVG_RGB(r*17, g*17, b*17);			// same effect as (r<<4|r), (g<<4|g), ..
	return NSVG_RGB(128, 128, 128);
}

// Parse rgb color. The pointer 'str' must point at "rgb(" (4+ characters).
// This function returns gray (rgb(128, 128, 128) == '#808080') on parse errors
// for backwards compatibility. Note: other image viewers return black instead.

static unsigned int nsvg__parseColorRGB(const char* str)
{
	int i;
	unsigned int rgbi[3];
	float rgbf[3];
	// try decimal integers first
	if (sscanf(str, "rgb(%u, %u, %u)", &rgbi[0], &rgbi[1], &rgbi[2]) != 3) {
		// integers failed, try percent values (float, locale independent)
		const char delimiter[3] = {',', ',', ')'};
		str += 4; // skip "rgb("
		for (i = 0; i < 3; i++) {
			while (*str && (nsvg__isspace(*str))) str++; 	// skip leading spaces
			if (*str == '+') str++;				// skip '+' (don't allow '-')
			if (!*str) break;
			rgbf[i] = nsvg__atof(str);

			// Note 1: it would be great if nsvg__atof() returned how many
			// bytes it consumed but it doesn't. We need to skip the number,
			// the '%' character, spaces, and the delimiter ',' or ')'.

			// Note 2: The following code does not allow values like "33.%",
			// i.e. a decimal point w/o fractional part, but this is consistent
			// with other image viewers, e.g. firefox, chrome, eog, gimp.

			while (*str && nsvg__isdigit(*str)) str++;		// skip integer part
			if (*str == '.') {
				str++;
				if (!nsvg__isdigit(*str)) break;		// error: no digit after '.'
				while (*str && nsvg__isdigit(*str)) str++;	// skip fractional part
			}
			if (*str == '%') str++; else break;
			while (*str && nsvg__isspace(*str)) str++;
			if (*str == delimiter[i]) str++;
			else break;
		}
		if (i == 3) {
			rgbi[0] = roundf(rgbf[0] * 2.55f);
			rgbi[1] = roundf(rgbf[1] * 2.55f);
			rgbi[2] = roundf(rgbf[2] * 2.55f);
		} else {
			rgbi[0] = rgbi[1] = rgbi[2] = 128;
		}
	}
	// clip values as the CSS spec requires
	for (i = 0; i < 3; i++) {
		if (rgbi[i] > 255) rgbi[i] = 255;
	}
	return NSVG_RGB(rgbi[0], rgbi[1], rgbi[2]);
}

typedef struct NSVGNamedColor {
	const char* name;
	unsigned int color;
} NSVGNamedColor;

NSVGNamedColor nsvg__colors[] = {

	{ "red", NSVG_RGB(255, 0, 0) },
	{ "green", NSVG_RGB( 0, 128, 0) },
	{ "blue", NSVG_RGB( 0, 0, 255) },
	{ "yellow", NSVG_RGB(255, 255, 0) },
	{ "cyan", NSVG_RGB( 0, 255, 255) },
	{ "magenta", NSVG_RGB(255, 0, 255) },
	{ "black", NSVG_RGB( 0, 0, 0) },
	{ "grey", NSVG_RGB(128, 128, 128) },
	{ "gray", NSVG_RGB(128, 128, 128) },
	{ "white", NSVG_RGB(255, 255, 255) },

#ifdef NANOSVG_ALL_COLOR_KEYWORDS
	{ "aliceblue", NSVG_RGB(240, 248, 255) },
	{ "antiquewhite", NSVG_RGB(250, 235, 215) },
	{ "aqua", NSVG_RGB( 0, 255, 255) },
	{ "aquamarine", NSVG_RGB(127, 255, 212) },
	{ "azure", NSVG_RGB(240, 255, 255) },
	{ "beige", NSVG_RGB(245, 245, 220) },
	{ "bisque", NSVG_RGB(255, 228, 196) },
	{ "blanchedalmond", NSVG_RGB(255, 235, 205) },
	{ "blueviolet", NSVG_RGB(138, 43, 226) },
	{ "brown", NSVG_RGB(165, 42, 42) },
	{ "burlywood", NSVG_RGB(222, 184, 135) },
	{ "cadetblue", NSVG_RGB( 95, 158, 160) },
	{ "chartreuse", NSVG_RGB(127, 255, 0) },
	{ "chocolate", NSVG_RGB(210, 105, 30) },
	{ "coral", NSVG_RGB(255, 127, 80) },
	{ "cornflowerblue", NSVG_RGB(100, 149, 237) },
	{ "cornsilk", NSVG_RGB(255, 248, 220) },
	{ "crimson", NSVG_RGB(220, 20, 60) },
	{ "darkblue", NSVG_RGB( 0, 0, 139) },
	{ "darkcyan", NSVG_RGB( 0, 139, 139) },
	{ "darkgoldenrod", NSVG_RGB(184, 134, 11) },
	{ "darkgray", NSVG_RGB(169, 169, 169) },
	{ "darkgreen", NSVG_RGB( 0, 100, 0) },
	{ "darkgrey", NSVG_RGB(169, 169, 169) },
	{ "darkkhaki", NSVG_RGB(189, 183, 107) },
	{ "darkmagenta", NSVG_RGB(139, 0, 139) },
	{ "darkolivegreen", NSVG_RGB( 85, 107, 47) },
	{ "darkorange", NSVG_RGB(255, 140, 0) },
	{ "darkorchid", NSVG_RGB(153, 50, 204) },
	{ "darkred", NSVG_RGB(139, 0, 0) },
	{ "darksalmon", NSVG_RGB(233, 150, 122) },
	{ "darkseagreen", NSVG_RGB(143, 188, 143) },
	{ "darkslateblue", NSVG_RGB( 72, 61, 139) },
	{ "darkslategray", NSVG_RGB( 47, 79, 79) },
	{ "darkslategrey", NSVG_RGB( 47, 79, 79) },
	{ "darkturquoise", NSVG_RGB( 0, 206, 209) },
	{ "darkviolet", NSVG_RGB(148, 0, 211) },
	{ "deeppink", NSVG_RGB(255, 20, 147) },
	{ "deepskyblue", NSVG_RGB( 0, 191, 255) },
	{ "dimgray", NSVG_RGB(105, 105, 105) },
	{ "dimgrey", NSVG_RGB(105, 105, 105) },
	{ "dodgerblue", NSVG_RGB( 30, 144, 255) },
	{ "firebrick", NSVG_RGB(178, 34, 34) },
	{ "floralwhite", NSVG_RGB(255, 250, 240) },
	{ "forestgreen", NSVG_RGB( 34, 139, 34) },
	{ "fuchsia", NSVG_RGB(255, 0, 255) },
	{ "gainsboro", NSVG_RGB(220, 220, 220) },
	{ "ghostwhite", NSVG_RGB(248, 248, 255) },
	{ "gold", NSVG_RGB(255, 215, 0) },
	{ "goldenrod", NSVG_RGB(218, 165, 32) },
	{ "greenyellow", NSVG_RGB(173, 255, 47) },
	{ "honeydew", NSVG_RGB(240, 255, 240) },
	{ "hotpink", NSVG_RGB(255, 105, 180) },
	{ "indianred", NSVG_RGB(205, 92, 92) },
	{ "indigo", NSVG_RGB( 75, 0, 130) },
	{ "ivory", NSVG_RGB(255, 255, 240) },
	{ "khaki", NSVG_RGB(240, 230, 140) },
	{ "lavender", NSVG_RGB(230, 230, 250) },
	{ "lavenderblush", NSVG_RGB(255, 240, 245) },
	{ "lawngreen", NSVG_RGB(124, 252, 0) },
	{ "lemonchiffon", NSVG_RGB(255, 250, 205) },
	{ "lightblue", NSVG_RGB(173, 216, 230) },
	{ "lightcoral", NSVG_RGB(240, 128, 128) },
	{ "lightcyan", NSVG_RGB(224, 255, 255) },
	{ "lightgoldenrodyellow", NSVG_RGB(250, 250, 210) },
	{ "lightgray", NSVG_RGB(211, 211, 211) },
	{ "lightgreen", NSVG_RGB(144, 238, 144) },
	{ "lightgrey", NSVG_RGB(211, 211, 211) },
	{ "lightpink", NSVG_RGB(255, 182, 193) },
	{ "lightsalmon", NSVG_RGB(255, 160, 122) },
	{ "lightseagreen", NSVG_RGB( 32, 178, 170) },
	{ "lightskyblue", NSVG_RGB(135, 206, 250) },
	{ "lightslategray", NSVG_RGB(119, 136, 153) },
	{ "lightslategrey", NSVG_RGB(119, 136, 153) },
	{ "lightsteelblue", NSVG_RGB(176, 196, 222) },
	{ "lightyellow", NSVG_RGB(255, 255, 224) },
	{ "lime", NSVG_RGB( 0, 255, 0) },
	{ "limegreen", NSVG_RGB( 50, 205, 50) },
	{ "linen", NSVG_RGB(250, 240, 230) },
	{ "maroon", NSVG_RGB(128, 0, 0) },
	{ "mediumaquamarine", NSVG_RGB(102, 205, 170) },
	{ "mediumblue", NSVG_RGB( 0, 0, 205) },
	{ "mediumorchid", NSVG_RGB(186, 85, 211) },
	{ "mediumpurple", NSVG_RGB(147, 112, 219) },
	{ "mediumseagreen", NSVG_RGB( 60, 179, 113) },
	{ "mediumslateblue", NSVG_RGB(123, 104, 238) },
	{ "mediumspringgreen", NSVG_RGB( 0, 250, 154) },
	{ "mediumturquoise", NSVG_RGB( 72, 209, 204) },
	{ "mediumvioletred", NSVG_RGB(199, 21, 133) },
	{ "midnightblue", NSVG_RGB( 25, 25, 112) },
	{ "mintcream", NSVG_RGB(245, 255, 250) },
	{ "mistyrose", NSVG_RGB(255, 228, 225) },
	{ "moccasin", NSVG_RGB(255, 228, 181) },
	{ "navajowhite", NSVG_RGB(255, 222, 173) },
	{ "navy", NSVG_RGB( 0, 0, 128) },
	{ "oldlace", NSVG_RGB(253, 245, 230) },
	{ "olive", NSVG_RGB(128, 128, 0) },
	{ "olivedrab", NSVG_RGB(107, 142, 35) },
	{ "orange", NSVG_RGB(255, 165, 0) },
	{ "orangered", NSVG_RGB(255, 69, 0) },
	{ "orchid", NSVG_RGB(218, 112, 214) },
	{ "palegoldenrod", NSVG_RGB(238, 232, 170) },
	{ "palegreen", NSVG_RGB(152, 251, 152) },
	{ "paleturquoise", NSVG_RGB(175, 238, 238) },
	{ "palevioletred", NSVG_RGB(219, 112, 147) },
	{ "papayawhip", NSVG_RGB(255, 239, 213) },
	{ "peachpuff", NSVG_RGB(255, 218, 185) },
	{ "peru", NSVG_RGB(205, 133, 63) },
	{ "pink", NSVG_RGB(255, 192, 203) },
	{ "plum", NSVG_RGB(221, 160, 221) },
	{ "powderblue", NSVG_RGB(176, 224, 230) },
	{ "purple", NSVG_RGB(128, 0, 128) },
	{ "rosybrown", NSVG_RGB(188, 143, 143) },
	{ "royalblue", NSVG_RGB( 65, 105, 225) },
	{ "saddlebrown", NSVG_RGB(139, 69, 19) },
	{ "salmon", NSVG_RGB(250, 128, 114) },
	{ "sandybrown", NSVG_RGB(244, 164, 96) },
	{ "seagreen", NSVG_RGB( 46, 139, 87) },
	{ "seashell", NSVG_RGB(255, 245, 238) },
	{ "sienna", NSVG_RGB(160, 82, 45) },
	{ "silver", NSVG_RGB(192, 192, 192) },
	{ "skyblue", NSVG_RGB(135, 206, 235) },
	{ "slateblue", NSVG_RGB(106, 90, 205) },
	{ "slategray", NSVG_RGB(112, 128, 144) },
	{ "slategrey", NSVG_RGB(112, 128, 144) },
	{ "snow", NSVG_RGB(255, 250, 250) },
	{ "springgreen", NSVG_RGB( 0, 255, 127) },
	{ "steelblue", NSVG_RGB( 70, 130, 180) },
	{ "tan", NSVG_RGB(210, 180, 140) },
	{ "teal", NSVG_RGB( 0, 128, 128) },
	{ "thistle", NSVG_RGB(216, 191, 216) },
	{ "tomato", NSVG_RGB(255, 99, 71) },
	{ "turquoise", NSVG_RGB( 64, 224, 208) },
	{ "violet", NSVG_RGB(238, 130, 238) },
	{ "wheat", NSVG_RGB(245, 222, 179) },
	{ "whitesmoke", NSVG_RGB(245, 245, 245) },
	{ "yellowgreen", NSVG_RGB(154, 205, 50) },
#endif
};

static unsigned int nsvg__parseColorName(const char* str)
{
	int i, ncolors = sizeof(nsvg__colors) / sizeof(NSVGNamedColor);

	for (i = 0; i < ncolors; i++) {
		if (strcmp(nsvg__colors[i].name, str) == 0) {
			return nsvg__colors[i].color;
		}
	}

	return NSVG_RGB(128, 128, 128);
}

static unsigned int nsvg__parseColor(const char* str)
{
	size_t len = 0;
	while(*str == ' ') ++str;
	len = strlen(str);
	if (len >= 1 && *str == '#')
		return nsvg__parseColorHex(str);
	else if (len >= 4 && str[0] == 'r' && str[1] == 'g' && str[2] == 'b' && str[3] == '(')
		return nsvg__parseColorRGB(str);
	return nsvg__parseColorName(str);
}

static float nsvg__parseOpacity(const char* str)
{
	float val = nsvg__atof(str);
	if (val < 0.0f) val = 0.0f;
	if (val > 1.0f) val = 1.0f;
	return val;
}

static float nsvg__parseMiterLimit(const char* str)
{
	float val = nsvg__atof(str);
	if (val < 0.0f) val = 0.0f;
	return val;
}

static int nsvg__parseUnits(const char* units)
{
	if (units[0] == 'p' && units[1] == 'x')
		return NSVG_UNITS_PX;
	else if (units[0] == 'p' && units[1] == 't')
		return NSVG_UNITS_PT;
	else if (units[0] == 'p' && units[1] == 'c')
		return NSVG_UNITS_PC;
	else if (units[0] == 'm' && units[1] == 'm')
		return NSVG_UNITS_MM;
	else if (units[0] == 'c' && units[1] == 'm')
		return NSVG_UNITS_CM;
	else if (units[0] == 'i' && units[1] == 'n')
		return NSVG_UNITS_IN;
	else if (units[0] == '%')
		return NSVG_UNITS_PERCENT;
	else if (units[0] == 'e' && units[1] == 'm')
		return NSVG_UNITS_EM;
	else if (units[0] == 'e' && units[1] == 'x')
		return NSVG_UNITS_EX;
	return NSVG_UNITS_USER;
}

static int nsvg__isCoordinate(const char* s)
{
	// optional sign
	if (*s == '-' || *s == '+')
		s++;
	// must have at least one digit, or start by a dot
	return (nsvg__isdigit(*s) || *s == '.');
}

static NSVGcoordinate nsvg__parseCoordinateRaw(const char* str)
{
	NSVGcoordinate coord = {0, NSVG_UNITS_USER};
	char buf[64];
	coord.units = nsvg__parseUnits(nsvg__parseNumber(str, buf, 64));
	coord.value = nsvg__atof(buf);
	return coord;
}

static NSVGcoordinate nsvg__coord(float v, int units)
{
	NSVGcoordinate coord = {v, units};
	return coord;
}

static float nsvg__parseCoordinate(NSVGparser* p, const char* str, float orig, float length)
{
	NSVGcoordinate coord = nsvg__parseCoordinateRaw(str);
	return nsvg__convertToPixels(p, coord, orig, length);
}

static int nsvg__parseTransformArgs(const char* str, float* args, int maxNa, int* na)
{
	const char* end;
	const char* ptr;
	char it[64];

	*na = 0;
	ptr = str;
	while (*ptr && *ptr != '(') ++ptr;
	if (*ptr == 0)
		return 1;
	end = ptr;
	while (*end && *end != ')') ++end;
	if (*end == 0)
		return 1;

	while (ptr < end) {
		if (*ptr == '-' || *ptr == '+' || *ptr == '.' || nsvg__isdigit(*ptr)) {
			if (*na >= maxNa) return 0;
			ptr = nsvg__parseNumber(ptr, it, 64);
			args[(*na)++] = (float)nsvg__atof(it);
		} else {
			++ptr;
		}
	}
	return (int)(end - str);
}


static int nsvg__parseMatrix(float* xform, const char* str)
{
	float t[6];
	int na = 0;
	int len = nsvg__parseTransformArgs(str, t, 6, &na);
	if (na != 6) return len;
	memcpy(xform, t, sizeof(float)*6);
	return len;
}

static int nsvg__parseTranslate(float* xform, const char* str)
{
	float args[2];
	float t[6];
	int na = 0;
	int len = nsvg__parseTransformArgs(str, args, 2, &na);
	if (na == 1) args[1] = 0.0;

	nsvg__xformSetTranslation(t, args[0], args[1]);
	memcpy(xform, t, sizeof(float)*6);
	return len;
}

static int nsvg__parseScale(float* xform, const char* str)
{
	float args[2];
	int na = 0;
	float t[6];
	int len = nsvg__parseTransformArgs(str, args, 2, &na);
	if (na == 1) args[1] = args[0];
	nsvg__xformSetScale(t, args[0], args[1]);
	memcpy(xform, t, sizeof(float)*6);
	return len;
}

static int nsvg__parseSkewX(float* xform, const char* str)
{
	float args[1];
	int na = 0;
	float t[6];
	int len = nsvg__parseTransformArgs(str, args, 1, &na);
	nsvg__xformSetSkewX(t, args[0]/180.0f*NSVG_PI);
	memcpy(xform, t, sizeof(float)*6);
	return len;
}

static int nsvg__parseSkewY(float* xform, const char* str)
{
	float args[1];
	int na = 0;
	float t[6];
	int len = nsvg__parseTransformArgs(str, args, 1, &na);
	nsvg__xformSetSkewY(t, args[0]/180.0f*NSVG_PI);
	memcpy(xform, t, sizeof(float)*6);
	return len;
}

static int nsvg__parseRotate(float* xform, const char* str)
{
	float args[3];
	int na = 0;
	float m[6];
	float t[6];
	int len = nsvg__parseTransformArgs(str, args, 3, &na);
	if (na == 1)
		args[1] = args[2] = 0.0f;
	nsvg__xformIdentity(m);

	if (na > 1) {
		nsvg__xformSetTranslation(t, -args[1], -args[2]);
		nsvg__xformMultiply(m, t);
	}

	nsvg__xformSetRotation(t, args[0]/180.0f*NSVG_PI);
	nsvg__xformMultiply(m, t);

	if (na > 1) {
		nsvg__xformSetTranslation(t, args[1], args[2]);
		nsvg__xformMultiply(m, t);
	}

	memcpy(xform, m, sizeof(float)*6);

	return len;
}

static void nsvg__parseTransform(float* xform, const char* str)
{
	float t[6] = {0};
	int len;
	nsvg__xformIdentity(xform);
	while (*str)
	{
		if (strncmp(str, "matrix", 6) == 0)
			len = nsvg__parseMatrix(t, str);
		else if (strncmp(str, "translate", 9) == 0)
			len = nsvg__parseTranslate(t, str);
		else if (strncmp(str, "scale", 5) == 0)
			len = nsvg__parseScale(t, str);
		else if (strncmp(str, "rotate", 6) == 0)
			len = nsvg__parseRotate(t, str);
		else if (strncmp(str, "skewX", 5) == 0)
			len = nsvg__parseSkewX(t, str);
		else if (strncmp(str, "skewY", 5) == 0)
			len = nsvg__parseSkewY(t, str);
		else{
			++str;
			continue;
		}
		if (len != 0) {
			str += len;
		} else {
			++str;
			continue;
		}

		nsvg__xformPremultiply(xform, t);
	}
}

static void nsvg__parseUrl(char* id, const char* str)
{
	int i = 0;
	str += 4; // "url(";
	if (*str && *str == '#')
		str++;
	while (i < 63 && *str && *str != ')') {
		id[i] = *str++;
		i++;
	}
	id[i] = '\0';
}

static char nsvg__parseLineCap(const char* str)
{
	if (strcmp(str, "butt") == 0)
		return NSVG_CAP_BUTT;
	else if (strcmp(str, "round") == 0)
		return NSVG_CAP_ROUND;
	else if (strcmp(str, "square") == 0)
		return NSVG_CAP_SQUARE;
	// TODO: handle inherit.
	return NSVG_CAP_BUTT;
}

static char nsvg__parseLineJoin(const char* str)
{
	if (strcmp(str, "miter") == 0)
		return NSVG_JOIN_MITER;
	else if (strcmp(str, "round") == 0)
		return NSVG_JOIN_ROUND;
	else if (strcmp(str, "bevel") == 0)
		return NSVG_JOIN_BEVEL;
	// TODO: handle inherit.
	return NSVG_JOIN_MITER;
}

static char nsvg__parseFillRule(const char* str)
{
	if (strcmp(str, "nonzero") == 0)
		return NSVG_FILLRULE_NONZERO;
	else if (strcmp(str, "evenodd") == 0)
		return NSVG_FILLRULE_EVENODD;
	// TODO: handle inherit.
	return NSVG_FILLRULE_NONZERO;
}

static const char* nsvg__getNextDashItem(const char* s, char* it)
{
	int n = 0;
	it[0] = '\0';
	// Skip white spaces and commas
	while (*s && (nsvg__isspace(*s) || *s == ',')) s++;
	// Advance until whitespace, comma or end.
	while (*s && (!nsvg__isspace(*s) && *s != ',')) {
		if (n < 63)
			it[n++] = *s;
		s++;
	}
	it[n++] = '\0';
	return s;
}

static int nsvg__parseStrokeDashArray(NSVGparser* p, const char* str, float* strokeDashArray)
{
	char item[64];
	int count = 0, i;
	float sum = 0.0f;

	// Handle "none"
	if (str[0] == 'n')
		return 0;

	// Parse dashes
	while (*str) {
		str = nsvg__getNextDashItem(str, item);
		if (!*item) break;
		if (count < NSVG_MAX_DASHES)
			strokeDashArray[count++] = fabsf(nsvg__parseCoordinate(p, item, 0.0f, nsvg__actualLength(p)));
	}

	for (i = 0; i < count; i++)
		sum += strokeDashArray[i];
	if (sum <= 1e-6f)
		count = 0;

	return count;
}

static void nsvg__parseStyle(NSVGparser* p, const char* str);

static int nsvg__parseAttr(NSVGparser* p, const char* name, const char* value)
{
	float xform[6];
	NSVGattrib* attr = nsvg__getAttr(p);
	if (!attr) return 0;

	if (strcmp(name, "style") == 0) {
		nsvg__parseStyle(p, value);
	} else if (strcmp(name, "display") == 0) {
		if (strcmp(value, "none") == 0)
			attr->visible = 0;
		// Don't reset ->visible on display:inline, one display:none hides the whole subtree

	} else if (strcmp(name, "fill") == 0) {
		if (strcmp(value, "none") == 0) {
			attr->hasFill = 0;
		} else if (strncmp(value, "url(", 4) == 0) {
			attr->hasFill = 2;
			nsvg__parseUrl(attr->fillGradient, value);
		} else {
			attr->hasFill = 1;
			attr->fillColor = nsvg__parseColor(value);
		}
	} else if (strcmp(name, "opacity") == 0) {
		attr->opacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "fill-opacity") == 0) {
		attr->fillOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "stroke") == 0) {
		if (strcmp(value, "none") == 0) {
			attr->hasStroke = 0;
		} else if (strncmp(value, "url(", 4) == 0) {
			attr->hasStroke = 2;
			nsvg__parseUrl(attr->strokeGradient, value);
		} else {
			attr->hasStroke = 1;
			attr->strokeColor = nsvg__parseColor(value);
		}
	} else if (strcmp(name, "stroke-width") == 0) {
		attr->strokeWidth = nsvg__parseCoordinate(p, value, 0.0f, nsvg__actualLength(p));
	} else if (strcmp(name, "stroke-dasharray") == 0) {
		attr->strokeDashCount = nsvg__parseStrokeDashArray(p, value, attr->strokeDashArray);
	} else if (strcmp(name, "stroke-dashoffset") == 0) {
		attr->strokeDashOffset = nsvg__parseCoordinate(p, value, 0.0f, nsvg__actualLength(p));
	} else if (strcmp(name, "stroke-opacity") == 0) {
		attr->strokeOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "stroke-linecap") == 0) {
		attr->strokeLineCap = nsvg__parseLineCap(value);
	} else if (strcmp(name, "stroke-linejoin") == 0) {
		attr->strokeLineJoin = nsvg__parseLineJoin(value);
	} else if (strcmp(name, "stroke-miterlimit") == 0) {
		attr->miterLimit = nsvg__parseMiterLimit(value);
	} else if (strcmp(name, "fill-rule") == 0) {
		attr->fillRule = nsvg__parseFillRule(value);
	} else if (strcmp(name, "font-size") == 0) {
		attr->fontSize = nsvg__parseCoordinate(p, value, 0.0f, nsvg__actualLength(p));
	} else if (strcmp(name, "transform") == 0) {
		nsvg__parseTransform(xform, value);
		nsvg__xformPremultiply(attr->xform, xform);
	} else if (strcmp(name, "stop-color") == 0) {
		attr->stopColor = nsvg__parseColor(value);
	} else if (strcmp(name, "stop-opacity") == 0) {
		attr->stopOpacity = nsvg__parseOpacity(value);
	} else if (strcmp(name, "offset") == 0) {
		attr->stopOffset = nsvg__parseCoordinate(p, value, 0.0f, 1.0f);
	} else if (strcmp(name, "id") == 0) {
		strncpy(attr->id, value, 63);
		attr->id[63] = '\0';
	} else {
		return 0;
	}
	return 1;
}

static int nsvg__parseNameValue(NSVGparser* p, const char* start, const char* end)
{
	const char* str;
	const char* val;
	char name[512];
	char value[512];
	int n;

	str = start;
	while (str < end && *str != ':') ++str;

	val = str;

	// Right Trim
	while (str > start &&  (*str == ':' || nsvg__isspace(*str))) --str;
	++str;

	n = (int)(str - start);
	if (n > 511) n = 511;
	if (n) memcpy(name, start, n);
	name[n] = 0;

	while (val < end && (*val == ':' || nsvg__isspace(*val))) ++val;

	n = (int)(end - val);
	if (n > 511) n = 511;
	if (n) memcpy(value, val, n);
	value[n] = 0;

	return nsvg__parseAttr(p, name, value);
}

static void nsvg__parseStyle(NSVGparser* p, const char* str)
{
	const char* start;
	const char* end;

	while (*str) {
		// Left Trim
		while(*str && nsvg__isspace(*str)) ++str;
		start = str;
		while(*str && *str != ';') ++str;
		end = str;

		// Right Trim
		while (end > start &&  (*end == ';' || nsvg__isspace(*end))) --end;
		++end;

		nsvg__parseNameValue(p, start, end);
		if (*str) ++str;
	}
}

static void nsvg__parseAttribs(NSVGparser* p, const char** attr)
{
	int i;
	for (i = 0; attr[i]; i += 2)
	{
		if (strcmp(attr[i], "style") == 0)
			nsvg__parseStyle(p, attr[i + 1]);
		else
			nsvg__parseAttr(p, attr[i], attr[i + 1]);
	}
}

static int nsvg__getArgsPerElement(char cmd)
{
	switch (cmd) {
		case 'v':
		case 'V':
		case 'h':
		case 'H':
			return 1;
		case 'm':
		case 'M':
		case 'l':
		case 'L':
		case 't':
		case 'T':
			return 2;
		case 'q':
		case 'Q':
		case 's':
		case 'S':
			return 4;
		case 'c':
		case 'C':
			return 6;
		case 'a':
		case 'A':
			return 7;
		case 'z':
		case 'Z':
			return 0;
	}
	return -1;
}

static void nsvg__pathMoveTo(NSVGparser* p, float* cpx, float* cpy, float* args, int rel)
{
	if (rel) {
		*cpx += args[0];
		*cpy += args[1];
	} else {
		*cpx = args[0];
		*cpy = args[1];
	}
	nsvg__moveTo(p, *cpx, *cpy);
}

static void nsvg__pathLineTo(NSVGparser* p, float* cpx, float* cpy, float* args, int rel)
{
	if (rel) {
		*cpx += args[0];
		*cpy += args[1];
	} else {
		*cpx = args[0];
		*cpy = args[1];
	}
	nsvg__lineTo(p, *cpx, *cpy);
}

static void nsvg__pathHLineTo(NSVGparser* p, float* cpx, float* cpy, float* args, int rel)
{
	if (rel)
		*cpx += args[0];
	else
		*cpx = args[0];
	nsvg__lineTo(p, *cpx, *cpy);
}

static void nsvg__pathVLineTo(NSVGparser* p, float* cpx, float* cpy, float* args, int rel)
{
	if (rel)
		*cpy += args[0];
	else
		*cpy = args[0];
	nsvg__lineTo(p, *cpx, *cpy);
}

static void nsvg__pathCubicBezTo(NSVGparser* p, float* cpx, float* cpy,
								 float* cpx2, float* cpy2, float* args, int rel)
{
	float x2, y2, cx1, cy1, cx2, cy2;

	if (rel) {
		cx1 = *cpx + args[0];
		cy1 = *cpy + args[1];
		cx2 = *cpx + args[2];
		cy2 = *cpy + args[3];
		x2 = *cpx + args[4];
		y2 = *cpy + args[5];
	} else {
		cx1 = args[0];
		cy1 = args[1];
		cx2 = args[2];
		cy2 = args[3];
		x2 = args[4];
		y2 = args[5];
	}

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx2;
	*cpy2 = cy2;
	*cpx = x2;
	*cpy = y2;
}

static void nsvg__pathCubicBezShortTo(NSVGparser* p, float* cpx, float* cpy,
									  float* cpx2, float* cpy2, float* args, int rel)
{
	float x1, y1, x2, y2, cx1, cy1, cx2, cy2;

	x1 = *cpx;
	y1 = *cpy;
	if (rel) {
		cx2 = *cpx + args[0];
		cy2 = *cpy + args[1];
		x2 = *cpx + args[2];
		y2 = *cpy + args[3];
	} else {
		cx2 = args[0];
		cy2 = args[1];
		x2 = args[2];
		y2 = args[3];
	}

	cx1 = 2*x1 - *cpx2;
	cy1 = 2*y1 - *cpy2;

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx2;
	*cpy2 = cy2;
	*cpx = x2;
	*cpy = y2;
}

static void nsvg__pathQuadBezTo(NSVGparser* p, float* cpx, float* cpy,
								float* cpx2, float* cpy2, float* args, int rel)
{
	float x1, y1, x2, y2, cx, cy;
	float cx1, cy1, cx2, cy2;

	x1 = *cpx;
	y1 = *cpy;
	if (rel) {
		cx = *cpx + args[0];
		cy = *cpy + args[1];
		x2 = *cpx + args[2];
		y2 = *cpy + args[3];
	} else {
		cx = args[0];
		cy = args[1];
		x2 = args[2];
		y2 = args[3];
	}

	// Convert to cubic bezier
	cx1 = x1 + 2.0f/3.0f*(cx - x1);
	cy1 = y1 + 2.0f/3.0f*(cy - y1);
	cx2 = x2 + 2.0f/3.0f*(cx - x2);
	cy2 = y2 + 2.0f/3.0f*(cy - y2);

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx;
	*cpy2 = cy;
	*cpx = x2;
	*cpy = y2;
}

static void nsvg__pathQuadBezShortTo(NSVGparser* p, float* cpx, float* cpy,
									 float* cpx2, float* cpy2, float* args, int rel)
{
	float x1, y1, x2, y2, cx, cy;
	float cx1, cy1, cx2, cy2;

	x1 = *cpx;
	y1 = *cpy;
	if (rel) {
		x2 = *cpx + args[0];
		y2 = *cpy + args[1];
	} else {
		x2 = args[0];
		y2 = args[1];
	}

	cx = 2*x1 - *cpx2;
	cy = 2*y1 - *cpy2;

	// Convert to cubix bezier
	cx1 = x1 + 2.0f/3.0f*(cx - x1);
	cy1 = y1 + 2.0f/3.0f*(cy - y1);
	cx2 = x2 + 2.0f/3.0f*(cx - x2);
	cy2 = y2 + 2.0f/3.0f*(cy - y2);

	nsvg__cubicBezTo(p, cx1,cy1, cx2,cy2, x2,y2);

	*cpx2 = cx;
	*cpy2 = cy;
	*cpx = x2;
	*cpy = y2;
}

static float nsvg__sqr(float x) { return x*x; }
static float nsvg__vmag(float x, float y) { return sqrtf(x*x + y*y); }

static float nsvg__vecrat(float ux, float uy, float vx, float vy)
{
	return (ux*vx + uy*vy) / (nsvg__vmag(ux,uy) * nsvg__vmag(vx,vy));
}

static float nsvg__vecang(float ux, float uy, float vx, float vy)
{
	float r = nsvg__vecrat(ux,uy, vx,vy);
	if (r < -1.0f) r = -1.0f;
	if (r > 1.0f) r = 1.0f;
	return ((ux*vy < uy*vx) ? -1.0f : 1.0f) * acosf(r);
}

static void nsvg__pathArcTo(NSVGparser* p, float* cpx, float* cpy, float* args, int rel)
{
	// Ported from canvg (https://code.google.com/p/canvg/)
	float rx, ry, rotx;
	float x1, y1, x2, y2, cx, cy, dx, dy, d;
	float x1p, y1p, cxp, cyp, s, sa, sb;
	float ux, uy, vx, vy, a1, da;
	float x, y, tanx, tany, a, px = 0, py = 0, ptanx = 0, ptany = 0, t[6];
	float sinrx, cosrx;
	int fa, fs;
	int i, ndivs;
	float hda, kappa;

	rx = fabsf(args[0]);				// y radius
	ry = fabsf(args[1]);				// x radius
	rotx = args[2] / 180.0f * NSVG_PI;		// x rotation angle
	fa = fabsf(args[3]) > 1e-6 ? 1 : 0;	// Large arc
	fs = fabsf(args[4]) > 1e-6 ? 1 : 0;	// Sweep direction
	x1 = *cpx;							// start point
	y1 = *cpy;
	if (rel) {							// end point
		x2 = *cpx + args[5];
		y2 = *cpy + args[6];
	} else {
		x2 = args[5];
		y2 = args[6];
	}

	dx = x1 - x2;
	dy = y1 - y2;
	d = sqrtf(dx*dx + dy*dy);
	if (d < 1e-6f || rx < 1e-6f || ry < 1e-6f) {
		// The arc degenerates to a line
		nsvg__lineTo(p, x2, y2);
		*cpx = x2;
		*cpy = y2;
		return;
	}

	sinrx = sinf(rotx);
	cosrx = cosf(rotx);

	// Convert to center point parameterization.
	// http://www.w3.org/TR/SVG11/implnote.html#ArcImplementationNotes
	// 1) Compute x1', y1'
	x1p = cosrx * dx / 2.0f + sinrx * dy / 2.0f;
	y1p = -sinrx * dx / 2.0f + cosrx * dy / 2.0f;
	d = nsvg__sqr(x1p)/nsvg__sqr(rx) + nsvg__sqr(y1p)/nsvg__sqr(ry);
	if (d > 1) {
		d = sqrtf(d);
		rx *= d;
		ry *= d;
	}
	// 2) Compute cx', cy'
	s = 0.0f;
	sa = nsvg__sqr(rx)*nsvg__sqr(ry) - nsvg__sqr(rx)*nsvg__sqr(y1p) - nsvg__sqr(ry)*nsvg__sqr(x1p);
	sb = nsvg__sqr(rx)*nsvg__sqr(y1p) + nsvg__sqr(ry)*nsvg__sqr(x1p);
	if (sa < 0.0f) sa = 0.0f;
	if (sb > 0.0f)
		s = sqrtf(sa / sb);
	if (fa == fs)
		s = -s;
	cxp = s * rx * y1p / ry;
	cyp = s * -ry * x1p / rx;

	// 3) Compute cx,cy from cx',cy'
	cx = (x1 + x2)/2.0f + cosrx*cxp - sinrx*cyp;
	cy = (y1 + y2)/2.0f + sinrx*cxp + cosrx*cyp;

	// 4) Calculate theta1, and delta theta.
	ux = (x1p - cxp) / rx;
	uy = (y1p - cyp) / ry;
	vx = (-x1p - cxp) / rx;
	vy = (-y1p - cyp) / ry;
	a1 = nsvg__vecang(1.0f,0.0f, ux,uy);	// Initial angle
	da = nsvg__vecang(ux,uy, vx,vy);		// Delta angle

//	if (vecrat(ux,uy,vx,vy) <= -1.0f) da = NSVG_PI;
//	if (vecrat(ux,uy,vx,vy) >= 1.0f) da = 0;

	if (fs == 0 && da > 0)
		da -= 2 * NSVG_PI;
	else if (fs == 1 && da < 0)
		da += 2 * NSVG_PI;

	// Approximate the arc using cubic spline segments.
	t[0] = cosrx; t[1] = sinrx;
	t[2] = -sinrx; t[3] = cosrx;
	t[4] = cx; t[5] = cy;

	// Split arc into max 90 degree segments.
	// The loop assumes an iteration per end point (including start and end), this +1.
	ndivs = (int)(fabsf(da) / (NSVG_PI*0.5f) + 1.0f);
	hda = (da / (float)ndivs) / 2.0f;
	// Fix for ticket #179: division by 0: avoid cotangens around 0 (infinite)
	if ((hda < 1e-3f) && (hda > -1e-3f))
		hda *= 0.5f;
	else
		hda = (1.0f - cosf(hda)) / sinf(hda);
	kappa = fabsf(4.0f / 3.0f * hda);
	if (da < 0.0f)
		kappa = -kappa;

	for (i = 0; i <= ndivs; i++) {
		a = a1 + da * ((float)i/(float)ndivs);
		dx = cosf(a);
		dy = sinf(a);
		nsvg__xformPoint(&x, &y, dx*rx, dy*ry, t); // position
		nsvg__xformVec(&tanx, &tany, -dy*rx * kappa, dx*ry * kappa, t); // tangent
		if (i > 0)
			nsvg__cubicBezTo(p, px+ptanx,py+ptany, x-tanx, y-tany, x, y);
		px = x;
		py = y;
		ptanx = tanx;
		ptany = tany;
	}

	*cpx = x2;
	*cpy = y2;
}

static void nsvg__parsePath(NSVGparser* p, const char** attr)
{
	const char* s = NULL;
	char cmd = '\0';
	float args[10];
	int nargs;
	int rargs = 0;
	char initPoint;
	float cpx, cpy, cpx2, cpy2;
	const char* tmp[4];
	char closedFlag;
	int i;
	char item[64];

	for (i = 0; attr[i]; i += 2) {
		if (strcmp(attr[i], "d") == 0) {
			s = attr[i + 1];
		} else {
			tmp[0] = attr[i];
			tmp[1] = attr[i + 1];
			tmp[2] = 0;
			tmp[3] = 0;
			nsvg__parseAttribs(p, tmp);
		}
	}

	if (s) {
		nsvg__resetPath(p);
		cpx = 0; cpy = 0;
		cpx2 = 0; cpy2 = 0;
		initPoint = 0;
		closedFlag = 0;
		nargs = 0;

		while (*s) {
			item[0] = '\0';
			if ((cmd == 'A' || cmd == 'a') && (nargs == 3 || nargs == 4))
				s = nsvg__getNextPathItemWhenArcFlag(s, item);
			if (!*item)
				s = nsvg__getNextPathItem(s, item);
			if (!*item) break;
			if (cmd != '\0' && nsvg__isCoordinate(item)) {
				if (nargs < 10)
					args[nargs++] = (float)nsvg__atof(item);
				if (nargs >= rargs) {
					switch (cmd) {
						case 'm':
						case 'M':
							nsvg__pathMoveTo(p, &cpx, &cpy, args, cmd == 'm' ? 1 : 0);
							// Moveto can be followed by multiple coordinate pairs,
							// which should be treated as linetos.
							cmd = (cmd == 'm') ? 'l' : 'L';
							rargs = nsvg__getArgsPerElement(cmd);
							cpx2 = cpx; cpy2 = cpy;
							initPoint = 1;
							break;
						case 'l':
						case 'L':
							nsvg__pathLineTo(p, &cpx, &cpy, args, cmd == 'l' ? 1 : 0);
							cpx2 = cpx; cpy2 = cpy;
							break;
						case 'H':
						case 'h':
							nsvg__pathHLineTo(p, &cpx, &cpy, args, cmd == 'h' ? 1 : 0);
							cpx2 = cpx; cpy2 = cpy;
							break;
						case 'V':
						case 'v':
							nsvg__pathVLineTo(p, &cpx, &cpy, args, cmd == 'v' ? 1 : 0);
							cpx2 = cpx; cpy2 = cpy;
							break;
						case 'C':
						case 'c':
							nsvg__pathCubicBezTo(p, &cpx, &cpy, &cpx2, &cpy2, args, cmd == 'c' ? 1 : 0);
							break;
						case 'S':
						case 's':
							nsvg__pathCubicBezShortTo(p, &cpx, &cpy, &cpx2, &cpy2, args, cmd == 's' ? 1 : 0);
							break;
						case 'Q':
						case 'q':
							nsvg__pathQuadBezTo(p, &cpx, &cpy, &cpx2, &cpy2, args, cmd == 'q' ? 1 : 0);
							break;
						case 'T':
						case 't':
							nsvg__pathQuadBezShortTo(p, &cpx, &cpy, &cpx2, &cpy2, args, cmd == 't' ? 1 : 0);
							break;
						case 'A':
						case 'a':
							nsvg__pathArcTo(p, &cpx, &cpy, args, cmd == 'a' ? 1 : 0);
							cpx2 = cpx; cpy2 = cpy;
							break;
						default:
							if (nargs >= 2) {
								cpx = args[nargs-2];
								cpy = args[nargs-1];
								cpx2 = cpx; cpy2 = cpy;
							}
							break;
					}
					nargs = 0;
				}
			} else {
				cmd = item[0];
				if (cmd == 'M' || cmd == 'm') {
					// Commit path.
					if (p->npts > 0)
						nsvg__addPath(p, closedFlag);
					// Start new subpath.
					nsvg__resetPath(p);
					closedFlag = 0;
					nargs = 0;
				} else if (initPoint == 0) {
					// Do not allow other commands until initial point has been set (moveTo called once).
					cmd = '\0';
				}
				if (cmd == 'Z' || cmd == 'z') {
					closedFlag = 1;
					// Commit path.
					if (p->npts > 0) {
						// Move current point to first point
						cpx = p->pts[0];
						cpy = p->pts[1];
						cpx2 = cpx; cpy2 = cpy;
						nsvg__addPath(p, closedFlag);
					}
					// Start new subpath.
					nsvg__resetPath(p);
					nsvg__moveTo(p, cpx, cpy);
					closedFlag = 0;
					nargs = 0;
				}
				rargs = nsvg__getArgsPerElement(cmd);
				if (rargs == -1) {
					// Command not recognized
					cmd = '\0';
					rargs = 0;
				}
			}
		}
		// Commit path.
		if (p->npts)
			nsvg__addPath(p, closedFlag);
	}

	nsvg__addShape(p);
}

static void nsvg__parseRect(NSVGparser* p, const char** attr)
{
	float x = 0.0f;
	float y = 0.0f;
	float w = 0.0f;
	float h = 0.0f;
	float rx = -1.0f; // marks not set
	float ry = -1.0f;
	int i;

	for (i = 0; attr[i]; i += 2) {
		if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "x") == 0) x = nsvg__parseCoordinate(p, attr[i+1], nsvg__actualOrigX(p), nsvg__actualWidth(p));
			if (strcmp(attr[i], "y") == 0) y = nsvg__parseCoordinate(p, attr[i+1], nsvg__actualOrigY(p), nsvg__actualHeight(p));
			if (strcmp(attr[i], "width") == 0) w = nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualWidth(p));
			if (strcmp(attr[i], "height") == 0) h = nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualHeight(p));
			if (strcmp(attr[i], "rx") == 0) rx = fabsf(nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualWidth(p)));
			if (strcmp(attr[i], "ry") == 0) ry = fabsf(nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualHeight(p)));
		}
	}

	if (rx < 0.0f && ry > 0.0f) rx = ry;
	if (ry < 0.0f && rx > 0.0f) ry = rx;
	if (rx < 0.0f) rx = 0.0f;
	if (ry < 0.0f) ry = 0.0f;
	if (rx > w/2.0f) rx = w/2.0f;
	if (ry > h/2.0f) ry = h/2.0f;

	if (w != 0.0f && h != 0.0f) {
		nsvg__resetPath(p);

		if (rx < 0.00001f || ry < 0.0001f) {
			nsvg__moveTo(p, x, y);
			nsvg__lineTo(p, x+w, y);
			nsvg__lineTo(p, x+w, y+h);
			nsvg__lineTo(p, x, y+h);
		} else {
			// Rounded rectangle
			nsvg__moveTo(p, x+rx, y);
			nsvg__lineTo(p, x+w-rx, y);
			nsvg__cubicBezTo(p, x+w-rx*(1-NSVG_KAPPA90), y, x+w, y+ry*(1-NSVG_KAPPA90), x+w, y+ry);
			nsvg__lineTo(p, x+w, y+h-ry);
			nsvg__cubicBezTo(p, x+w, y+h-ry*(1-NSVG_KAPPA90), x+w-rx*(1-NSVG_KAPPA90), y+h, x+w-rx, y+h);
			nsvg__lineTo(p, x+rx, y+h);
			nsvg__cubicBezTo(p, x+rx*(1-NSVG_KAPPA90), y+h, x, y+h-ry*(1-NSVG_KAPPA90), x, y+h-ry);
			nsvg__lineTo(p, x, y+ry);
			nsvg__cubicBezTo(p, x, y+ry*(1-NSVG_KAPPA90), x+rx*(1-NSVG_KAPPA90), y, x+rx, y);
		}

		nsvg__addPath(p, 1);

		nsvg__addShape(p);
	}
}

static void nsvg__parseCircle(NSVGparser* p, const char** attr)
{
	float cx = 0.0f;
	float cy = 0.0f;
	float r = 0.0f;
	int i;

	for (i = 0; attr[i]; i += 2) {
		if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "cx") == 0) cx = nsvg__parseCoordinate(p, attr[i+1], nsvg__actualOrigX(p), nsvg__actualWidth(p));
			if (strcmp(attr[i], "cy") == 0) cy = nsvg__parseCoordinate(p, attr[i+1], nsvg__actualOrigY(p), nsvg__actualHeight(p));
			if (strcmp(attr[i], "r") == 0) r = fabsf(nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualLength(p)));
		}
	}

	if (r > 0.0f) {
		nsvg__resetPath(p);

		nsvg__moveTo(p, cx+r, cy);
		nsvg__cubicBezTo(p, cx+r, cy+r*NSVG_KAPPA90, cx+r*NSVG_KAPPA90, cy+r, cx, cy+r);
		nsvg__cubicBezTo(p, cx-r*NSVG_KAPPA90, cy+r, cx-r, cy+r*NSVG_KAPPA90, cx-r, cy);
		nsvg__cubicBezTo(p, cx-r, cy-r*NSVG_KAPPA90, cx-r*NSVG_KAPPA90, cy-r, cx, cy-r);
		nsvg__cubicBezTo(p, cx+r*NSVG_KAPPA90, cy-r, cx+r, cy-r*NSVG_KAPPA90, cx+r, cy);

		nsvg__addPath(p, 1);

		nsvg__addShape(p);
	}
}

static void nsvg__parseEllipse(NSVGparser* p, const char** attr)
{
	float cx = 0.0f;
	float cy = 0.0f;
	float rx = 0.0f;
	float ry = 0.0f;
	int i;

	for (i = 0; attr[i]; i += 2) {
		if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "cx") == 0) cx = nsvg__parseCoordinate(p, attr[i+1], nsvg__actualOrigX(p), nsvg__actualWidth(p));
			if (strcmp(attr[i], "cy") == 0) cy = nsvg__parseCoordinate(p, attr[i+1], nsvg__actualOrigY(p), nsvg__actualHeight(p));
			if (strcmp(attr[i], "rx") == 0) rx = fabsf(nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualWidth(p)));
			if (strcmp(attr[i], "ry") == 0) ry = fabsf(nsvg__parseCoordinate(p, attr[i+1], 0.0f, nsvg__actualHeight(p)));
		}
	}

	if (rx > 0.0f && ry > 0.0f) {

		nsvg__resetPath(p);

		nsvg__moveTo(p, cx+rx, cy);
		nsvg__cubicBezTo(p, cx+rx, cy+ry*NSVG_KAPPA90, cx+rx*NSVG_KAPPA90, cy+ry, cx, cy+ry);
		nsvg__cubicBezTo(p, cx-rx*NSVG_KAPPA90, cy+ry, cx-rx, cy+ry*NSVG_KAPPA90, cx-rx, cy);
		nsvg__cubicBezTo(p, cx-rx, cy-ry*NSVG_KAPPA90, cx-rx*NSVG_KAPPA90, cy-ry, cx, cy-ry);
		nsvg__cubicBezTo(p, cx+rx*NSVG_KAPPA90, cy-ry, cx+rx, cy-ry*NSVG_KAPPA90, cx+rx, cy);

		nsvg__addPath(p, 1);

		nsvg__addShape(p);
	}
}

static void nsvg__parseLine(NSVGparser* p, const char** attr)
{
	float x1 = 0.0;
	float y1 = 0.0;
	float x2 = 0.0;
	float y2 = 0.0;
	int i;

	for (i = 0; attr[i]; i += 2) {
		if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "x1") == 0) x1 = nsvg__parseCoordinate(p, attr[i + 1], nsvg__actualOrigX(p), nsvg__actualWidth(p));
			if (strcmp(attr[i], "y1") == 0) y1 = nsvg__parseCoordinate(p, attr[i + 1], nsvg__actualOrigY(p), nsvg__actualHeight(p));
			if (strcmp(attr[i], "x2") == 0) x2 = nsvg__parseCoordinate(p, attr[i + 1], nsvg__actualOrigX(p), nsvg__actualWidth(p));
			if (strcmp(attr[i], "y2") == 0) y2 = nsvg__parseCoordinate(p, attr[i + 1], nsvg__actualOrigY(p), nsvg__actualHeight(p));
		}
	}

	nsvg__resetPath(p);

	nsvg__moveTo(p, x1, y1);
	nsvg__lineTo(p, x2, y2);

	nsvg__addPath(p, 0);

	nsvg__addShape(p);
}

static void nsvg__parsePoly(NSVGparser* p, const char** attr, int closeFlag)
{
	int i;
	const char* s;
	float args[2];
	int nargs, npts = 0;
	char item[64];

	nsvg__resetPath(p);

	for (i = 0; attr[i]; i += 2) {
		if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "points") == 0) {
				s = attr[i + 1];
				nargs = 0;
				while (*s) {
					s = nsvg__getNextPathItem(s, item);
					args[nargs++] = (float)nsvg__atof(item);
					if (nargs >= 2) {
						if (npts == 0)
							nsvg__moveTo(p, args[0], args[1]);
						else
							nsvg__lineTo(p, args[0], args[1]);
						nargs = 0;
						npts++;
					}
				}
			}
		}
	}

	nsvg__addPath(p, (char)closeFlag);

	nsvg__addShape(p);
}

static void nsvg__parseSVG(NSVGparser* p, const char** attr)
{
	int i;
	for (i = 0; attr[i]; i += 2) {
		if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "width") == 0) {
				p->image->width = nsvg__parseCoordinate(p, attr[i + 1], 0.0f, 0.0f);
			} else if (strcmp(attr[i], "height") == 0) {
				p->image->height = nsvg__parseCoordinate(p, attr[i + 1], 0.0f, 0.0f);
			} else if (strcmp(attr[i], "viewBox") == 0) {
				const char *s = attr[i + 1];
				char buf[64];
				s = nsvg__parseNumber(s, buf, 64);
				p->viewMinx = nsvg__atof(buf);
				while (*s && (nsvg__isspace(*s) || *s == '%' || *s == ',')) s++;
				if (!*s) return;
				s = nsvg__parseNumber(s, buf, 64);
				p->viewMiny = nsvg__atof(buf);
				while (*s && (nsvg__isspace(*s) || *s == '%' || *s == ',')) s++;
				if (!*s) return;
				s = nsvg__parseNumber(s, buf, 64);
				p->viewWidth = nsvg__atof(buf);
				while (*s && (nsvg__isspace(*s) || *s == '%' || *s == ',')) s++;
				if (!*s) return;
				s = nsvg__parseNumber(s, buf, 64);
				p->viewHeight = nsvg__atof(buf);
			} else if (strcmp(attr[i], "preserveAspectRatio") == 0) {
				if (strstr(attr[i + 1], "none") != 0) {
					// No uniform scaling
					p->alignType = NSVG_ALIGN_NONE;
				} else {
					// Parse X align
					if (strstr(attr[i + 1], "xMin") != 0)
						p->alignX = NSVG_ALIGN_MIN;
					else if (strstr(attr[i + 1], "xMid") != 0)
						p->alignX = NSVG_ALIGN_MID;
					else if (strstr(attr[i + 1], "xMax") != 0)
						p->alignX = NSVG_ALIGN_MAX;
					// Parse X align
					if (strstr(attr[i + 1], "yMin") != 0)
						p->alignY = NSVG_ALIGN_MIN;
					else if (strstr(attr[i + 1], "yMid") != 0)
						p->alignY = NSVG_ALIGN_MID;
					else if (strstr(attr[i + 1], "yMax") != 0)
						p->alignY = NSVG_ALIGN_MAX;
					// Parse meet/slice
					p->alignType = NSVG_ALIGN_MEET;
					if (strstr(attr[i + 1], "slice") != 0)
						p->alignType = NSVG_ALIGN_SLICE;
				}
			}
		}
	}
}

static void nsvg__parseGradient(NSVGparser* p, const char** attr, signed char type)
{
	int i;
	NSVGgradientData* grad = (NSVGgradientData*)malloc(sizeof(NSVGgradientData));
	if (grad == NULL) return;
	memset(grad, 0, sizeof(NSVGgradientData));
	grad->units = NSVG_OBJECT_SPACE;
	grad->type = type;
	if (grad->type == NSVG_PAINT_LINEAR_GRADIENT) {
		grad->linear.x1 = nsvg__coord(0.0f, NSVG_UNITS_PERCENT);
		grad->linear.y1 = nsvg__coord(0.0f, NSVG_UNITS_PERCENT);
		grad->linear.x2 = nsvg__coord(100.0f, NSVG_UNITS_PERCENT);
		grad->linear.y2 = nsvg__coord(0.0f, NSVG_UNITS_PERCENT);
	} else if (grad->type == NSVG_PAINT_RADIAL_GRADIENT) {
		grad->radial.cx = nsvg__coord(50.0f, NSVG_UNITS_PERCENT);
		grad->radial.cy = nsvg__coord(50.0f, NSVG_UNITS_PERCENT);
		grad->radial.r = nsvg__coord(50.0f, NSVG_UNITS_PERCENT);
	}

	nsvg__xformIdentity(grad->xform);

	for (i = 0; attr[i]; i += 2) {
		if (strcmp(attr[i], "id") == 0) {
			strncpy(grad->id, attr[i+1], 63);
			grad->id[63] = '\0';
		} else if (!nsvg__parseAttr(p, attr[i], attr[i + 1])) {
			if (strcmp(attr[i], "gradientUnits") == 0) {
				if (strcmp(attr[i+1], "objectBoundingBox") == 0)
					grad->units = NSVG_OBJECT_SPACE;
				else
					grad->units = NSVG_USER_SPACE;
			} else if (strcmp(attr[i], "gradientTransform") == 0) {
				nsvg__parseTransform(grad->xform, attr[i + 1]);
			} else if (strcmp(attr[i], "cx") == 0) {
				grad->radial.cx = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "cy") == 0) {
				grad->radial.cy = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "r") == 0) {
				grad->radial.r = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "fx") == 0) {
				grad->radial.fx = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "fy") == 0) {
				grad->radial.fy = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "x1") == 0) {
				grad->linear.x1 = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "y1") == 0) {
				grad->linear.y1 = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "x2") == 0) {
				grad->linear.x2 = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "y2") == 0) {
				grad->linear.y2 = nsvg__parseCoordinateRaw(attr[i + 1]);
			} else if (strcmp(attr[i], "spreadMethod") == 0) {
				if (strcmp(attr[i+1], "pad") == 0)
					grad->spread = NSVG_SPREAD_PAD;
				else if (strcmp(attr[i+1], "reflect") == 0)
					grad->spread = NSVG_SPREAD_REFLECT;
				else if (strcmp(attr[i+1], "repeat") == 0)
					grad->spread = NSVG_SPREAD_REPEAT;
			} else if (strcmp(attr[i], "xlink:href") == 0) {
				const char *href = attr[i+1];
				strncpy(grad->ref, href+1, 62);
				grad->ref[62] = '\0';
			}
		}
	}

	grad->next = p->gradients;
	p->gradients = grad;
}

static void nsvg__parseGradientStop(NSVGparser* p, const char** attr)
{
	NSVGattrib* curAttr = nsvg__getAttr(p);
	NSVGgradientData* grad;
	NSVGgradientStop* stop;
	int i, idx;

	curAttr->stopOffset = 0;
	curAttr->stopColor = 0;
	curAttr->stopOpacity = 1.0f;

	for (i = 0; attr[i]; i += 2) {
		nsvg__parseAttr(p, attr[i], attr[i + 1]);
	}

	// Add stop to the last gradient.
	grad = p->gradients;
	if (grad == NULL) return;

	grad->nstops++;
	grad->stops = (NSVGgradientStop*)realloc(grad->stops, sizeof(NSVGgradientStop)*grad->nstops);
	if (grad->stops == NULL) return;

	// Insert
	idx = grad->nstops-1;
	for (i = 0; i < grad->nstops-1; i++) {
		if (curAttr->stopOffset < grad->stops[i].offset) {
			idx = i;
			break;
		}
	}
	if (idx != grad->nstops-1) {
		for (i = grad->nstops-1; i > idx; i--)
			grad->stops[i] = grad->stops[i-1];
	}

	stop = &grad->stops[idx];
	stop->color = curAttr->stopColor;
	stop->color |= (unsigned int)(curAttr->stopOpacity*255) << 24;
	stop->offset = curAttr->stopOffset;
}

static void nsvg__startElement(void* ud, const char* el, const char** attr)
{
	NSVGparser* p = (NSVGparser*)ud;

	if (p->defsFlag) {
		// Skip everything but gradients in defs
		if (strcmp(el, "linearGradient") == 0) {
			nsvg__parseGradient(p, attr, NSVG_PAINT_LINEAR_GRADIENT);
		} else if (strcmp(el, "radialGradient") == 0) {
			nsvg__parseGradient(p, attr, NSVG_PAINT_RADIAL_GRADIENT);
		} else if (strcmp(el, "stop") == 0) {
			nsvg__parseGradientStop(p, attr);
		}
		return;
	}

	if (strcmp(el, "g") == 0) {
		nsvg__pushAttr(p);
		nsvg__parseAttribs(p, attr);
	} else if (strcmp(el, "path") == 0) {
		if (p->pathFlag)	// Do not allow nested paths.
			return;
		nsvg__pushAttr(p);
		nsvg__parsePath(p, attr);
		nsvg__popAttr(p);
	} else if (strcmp(el, "rect") == 0) {
		nsvg__pushAttr(p);
		nsvg__parseRect(p, attr);
		nsvg__popAttr(p);
	} else if (strcmp(el, "circle") == 0) {
		nsvg__pushAttr(p);
		nsvg__parseCircle(p, attr);
		nsvg__popAttr(p);
	} else if (strcmp(el, "ellipse") == 0) {
		nsvg__pushAttr(p);
		nsvg__parseEllipse(p, attr);
		nsvg__popAttr(p);
	} else if (strcmp(el, "line") == 0)  {
		nsvg__pushAttr(p);
		nsvg__parseLine(p, attr);
		nsvg__popAttr(p);
	} else if (strcmp(el, "polyline") == 0)  {
		nsvg__pushAttr(p);
		nsvg__parsePoly(p, attr, 0);
		nsvg__popAttr(p);
	} else if (strcmp(el, "polygon") == 0)  {
		nsvg__pushAttr(p);
		nsvg__parsePoly(p, attr, 1);
		nsvg__popAttr(p);
	} else  if (strcmp(el, "linearGradient") == 0) {
		nsvg__parseGradient(p, attr, NSVG_PAINT_LINEAR_GRADIENT);
	} else if (strcmp(el, "radialGradient") == 0) {
		nsvg__parseGradient(p, attr, NSVG_PAINT_RADIAL_GRADIENT);
	} else if (strcmp(el, "stop") == 0) {
		nsvg__parseGradientStop(p, attr);
	} else if (strcmp(el, "defs") == 0) {
		p->defsFlag = 1;
	} else if (strcmp(el, "svg") == 0) {
		nsvg__parseSVG(p, attr);
	}
}

static void nsvg__endElement(void* ud, const char* el)
{
	NSVGparser* p = (NSVGparser*)ud;

	if (strcmp(el, "g") == 0) {
		nsvg__popAttr(p);
	} else if (strcmp(el, "path") == 0) {
		p->pathFlag = 0;
	} else if (strcmp(el, "defs") == 0) {
		p->defsFlag = 0;
	}
}

static void nsvg__content(void* ud, const char* s)
{
	NSVG_NOTUSED(ud);
	NSVG_NOTUSED(s);
	// empty
}

static void nsvg__imageBounds(NSVGparser* p, float* bounds)
{
	NSVGshape* shape;
	shape = p->image->shapes;
	if (shape == NULL) {
		bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0.0;
		return;
	}
	bounds[0] = shape->bounds[0];
	bounds[1] = shape->bounds[1];
	bounds[2] = shape->bounds[2];
	bounds[3] = shape->bounds[3];
	for (shape = shape->next; shape != NULL; shape = shape->next) {
		bounds[0] = nsvg__minf(bounds[0], shape->bounds[0]);
		bounds[1] = nsvg__minf(bounds[1], shape->bounds[1]);
		bounds[2] = nsvg__maxf(bounds[2], shape->bounds[2]);
		bounds[3] = nsvg__maxf(bounds[3], shape->bounds[3]);
	}
}

static float nsvg__viewAlign(float content, float container, int type)
{
	if (type == NSVG_ALIGN_MIN)
		return 0;
	else if (type == NSVG_ALIGN_MAX)
		return container - content;
	// mid
	return (container - content) * 0.5f;
}

static void nsvg__scaleGradient(NSVGgradient* grad, float tx, float ty, float sx, float sy)
{
	float t[6];
	nsvg__xformSetTranslation(t, tx, ty);
	nsvg__xformMultiply (grad->xform, t);

	nsvg__xformSetScale(t, sx, sy);
	nsvg__xformMultiply (grad->xform, t);
}

static void nsvg__scaleToViewbox(NSVGparser* p, const char* units)
{
	NSVGshape* shape;
	NSVGpath* path;
	float tx, ty, sx, sy, us, bounds[4], t[6], avgs;
	int i;
	float* pt;

	// Guess image size if not set completely.
	nsvg__imageBounds(p, bounds);

	if (p->viewWidth == 0) {
		if (p->image->width > 0) {
			p->viewWidth = p->image->width;
		} else {
			p->viewMinx = bounds[0];
			p->viewWidth = bounds[2] - bounds[0];
		}
	}
	if (p->viewHeight == 0) {
		if (p->image->height > 0) {
			p->viewHeight = p->image->height;
		} else {
			p->viewMiny = bounds[1];
			p->viewHeight = bounds[3] - bounds[1];
		}
	}
	if (p->image->width == 0)
		p->image->width = p->viewWidth;
	if (p->image->height == 0)
		p->image->height = p->viewHeight;

	tx = -p->viewMinx;
	ty = -p->viewMiny;
	sx = p->viewWidth > 0 ? p->image->width / p->viewWidth : 0;
	sy = p->viewHeight > 0 ? p->image->height / p->viewHeight : 0;
	// Unit scaling
	us = 1.0f / nsvg__convertToPixels(p, nsvg__coord(1.0f, nsvg__parseUnits(units)), 0.0f, 1.0f);

	// Fix aspect ratio
	if (p->alignType == NSVG_ALIGN_MEET) {
		// fit whole image into viewbox
		sx = sy = nsvg__minf(sx, sy);
		tx += nsvg__viewAlign(p->viewWidth*sx, p->image->width, p->alignX) / sx;
		ty += nsvg__viewAlign(p->viewHeight*sy, p->image->height, p->alignY) / sy;
	} else if (p->alignType == NSVG_ALIGN_SLICE) {
		// fill whole viewbox with image
		sx = sy = nsvg__maxf(sx, sy);
		tx += nsvg__viewAlign(p->viewWidth*sx, p->image->width, p->alignX) / sx;
		ty += nsvg__viewAlign(p->viewHeight*sy, p->image->height, p->alignY) / sy;
	}

	// Transform
	sx *= us;
	sy *= us;
	avgs = (sx+sy) / 2.0f;
	for (shape = p->image->shapes; shape != NULL; shape = shape->next) {
		shape->bounds[0] = (shape->bounds[0] + tx) * sx;
		shape->bounds[1] = (shape->bounds[1] + ty) * sy;
		shape->bounds[2] = (shape->bounds[2] + tx) * sx;
		shape->bounds[3] = (shape->bounds[3] + ty) * sy;
		for (path = shape->paths; path != NULL; path = path->next) {
			path->bounds[0] = (path->bounds[0] + tx) * sx;
			path->bounds[1] = (path->bounds[1] + ty) * sy;
			path->bounds[2] = (path->bounds[2] + tx) * sx;
			path->bounds[3] = (path->bounds[3] + ty) * sy;
			for (i =0; i < path->npts; i++) {
				pt = &path->pts[i*2];
				pt[0] = (pt[0] + tx) * sx;
				pt[1] = (pt[1] + ty) * sy;
			}
		}

		if (shape->fill.type == NSVG_PAINT_LINEAR_GRADIENT || shape->fill.type == NSVG_PAINT_RADIAL_GRADIENT) {
			nsvg__scaleGradient(shape->fill.gradient, tx,ty, sx,sy);
			memcpy(t, shape->fill.gradient->xform, sizeof(float)*6);
			nsvg__xformInverse(shape->fill.gradient->xform, t);
		}
		if (shape->stroke.type == NSVG_PAINT_LINEAR_GRADIENT || shape->stroke.type == NSVG_PAINT_RADIAL_GRADIENT) {
			nsvg__scaleGradient(shape->stroke.gradient, tx,ty, sx,sy);
			memcpy(t, shape->stroke.gradient->xform, sizeof(float)*6);
			nsvg__xformInverse(shape->stroke.gradient->xform, t);
		}

		shape->strokeWidth *= avgs;
		shape->strokeDashOffset *= avgs;
		for (i = 0; i < shape->strokeDashCount; i++)
			shape->strokeDashArray[i] *= avgs;
	}
}

static void nsvg__createGradients(NSVGparser* p)
{
	NSVGshape* shape;

	for (shape = p->image->shapes; shape != NULL; shape = shape->next) {
		if (shape->fill.type == NSVG_PAINT_UNDEF) {
			if (shape->fillGradient[0] != '\0') {
				float inv[6], localBounds[4];
				nsvg__xformInverse(inv, shape->xform);
				nsvg__getLocalBounds(localBounds, shape, inv);
				shape->fill.gradient = nsvg__createGradient(p, shape->fillGradient, localBounds, shape->xform, &shape->fill.type);
			}
			if (shape->fill.type == NSVG_PAINT_UNDEF) {
				shape->fill.type = NSVG_PAINT_NONE;
			}
		}
		if (shape->stroke.type == NSVG_PAINT_UNDEF) {
			if (shape->strokeGradient[0] != '\0') {
				float inv[6], localBounds[4];
				nsvg__xformInverse(inv, shape->xform);
				nsvg__getLocalBounds(localBounds, shape, inv);
				shape->stroke.gradient = nsvg__createGradient(p, shape->strokeGradient, localBounds, shape->xform, &shape->stroke.type);
			}
			if (shape->stroke.type == NSVG_PAINT_UNDEF) {
				shape->stroke.type = NSVG_PAINT_NONE;
			}
		}
	}
}

NSVGimage* nsvgParse(char* input, const char* units, float dpi)
{
	NSVGparser* p;
	NSVGimage* ret = 0;

	p = nsvg__createParser();
	if (p == NULL) {
		return NULL;
	}
	p->dpi = dpi;

	nsvg__parseXML(input, nsvg__startElement, nsvg__endElement, nsvg__content, p);

	// Create gradients after all definitions have been parsed
	nsvg__createGradients(p);

	// Scale to viewBox
	nsvg__scaleToViewbox(p, units);

	ret = p->image;
	p->image = NULL;

	nsvg__deleteParser(p);

	return ret;
}

NSVGimage* nsvgParseFromFile(const char* filename, const char* units, float dpi)
{
	FILE* fp = NULL;
	size_t size;
	char* data = NULL;
	NSVGimage* image = NULL;

	fp = fopen(filename, "rb");
	if (!fp) goto error;
	fseek(fp, 0, SEEK_END);
	size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	data = (char*)malloc(size+1);
	if (data == NULL) goto error;
	if (fread(data, 1, size, fp) != size) goto error;
	data[size] = '\0';	// Must be null terminated.
	fclose(fp);
	image = nsvgParse(data, units, dpi);
	free(data);

	return image;

error:
	if (fp) fclose(fp);
	if (data) free(data);
	if (image) nsvgDelete(image);
	return NULL;
}

NSVGpath* nsvgDuplicatePath(NSVGpath* p)
{
    NSVGpath* res = NULL;

    if (p == NULL)
        return NULL;

    res = (NSVGpath*)malloc(sizeof(NSVGpath));
    if (res == NULL) goto error;
    memset(res, 0, sizeof(NSVGpath));

    res->pts = (float*)malloc(p->npts*2*sizeof(float));
    if (res->pts == NULL) goto error;
    memcpy(res->pts, p->pts, p->npts * sizeof(float) * 2);
    res->npts = p->npts;

    memcpy(res->bounds, p->bounds, sizeof(p->bounds));

    res->closed = p->closed;

    return res;

error:
    if (res != NULL) {
        free(res->pts);
        free(res);
    }
    return NULL;
}

void nsvgDelete(NSVGimage* image)
{
	NSVGshape *snext, *shape;
	if (image == NULL) return;
	shape = image->shapes;
	while (shape != NULL) {
		snext = shape->next;
		nsvg__deletePaths(shape->paths);
		nsvg__deletePaint(&shape->fill);
		nsvg__deletePaint(&shape->stroke);
		free(shape);
		shape = snext;
	}
	free(image);
}

#endif // NANOSVG_IMPLEMENTATION

#endif // NANOSVG_H

/* ---- inlined: 3rd-party/nanosvg/src/nanosvgrast.h ----
 * [amalgamation] Preamble from upstream nanosvgrast.c, then the header
 * verbatim (except `#include "nanosvg.h"`, already included above)
 * with NANOSVGRAST_IMPLEMENTATION defined. */

#include <stdlib.h>
#include <string.h>
#define NANOSVGRAST_IMPLEMENTATION

/*
 * Copyright (c) 2013-14 Mikko Mononen memon@inside.org
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 * claim that you wrote the original software. If you use this software
 * in a product, an acknowledgment in the product documentation would be
 * appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 * misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 *
 * The polygon rasterization is heavily based on stb_truetype rasterizer
 * by Sean Barrett - http://nothings.org/
 *
 */

#ifndef NANOSVGRAST_H
#define NANOSVGRAST_H


#ifndef NANOSVGRAST_CPLUSPLUS
#ifdef __cplusplus
extern "C" {
#endif
#endif

typedef struct NSVGrasterizer NSVGrasterizer;

/* Example Usage:
	// Load SVG
	NSVGimage* image;
	image = nsvgParseFromFile("test.svg", "px", 96);

	// Create rasterizer (can be used to render multiple images).
	struct NSVGrasterizer* rast = nsvgCreateRasterizer();
	// Allocate memory for image
	unsigned char* img = malloc(w*h*4);
	// Rasterize
	nsvgRasterize(rast, image, 0,0,1, img, w, h, w*4);
*/

// Allocated rasterizer context.
NSVGrasterizer* nsvgCreateRasterizer(void);

// Rasterizes SVG image, returns RGBA image (non-premultiplied alpha)
//   r - pointer to rasterizer context
//   image - pointer to image to rasterize
//   tx,ty - image offset (applied after scaling)
//   scale - image scale
//   dst - pointer to destination image data, 4 bytes per pixel (RGBA)
//   w - width of the image to render
//   h - height of the image to render
//   stride - number of bytes per scaleline in the destination buffer
void nsvgRasterize(NSVGrasterizer* r,
				   NSVGimage* image, float tx, float ty, float scale,
				   unsigned char* dst, int w, int h, int stride);

// Deletes rasterizer context.
void nsvgDeleteRasterizer(NSVGrasterizer*);


#ifndef NANOSVGRAST_CPLUSPLUS
#ifdef __cplusplus
}
#endif
#endif

#ifdef NANOSVGRAST_IMPLEMENTATION

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define NSVG__SUBSAMPLES	5
#define NSVG__FIXSHIFT		10
#define NSVG__FIX			(1 << NSVG__FIXSHIFT)
#define NSVG__FIXMASK		(NSVG__FIX-1)
#define NSVG__MEMPAGE_SIZE	1024

typedef struct NSVGedge {
	float x0,y0, x1,y1;
	int dir;
	struct NSVGedge* next;
} NSVGedge;

typedef struct NSVGpoint {
	float x, y;
	float dx, dy;
	float len;
	float dmx, dmy;
	unsigned char flags;
} NSVGpoint;

typedef struct NSVGactiveEdge {
	int x,dx;
	float ey;
	int dir;
	struct NSVGactiveEdge *next;
} NSVGactiveEdge;

typedef struct NSVGmemPage {
	unsigned char mem[NSVG__MEMPAGE_SIZE];
	int size;
	struct NSVGmemPage* next;
} NSVGmemPage;

typedef struct NSVGcachedPaint {
	signed char type;
	char spread;
	float xform[6];
	unsigned int colors[256];
} NSVGcachedPaint;

struct NSVGrasterizer
{
	float px, py;

	float tessTol;
	float distTol;

	NSVGedge* edges;
	int nedges;
	int cedges;

	NSVGpoint* points;
	int npoints;
	int cpoints;

	NSVGpoint* points2;
	int npoints2;
	int cpoints2;

	NSVGactiveEdge* freelist;
	NSVGmemPage* pages;
	NSVGmemPage* curpage;

	unsigned char* scanline;
	int cscanline;

	unsigned char* bitmap;
	int width, height, stride;
};

NSVGrasterizer* nsvgCreateRasterizer(void)
{
	NSVGrasterizer* r = (NSVGrasterizer*)malloc(sizeof(NSVGrasterizer));
	if (r == NULL) goto error;
	memset(r, 0, sizeof(NSVGrasterizer));

	r->tessTol = 0.25f;
	r->distTol = 0.01f;

	return r;

error:
	nsvgDeleteRasterizer(r);
	return NULL;
}

void nsvgDeleteRasterizer(NSVGrasterizer* r)
{
	NSVGmemPage* p;

	if (r == NULL) return;

	p = r->pages;
	while (p != NULL) {
		NSVGmemPage* next = p->next;
		free(p);
		p = next;
	}

	if (r->edges) free(r->edges);
	if (r->points) free(r->points);
	if (r->points2) free(r->points2);
	if (r->scanline) free(r->scanline);

	free(r);
}

static NSVGmemPage* nsvg__nextPage(NSVGrasterizer* r, NSVGmemPage* cur)
{
	NSVGmemPage *newp;

	// If using existing chain, return the next page in chain
	if (cur != NULL && cur->next != NULL) {
		return cur->next;
	}

	// Alloc new page
	newp = (NSVGmemPage*)malloc(sizeof(NSVGmemPage));
	if (newp == NULL) return NULL;
	memset(newp, 0, sizeof(NSVGmemPage));

	// Add to linked list
	if (cur != NULL)
		cur->next = newp;
	else
		r->pages = newp;

	return newp;
}

static void nsvg__resetPool(NSVGrasterizer* r)
{
	NSVGmemPage* p = r->pages;
	while (p != NULL) {
		p->size = 0;
		p = p->next;
	}
	r->curpage = r->pages;
}

static unsigned char* nsvg__alloc(NSVGrasterizer* r, int size)
{
	unsigned char* buf;
	if (size > NSVG__MEMPAGE_SIZE) return NULL;
	if (r->curpage == NULL || r->curpage->size+size > NSVG__MEMPAGE_SIZE) {
		r->curpage = nsvg__nextPage(r, r->curpage);
	}
	buf = &r->curpage->mem[r->curpage->size];
	r->curpage->size += size;
	return buf;
}

static int nsvg__ptEquals(float x1, float y1, float x2, float y2, float tol)
{
	float dx = x2 - x1;
	float dy = y2 - y1;
	return dx*dx + dy*dy < tol*tol;
}

static void nsvg__addPathPoint(NSVGrasterizer* r, float x, float y, int flags)
{
	NSVGpoint* pt;

	if (r->npoints > 0) {
		pt = &r->points[r->npoints-1];
		if (nsvg__ptEquals(pt->x,pt->y, x,y, r->distTol)) {
			pt->flags = (unsigned char)(pt->flags | flags);
			return;
		}
	}

	if (r->npoints+1 > r->cpoints) {
		r->cpoints = r->cpoints > 0 ? r->cpoints * 2 : 64;
		r->points = (NSVGpoint*)realloc(r->points, sizeof(NSVGpoint) * r->cpoints);
		if (r->points == NULL) return;
	}

	pt = &r->points[r->npoints];
	pt->x = x;
	pt->y = y;
	pt->flags = (unsigned char)flags;
	r->npoints++;
}

static void nsvg__appendPathPoint(NSVGrasterizer* r, NSVGpoint pt)
{
	if (r->npoints+1 > r->cpoints) {
		r->cpoints = r->cpoints > 0 ? r->cpoints * 2 : 64;
		r->points = (NSVGpoint*)realloc(r->points, sizeof(NSVGpoint) * r->cpoints);
		if (r->points == NULL) return;
	}
	r->points[r->npoints] = pt;
	r->npoints++;
}

static void nsvg__duplicatePoints(NSVGrasterizer* r)
{
	if (r->npoints > r->cpoints2) {
		r->cpoints2 = r->npoints;
		r->points2 = (NSVGpoint*)realloc(r->points2, sizeof(NSVGpoint) * r->cpoints2);
		if (r->points2 == NULL) return;
	}

	memcpy(r->points2, r->points, sizeof(NSVGpoint) * r->npoints);
	r->npoints2 = r->npoints;
}

static void nsvg__addEdge(NSVGrasterizer* r, float x0, float y0, float x1, float y1)
{
	NSVGedge* e;

	// Skip horizontal edges
	if (y0 == y1)
		return;

	if (r->nedges+1 > r->cedges) {
		r->cedges = r->cedges > 0 ? r->cedges * 2 : 64;
		r->edges = (NSVGedge*)realloc(r->edges, sizeof(NSVGedge) * r->cedges);
		if (r->edges == NULL) return;
	}

	e = &r->edges[r->nedges];
	r->nedges++;

	if (y0 < y1) {
		e->x0 = x0;
		e->y0 = y0;
		e->x1 = x1;
		e->y1 = y1;
		e->dir = 1;
	} else {
		e->x0 = x1;
		e->y0 = y1;
		e->x1 = x0;
		e->y1 = y0;
		e->dir = -1;
	}
}

static float nsvg__normalize(float *x, float* y)
{
	float d = sqrtf((*x)*(*x) + (*y)*(*y));
	if (d > 1e-6f) {
		float id = 1.0f / d;
		*x *= id;
		*y *= id;
	}
	return d;
}

static float nsvg__absf(float x) { return x < 0 ? -x : x; }
static float nsvg__roundf(float x) { return (x >= 0) ? floorf(x + 0.5) : ceilf(x - 0.5); }

static void nsvg__flattenCubicBez(NSVGrasterizer* r,
								  float x1, float y1, float x2, float y2,
								  float x3, float y3, float x4, float y4,
								  int level, int type)
{
	float x12,y12,x23,y23,x34,y34,x123,y123,x234,y234,x1234,y1234;
	float dx,dy,d2,d3;

	if (level > 10) return;

	x12 = (x1+x2)*0.5f;
	y12 = (y1+y2)*0.5f;
	x23 = (x2+x3)*0.5f;
	y23 = (y2+y3)*0.5f;
	x34 = (x3+x4)*0.5f;
	y34 = (y3+y4)*0.5f;
	x123 = (x12+x23)*0.5f;
	y123 = (y12+y23)*0.5f;

	dx = x4 - x1;
	dy = y4 - y1;
	d2 = nsvg__absf((x2 - x4) * dy - (y2 - y4) * dx);
	d3 = nsvg__absf((x3 - x4) * dy - (y3 - y4) * dx);

	if ((d2 + d3)*(d2 + d3) < r->tessTol * (dx*dx + dy*dy)) {
		nsvg__addPathPoint(r, x4, y4, type);
		return;
	}

	x234 = (x23+x34)*0.5f;
	y234 = (y23+y34)*0.5f;
	x1234 = (x123+x234)*0.5f;
	y1234 = (y123+y234)*0.5f;

	nsvg__flattenCubicBez(r, x1,y1, x12,y12, x123,y123, x1234,y1234, level+1, 0);
	nsvg__flattenCubicBez(r, x1234,y1234, x234,y234, x34,y34, x4,y4, level+1, type);
}

static void nsvg__flattenShape(NSVGrasterizer* r, NSVGshape* shape, float scale)
{
	int i, j;
	NSVGpath* path;

	for (path = shape->paths; path != NULL; path = path->next) {
		r->npoints = 0;
		// Flatten path
		nsvg__addPathPoint(r, path->pts[0]*scale, path->pts[1]*scale, 0);
		for (i = 0; i < path->npts-1; i += 3) {
			float* p = &path->pts[i*2];
			nsvg__flattenCubicBez(r, p[0]*scale,p[1]*scale, p[2]*scale,p[3]*scale, p[4]*scale,p[5]*scale, p[6]*scale,p[7]*scale, 0, 0);
		}
		// Close path
		nsvg__addPathPoint(r, path->pts[0]*scale, path->pts[1]*scale, 0);
		// Build edges
		for (i = 0, j = r->npoints-1; i < r->npoints; j = i++)
			nsvg__addEdge(r, r->points[j].x, r->points[j].y, r->points[i].x, r->points[i].y);
	}
}

enum NSVGpointFlags
{
	NSVG_PT_CORNER = 0x01,
	NSVG_PT_BEVEL = 0x02,
	NSVG_PT_LEFT = 0x04
};

static void nsvg__initClosed(NSVGpoint* left, NSVGpoint* right, NSVGpoint* p0, NSVGpoint* p1, float lineWidth)
{
	float w = lineWidth * 0.5f;
	float dx = p1->x - p0->x;
	float dy = p1->y - p0->y;
	float len = nsvg__normalize(&dx, &dy);
	float px = p0->x + dx*len*0.5f, py = p0->y + dy*len*0.5f;
	float dlx = dy, dly = -dx;
	float lx = px - dlx*w, ly = py - dly*w;
	float rx = px + dlx*w, ry = py + dly*w;
	left->x = lx; left->y = ly;
	right->x = rx; right->y = ry;
}

static void nsvg__buttCap(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p, float dx, float dy, float lineWidth, int connect)
{
	float w = lineWidth * 0.5f;
	float px = p->x, py = p->y;
	float dlx = dy, dly = -dx;
	float lx = px - dlx*w, ly = py - dly*w;
	float rx = px + dlx*w, ry = py + dly*w;

	nsvg__addEdge(r, lx, ly, rx, ry);

	if (connect) {
		nsvg__addEdge(r, left->x, left->y, lx, ly);
		nsvg__addEdge(r, rx, ry, right->x, right->y);
	}
	left->x = lx; left->y = ly;
	right->x = rx; right->y = ry;
}

static void nsvg__squareCap(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p, float dx, float dy, float lineWidth, int connect)
{
	float w = lineWidth * 0.5f;
	float px = p->x - dx*w, py = p->y - dy*w;
	float dlx = dy, dly = -dx;
	float lx = px - dlx*w, ly = py - dly*w;
	float rx = px + dlx*w, ry = py + dly*w;

	nsvg__addEdge(r, lx, ly, rx, ry);

	if (connect) {
		nsvg__addEdge(r, left->x, left->y, lx, ly);
		nsvg__addEdge(r, rx, ry, right->x, right->y);
	}
	left->x = lx; left->y = ly;
	right->x = rx; right->y = ry;
}

#ifndef NSVG_PI
#define NSVG_PI (3.14159265358979323846264338327f)
#endif

static void nsvg__roundCap(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p, float dx, float dy, float lineWidth, int ncap, int connect)
{
	int i;
	float w = lineWidth * 0.5f;
	float px = p->x, py = p->y;
	float dlx = dy, dly = -dx;
	float lx = 0, ly = 0, rx = 0, ry = 0, prevx = 0, prevy = 0;

	for (i = 0; i < ncap; i++) {
		float a = (float)i/(float)(ncap-1)*NSVG_PI;
		float ax = cosf(a) * w, ay = sinf(a) * w;
		float x = px - dlx*ax - dx*ay;
		float y = py - dly*ax - dy*ay;

		if (i > 0)
			nsvg__addEdge(r, prevx, prevy, x, y);

		prevx = x;
		prevy = y;

		if (i == 0) {
			lx = x; ly = y;
		} else if (i == ncap-1) {
			rx = x; ry = y;
		}
	}

	if (connect) {
		nsvg__addEdge(r, left->x, left->y, lx, ly);
		nsvg__addEdge(r, rx, ry, right->x, right->y);
	}

	left->x = lx; left->y = ly;
	right->x = rx; right->y = ry;
}

static void nsvg__bevelJoin(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p0, NSVGpoint* p1, float lineWidth)
{
	float w = lineWidth * 0.5f;
	float dlx0 = p0->dy, dly0 = -p0->dx;
	float dlx1 = p1->dy, dly1 = -p1->dx;
	float lx0 = p1->x - (dlx0 * w), ly0 = p1->y - (dly0 * w);
	float rx0 = p1->x + (dlx0 * w), ry0 = p1->y + (dly0 * w);
	float lx1 = p1->x - (dlx1 * w), ly1 = p1->y - (dly1 * w);
	float rx1 = p1->x + (dlx1 * w), ry1 = p1->y + (dly1 * w);

	nsvg__addEdge(r, lx0, ly0, left->x, left->y);
	nsvg__addEdge(r, lx1, ly1, lx0, ly0);

	nsvg__addEdge(r, right->x, right->y, rx0, ry0);
	nsvg__addEdge(r, rx0, ry0, rx1, ry1);

	left->x = lx1; left->y = ly1;
	right->x = rx1; right->y = ry1;
}

static void nsvg__miterJoin(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p0, NSVGpoint* p1, float lineWidth)
{
	float w = lineWidth * 0.5f;
	float dlx0 = p0->dy, dly0 = -p0->dx;
	float dlx1 = p1->dy, dly1 = -p1->dx;
	float lx0, rx0, lx1, rx1;
	float ly0, ry0, ly1, ry1;

	if (p1->flags & NSVG_PT_LEFT) {
		lx0 = lx1 = p1->x - p1->dmx * w;
		ly0 = ly1 = p1->y - p1->dmy * w;
		nsvg__addEdge(r, lx1, ly1, left->x, left->y);

		rx0 = p1->x + (dlx0 * w);
		ry0 = p1->y + (dly0 * w);
		rx1 = p1->x + (dlx1 * w);
		ry1 = p1->y + (dly1 * w);
		nsvg__addEdge(r, right->x, right->y, rx0, ry0);
		nsvg__addEdge(r, rx0, ry0, rx1, ry1);
	} else {
		lx0 = p1->x - (dlx0 * w);
		ly0 = p1->y - (dly0 * w);
		lx1 = p1->x - (dlx1 * w);
		ly1 = p1->y - (dly1 * w);
		nsvg__addEdge(r, lx0, ly0, left->x, left->y);
		nsvg__addEdge(r, lx1, ly1, lx0, ly0);

		rx0 = rx1 = p1->x + p1->dmx * w;
		ry0 = ry1 = p1->y + p1->dmy * w;
		nsvg__addEdge(r, right->x, right->y, rx1, ry1);
	}

	left->x = lx1; left->y = ly1;
	right->x = rx1; right->y = ry1;
}

static void nsvg__roundJoin(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p0, NSVGpoint* p1, float lineWidth, int ncap)
{
	int i, n;
	float w = lineWidth * 0.5f;
	float dlx0 = p0->dy, dly0 = -p0->dx;
	float dlx1 = p1->dy, dly1 = -p1->dx;
	float a0 = atan2f(dly0, dlx0);
	float a1 = atan2f(dly1, dlx1);
	float da = a1 - a0;
	float lx, ly, rx, ry;

	if (da < NSVG_PI) da += NSVG_PI*2;
	if (da > NSVG_PI) da -= NSVG_PI*2;

	n = (int)ceilf((nsvg__absf(da) / NSVG_PI) * (float)ncap);
	if (n < 2) n = 2;
	if (n > ncap) n = ncap;

	lx = left->x;
	ly = left->y;
	rx = right->x;
	ry = right->y;

	for (i = 0; i < n; i++) {
		float u = (float)i/(float)(n-1);
		float a = a0 + u*da;
		float ax = cosf(a) * w, ay = sinf(a) * w;
		float lx1 = p1->x - ax, ly1 = p1->y - ay;
		float rx1 = p1->x + ax, ry1 = p1->y + ay;

		nsvg__addEdge(r, lx1, ly1, lx, ly);
		nsvg__addEdge(r, rx, ry, rx1, ry1);

		lx = lx1; ly = ly1;
		rx = rx1; ry = ry1;
	}

	left->x = lx; left->y = ly;
	right->x = rx; right->y = ry;
}

static void nsvg__straightJoin(NSVGrasterizer* r, NSVGpoint* left, NSVGpoint* right, NSVGpoint* p1, float lineWidth)
{
	float w = lineWidth * 0.5f;
	float lx = p1->x - (p1->dmx * w), ly = p1->y - (p1->dmy * w);
	float rx = p1->x + (p1->dmx * w), ry = p1->y + (p1->dmy * w);

	nsvg__addEdge(r, lx, ly, left->x, left->y);
	nsvg__addEdge(r, right->x, right->y, rx, ry);

	left->x = lx; left->y = ly;
	right->x = rx; right->y = ry;
}

static int nsvg__curveDivs(float r, float arc, float tol)
{
	float da = acosf(r / (r + tol)) * 2.0f;
	int divs = (int)ceilf(arc / da);
	if (divs < 2) divs = 2;
	return divs;
}

static void nsvg__expandStroke(NSVGrasterizer* r, NSVGpoint* points, int npoints, int closed, int lineJoin, int lineCap, float lineWidth)
{
	int ncap = nsvg__curveDivs(lineWidth*0.5f, NSVG_PI, r->tessTol);	// Calculate divisions per half circle.
	NSVGpoint left = {0,0,0,0,0,0,0,0}, right = {0,0,0,0,0,0,0,0}, firstLeft = {0,0,0,0,0,0,0,0}, firstRight = {0,0,0,0,0,0,0,0};
	NSVGpoint* p0, *p1;
	int j, s, e;

	// Build stroke edges
	if (closed) {
		// Looping
		p0 = &points[npoints-1];
		p1 = &points[0];
		s = 0;
		e = npoints;
	} else {
		// Add cap
		p0 = &points[0];
		p1 = &points[1];
		s = 1;
		e = npoints-1;
	}

	if (closed) {
		nsvg__initClosed(&left, &right, p0, p1, lineWidth);
		firstLeft = left;
		firstRight = right;
	} else {
		// Add cap
		float dx = p1->x - p0->x;
		float dy = p1->y - p0->y;
		nsvg__normalize(&dx, &dy);
		if (lineCap == NSVG_CAP_BUTT)
			nsvg__buttCap(r, &left, &right, p0, dx, dy, lineWidth, 0);
		else if (lineCap == NSVG_CAP_SQUARE)
			nsvg__squareCap(r, &left, &right, p0, dx, dy, lineWidth, 0);
		else if (lineCap == NSVG_CAP_ROUND)
			nsvg__roundCap(r, &left, &right, p0, dx, dy, lineWidth, ncap, 0);
	}

	for (j = s; j < e; ++j) {
		if (p1->flags & NSVG_PT_CORNER) {
			if (lineJoin == NSVG_JOIN_ROUND)
				nsvg__roundJoin(r, &left, &right, p0, p1, lineWidth, ncap);
			else if (lineJoin == NSVG_JOIN_BEVEL || (p1->flags & NSVG_PT_BEVEL))
				nsvg__bevelJoin(r, &left, &right, p0, p1, lineWidth);
			else
				nsvg__miterJoin(r, &left, &right, p0, p1, lineWidth);
		} else {
			nsvg__straightJoin(r, &left, &right, p1, lineWidth);
		}
		p0 = p1++;
	}

	if (closed) {
		// Loop it
		nsvg__addEdge(r, firstLeft.x, firstLeft.y, left.x, left.y);
		nsvg__addEdge(r, right.x, right.y, firstRight.x, firstRight.y);
	} else {
		// Add cap
		float dx = p1->x - p0->x;
		float dy = p1->y - p0->y;
		nsvg__normalize(&dx, &dy);
		if (lineCap == NSVG_CAP_BUTT)
			nsvg__buttCap(r, &right, &left, p1, -dx, -dy, lineWidth, 1);
		else if (lineCap == NSVG_CAP_SQUARE)
			nsvg__squareCap(r, &right, &left, p1, -dx, -dy, lineWidth, 1);
		else if (lineCap == NSVG_CAP_ROUND)
			nsvg__roundCap(r, &right, &left, p1, -dx, -dy, lineWidth, ncap, 1);
	}
}

static void nsvg__prepareStroke(NSVGrasterizer* r, float miterLimit, int lineJoin)
{
	int i, j;
	NSVGpoint* p0, *p1;

	p0 = &r->points[r->npoints-1];
	p1 = &r->points[0];
	for (i = 0; i < r->npoints; i++) {
		// Calculate segment direction and length
		p0->dx = p1->x - p0->x;
		p0->dy = p1->y - p0->y;
		p0->len = nsvg__normalize(&p0->dx, &p0->dy);
		// Advance
		p0 = p1++;
	}

	// calculate joins
	p0 = &r->points[r->npoints-1];
	p1 = &r->points[0];
	for (j = 0; j < r->npoints; j++) {
		float dlx0, dly0, dlx1, dly1, dmr2, cross;
		dlx0 = p0->dy;
		dly0 = -p0->dx;
		dlx1 = p1->dy;
		dly1 = -p1->dx;
		// Calculate extrusions
		p1->dmx = (dlx0 + dlx1) * 0.5f;
		p1->dmy = (dly0 + dly1) * 0.5f;
		dmr2 = p1->dmx*p1->dmx + p1->dmy*p1->dmy;
		if (dmr2 > 0.000001f) {
			float s2 = 1.0f / dmr2;
			if (s2 > 600.0f) {
				s2 = 600.0f;
			}
			p1->dmx *= s2;
			p1->dmy *= s2;
		}

		// Clear flags, but keep the corner.
		p1->flags = (p1->flags & NSVG_PT_CORNER) ? NSVG_PT_CORNER : 0;

		// Keep track of left turns.
		cross = p1->dx * p0->dy - p0->dx * p1->dy;
		if (cross > 0.0f)
			p1->flags |= NSVG_PT_LEFT;

		// Check to see if the corner needs to be beveled.
		if (p1->flags & NSVG_PT_CORNER) {
			if ((dmr2 * miterLimit*miterLimit) < 1.0f || lineJoin == NSVG_JOIN_BEVEL || lineJoin == NSVG_JOIN_ROUND) {
				p1->flags |= NSVG_PT_BEVEL;
			}
		}

		p0 = p1++;
	}
}

static void nsvg__flattenShapeStroke(NSVGrasterizer* r, NSVGshape* shape, float scale)
{
	int i, j, closed;
	NSVGpath* path;
	NSVGpoint* p0, *p1;
	float miterLimit = shape->miterLimit;
	int lineJoin = shape->strokeLineJoin;
	int lineCap = shape->strokeLineCap;
	float lineWidth = shape->strokeWidth * scale;

	for (path = shape->paths; path != NULL; path = path->next) {
		// Flatten path
		r->npoints = 0;
		nsvg__addPathPoint(r, path->pts[0]*scale, path->pts[1]*scale, NSVG_PT_CORNER);
		for (i = 0; i < path->npts-1; i += 3) {
			float* p = &path->pts[i*2];
			nsvg__flattenCubicBez(r, p[0]*scale,p[1]*scale, p[2]*scale,p[3]*scale, p[4]*scale,p[5]*scale, p[6]*scale,p[7]*scale, 0, NSVG_PT_CORNER);
		}
		if (r->npoints < 2)
			continue;

		closed = path->closed;

		// If the first and last points are the same, remove the last, mark as closed path.
		p0 = &r->points[r->npoints-1];
		p1 = &r->points[0];
		if (nsvg__ptEquals(p0->x,p0->y, p1->x,p1->y, r->distTol)) {
			r->npoints--;
			p0 = &r->points[r->npoints-1];
			closed = 1;
		}

		if (shape->strokeDashCount > 0) {
			int idash = 0, dashState = 1;
			float totalDist = 0, dashLen, allDashLen, dashOffset;
			NSVGpoint cur;

			if (closed)
				nsvg__appendPathPoint(r, r->points[0]);

			// Duplicate points -> points2.
			nsvg__duplicatePoints(r);

			r->npoints = 0;
 			cur = r->points2[0];
			nsvg__appendPathPoint(r, cur);

			// Figure out dash offset.
			allDashLen = 0;
			for (j = 0; j < shape->strokeDashCount; j++)
				allDashLen += shape->strokeDashArray[j];
			if (shape->strokeDashCount & 1)
				allDashLen *= 2.0f;
			// Find location inside pattern
			dashOffset = fmodf(shape->strokeDashOffset, allDashLen);
			if (dashOffset < 0.0f)
				dashOffset += allDashLen;

			while (dashOffset > shape->strokeDashArray[idash]) {
				dashOffset -= shape->strokeDashArray[idash];
				idash = (idash + 1) % shape->strokeDashCount;
			}
			dashLen = (shape->strokeDashArray[idash] - dashOffset) * scale;

			for (j = 1; j < r->npoints2; ) {
				float dx = r->points2[j].x - cur.x;
				float dy = r->points2[j].y - cur.y;
				float dist = sqrtf(dx*dx + dy*dy);

				if ((totalDist + dist) > dashLen) {
					// Calculate intermediate point
					float d = (dashLen - totalDist) / dist;
					float x = cur.x + dx * d;
					float y = cur.y + dy * d;
					nsvg__addPathPoint(r, x, y, NSVG_PT_CORNER);

					// Stroke
					if (r->npoints > 1 && dashState) {
						nsvg__prepareStroke(r, miterLimit, lineJoin);
						nsvg__expandStroke(r, r->points, r->npoints, 0, lineJoin, lineCap, lineWidth);
					}
					// Advance dash pattern
					dashState = !dashState;
					idash = (idash+1) % shape->strokeDashCount;
					dashLen = shape->strokeDashArray[idash] * scale;
					// Restart
					cur.x = x;
					cur.y = y;
					cur.flags = NSVG_PT_CORNER;
					totalDist = 0.0f;
					r->npoints = 0;
					nsvg__appendPathPoint(r, cur);
				} else {
					totalDist += dist;
					cur = r->points2[j];
					nsvg__appendPathPoint(r, cur);
					j++;
				}
			}
			// Stroke any leftover path
			if (r->npoints > 1 && dashState)
				nsvg__expandStroke(r, r->points, r->npoints, 0, lineJoin, lineCap, lineWidth);
		} else {
			nsvg__prepareStroke(r, miterLimit, lineJoin);
			nsvg__expandStroke(r, r->points, r->npoints, closed, lineJoin, lineCap, lineWidth);
		}
	}
}

static int nsvg__cmpEdge(const void *p, const void *q)
{
	const NSVGedge* a = (const NSVGedge*)p;
	const NSVGedge* b = (const NSVGedge*)q;

	if (a->y0 < b->y0) return -1;
	if (a->y0 > b->y0) return  1;
	return 0;
}


static NSVGactiveEdge* nsvg__addActive(NSVGrasterizer* r, NSVGedge* e, float startPoint)
{
	 NSVGactiveEdge* z;

	if (r->freelist != NULL) {
		// Restore from freelist.
		z = r->freelist;
		r->freelist = z->next;
	} else {
		// Alloc new edge.
		z = (NSVGactiveEdge*)nsvg__alloc(r, sizeof(NSVGactiveEdge));
		if (z == NULL) return NULL;
	}

	float dxdy = (e->x1 - e->x0) / (e->y1 - e->y0);
//	STBTT_assert(e->y0 <= start_point);
	// round dx down to avoid going too far
	if (dxdy < 0)
		z->dx = (int)(-nsvg__roundf(NSVG__FIX * -dxdy));
	else
		z->dx = (int)nsvg__roundf(NSVG__FIX * dxdy);
	z->x = (int)nsvg__roundf(NSVG__FIX * (e->x0 + dxdy * (startPoint - e->y0)));
//	z->x -= off_x * FIX;
	z->ey = e->y1;
	z->next = 0;
	z->dir = e->dir;

	return z;
}

static void nsvg__freeActive(NSVGrasterizer* r, NSVGactiveEdge* z)
{
	z->next = r->freelist;
	r->freelist = z;
}

static void nsvg__fillScanline(unsigned char* scanline, int len, int x0, int x1, int maxWeight, int* xmin, int* xmax)
{
	int i = x0 >> NSVG__FIXSHIFT;
	int j = x1 >> NSVG__FIXSHIFT;
	if (i < *xmin) *xmin = i;
	if (j > *xmax) *xmax = j;
	if (i < len && j >= 0) {
		if (i == j) {
			// x0,x1 are the same pixel, so compute combined coverage
			scanline[i] = (unsigned char)(scanline[i] + ((x1 - x0) * maxWeight >> NSVG__FIXSHIFT));
		} else {
			if (i >= 0) // add antialiasing for x0
				scanline[i] = (unsigned char)(scanline[i] + (((NSVG__FIX - (x0 & NSVG__FIXMASK)) * maxWeight) >> NSVG__FIXSHIFT));
			else
				i = -1; // clip

			if (j < len) // add antialiasing for x1
				scanline[j] = (unsigned char)(scanline[j] + (((x1 & NSVG__FIXMASK) * maxWeight) >> NSVG__FIXSHIFT));
			else
				j = len; // clip

			for (++i; i < j; ++i) // fill pixels between x0 and x1
				scanline[i] = (unsigned char)(scanline[i] + maxWeight);
		}
	}
}

// note: this routine clips fills that extend off the edges... ideally this
// wouldn't happen, but it could happen if the truetype glyph bounding boxes
// are wrong, or if the user supplies a too-small bitmap
static void nsvg__fillActiveEdges(unsigned char* scanline, int len, NSVGactiveEdge* e, int maxWeight, int* xmin, int* xmax, char fillRule)
{
	// non-zero winding fill
	int x0 = 0, w = 0;

	if (fillRule == NSVG_FILLRULE_NONZERO) {
		// Non-zero
		while (e != NULL) {
			if (w == 0) {
				// if we're currently at zero, we need to record the edge start point
				x0 = e->x; w += e->dir;
			} else {
				int x1 = e->x; w += e->dir;
				// if we went to zero, we need to draw
				if (w == 0)
					nsvg__fillScanline(scanline, len, x0, x1, maxWeight, xmin, xmax);
			}
			e = e->next;
		}
	} else if (fillRule == NSVG_FILLRULE_EVENODD) {
		// Even-odd
		while (e != NULL) {
			if (w == 0) {
				// if we're currently at zero, we need to record the edge start point
				x0 = e->x; w = 1;
			} else {
				int x1 = e->x; w = 0;
				nsvg__fillScanline(scanline, len, x0, x1, maxWeight, xmin, xmax);
			}
			e = e->next;
		}
	}
}

static float nsvg__clampf(float a, float mn, float mx) { return a < mn ? mn : (a > mx ? mx : a); }

static unsigned int nsvg__RGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	return ((unsigned int)r) | ((unsigned int)g << 8) | ((unsigned int)b << 16) | ((unsigned int)a << 24);
}

static unsigned int nsvg__lerpRGBA(unsigned int c0, unsigned int c1, float u)
{
	int iu = (int)(nsvg__clampf(u, 0.0f, 1.0f) * 256.0f);
	int r = (((c0) & 0xff)*(256-iu) + (((c1) & 0xff)*iu)) >> 8;
	int g = (((c0>>8) & 0xff)*(256-iu) + (((c1>>8) & 0xff)*iu)) >> 8;
	int b = (((c0>>16) & 0xff)*(256-iu) + (((c1>>16) & 0xff)*iu)) >> 8;
	int a = (((c0>>24) & 0xff)*(256-iu) + (((c1>>24) & 0xff)*iu)) >> 8;
	return nsvg__RGBA((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
}

static unsigned int nsvg__applyOpacity(unsigned int c, float u)
{
	int iu = (int)(nsvg__clampf(u, 0.0f, 1.0f) * 256.0f);
	int r = (c) & 0xff;
	int g = (c>>8) & 0xff;
	int b = (c>>16) & 0xff;
	int a = (((c>>24) & 0xff)*iu) >> 8;
	return nsvg__RGBA((unsigned char)r, (unsigned char)g, (unsigned char)b, (unsigned char)a);
}

static inline int nsvg__div255(int x)
{
    return ((x+1) * 257) >> 16;
}

static void nsvg__scanlineSolid(unsigned char* dst, int count, unsigned char* cover, int x, int y,
								float tx, float ty, float scale, NSVGcachedPaint* cache)
{

	if (cache->type == NSVG_PAINT_COLOR) {
		int i, cr, cg, cb, ca;
		cr = cache->colors[0] & 0xff;
		cg = (cache->colors[0] >> 8) & 0xff;
		cb = (cache->colors[0] >> 16) & 0xff;
		ca = (cache->colors[0] >> 24) & 0xff;

		for (i = 0; i < count; i++) {
			int r,g,b;
			int a = nsvg__div255((int)cover[0] * ca);
			int ia = 255 - a;
			// Premultiply
			r = nsvg__div255(cr * a);
			g = nsvg__div255(cg * a);
			b = nsvg__div255(cb * a);

			// Blend over
			r += nsvg__div255(ia * (int)dst[0]);
			g += nsvg__div255(ia * (int)dst[1]);
			b += nsvg__div255(ia * (int)dst[2]);
			a += nsvg__div255(ia * (int)dst[3]);

			dst[0] = (unsigned char)r;
			dst[1] = (unsigned char)g;
			dst[2] = (unsigned char)b;
			dst[3] = (unsigned char)a;

			cover++;
			dst += 4;
		}
	} else if (cache->type == NSVG_PAINT_LINEAR_GRADIENT) {
		// TODO: spread modes.
		// TODO: plenty of opportunities to optimize.
		float fx, fy, dx, gy;
		float* t = cache->xform;
		int i, cr, cg, cb, ca;
		unsigned int c;

		fx = ((float)x - tx) / scale;
		fy = ((float)y - ty) / scale;
		dx = 1.0f / scale;

		for (i = 0; i < count; i++) {
			int r,g,b,a,ia;
			gy = fx*t[1] + fy*t[3] + t[5];
			c = cache->colors[(int)nsvg__clampf(gy*255.0f, 0, 255.0f)];
			cr = (c) & 0xff;
			cg = (c >> 8) & 0xff;
			cb = (c >> 16) & 0xff;
			ca = (c >> 24) & 0xff;

			a = nsvg__div255((int)cover[0] * ca);
			ia = 255 - a;

			// Premultiply
			r = nsvg__div255(cr * a);
			g = nsvg__div255(cg * a);
			b = nsvg__div255(cb * a);

			// Blend over
			r += nsvg__div255(ia * (int)dst[0]);
			g += nsvg__div255(ia * (int)dst[1]);
			b += nsvg__div255(ia * (int)dst[2]);
			a += nsvg__div255(ia * (int)dst[3]);

			dst[0] = (unsigned char)r;
			dst[1] = (unsigned char)g;
			dst[2] = (unsigned char)b;
			dst[3] = (unsigned char)a;

			cover++;
			dst += 4;
			fx += dx;
		}
	} else if (cache->type == NSVG_PAINT_RADIAL_GRADIENT) {
		// TODO: spread modes.
		// TODO: plenty of opportunities to optimize.
		// TODO: focus (fx,fy)
		float fx, fy, dx, gx, gy, gd;
		float* t = cache->xform;
		int i, cr, cg, cb, ca;
		unsigned int c;

		fx = ((float)x - tx) / scale;
		fy = ((float)y - ty) / scale;
		dx = 1.0f / scale;

		for (i = 0; i < count; i++) {
			int r,g,b,a,ia;
			gx = fx*t[0] + fy*t[2] + t[4];
			gy = fx*t[1] + fy*t[3] + t[5];
			gd = sqrtf(gx*gx + gy*gy);
			c = cache->colors[(int)nsvg__clampf(gd*255.0f, 0, 255.0f)];
			cr = (c) & 0xff;
			cg = (c >> 8) & 0xff;
			cb = (c >> 16) & 0xff;
			ca = (c >> 24) & 0xff;

			a = nsvg__div255((int)cover[0] * ca);
			ia = 255 - a;

			// Premultiply
			r = nsvg__div255(cr * a);
			g = nsvg__div255(cg * a);
			b = nsvg__div255(cb * a);

			// Blend over
			r += nsvg__div255(ia * (int)dst[0]);
			g += nsvg__div255(ia * (int)dst[1]);
			b += nsvg__div255(ia * (int)dst[2]);
			a += nsvg__div255(ia * (int)dst[3]);

			dst[0] = (unsigned char)r;
			dst[1] = (unsigned char)g;
			dst[2] = (unsigned char)b;
			dst[3] = (unsigned char)a;

			cover++;
			dst += 4;
			fx += dx;
		}
	}
}

static void nsvg__rasterizeSortedEdges(NSVGrasterizer *r, float tx, float ty, float scale, NSVGcachedPaint* cache, char fillRule)
{
	NSVGactiveEdge *active = NULL;
	int y, s;
	int e = 0;
	int maxWeight = (255 / NSVG__SUBSAMPLES);  // weight per vertical scanline
	int xmin, xmax;

	for (y = 0; y < r->height; y++) {
		memset(r->scanline, 0, r->width);
		xmin = r->width;
		xmax = 0;
		for (s = 0; s < NSVG__SUBSAMPLES; ++s) {
			// find center of pixel for this scanline
			float scany = (float)(y*NSVG__SUBSAMPLES + s) + 0.5f;
			NSVGactiveEdge **step = &active;

			// update all active edges;
			// remove all active edges that terminate before the center of this scanline
			while (*step) {
				NSVGactiveEdge *z = *step;
				if (z->ey <= scany) {
					*step = z->next; // delete from list
//					NSVG__assert(z->valid);
					nsvg__freeActive(r, z);
				} else {
					z->x += z->dx; // advance to position for current scanline
					step = &((*step)->next); // advance through list
				}
			}

			// resort the list if needed
			for (;;) {
				int changed = 0;
				step = &active;
				while (*step && (*step)->next) {
					if ((*step)->x > (*step)->next->x) {
						NSVGactiveEdge* t = *step;
						NSVGactiveEdge* q = t->next;
						t->next = q->next;
						q->next = t;
						*step = q;
						changed = 1;
					}
					step = &(*step)->next;
				}
				if (!changed) break;
			}

			// insert all edges that start before the center of this scanline -- omit ones that also end on this scanline
			while (e < r->nedges && r->edges[e].y0 <= scany) {
				if (r->edges[e].y1 > scany) {
					NSVGactiveEdge* z = nsvg__addActive(r, &r->edges[e], scany);
					if (z == NULL) break;
					// find insertion point
					if (active == NULL) {
						active = z;
					} else if (z->x < active->x) {
						// insert at front
						z->next = active;
						active = z;
					} else {
						// find thing to insert AFTER
						NSVGactiveEdge* p = active;
						while (p->next && p->next->x < z->x)
							p = p->next;
						// at this point, p->next->x is NOT < z->x
						z->next = p->next;
						p->next = z;
					}
				}
				e++;
			}

			// now process all active edges in non-zero fashion
			if (active != NULL)
				nsvg__fillActiveEdges(r->scanline, r->width, active, maxWeight, &xmin, &xmax, fillRule);
		}
		// Blit
		if (xmin < 0) xmin = 0;
		if (xmax > r->width-1) xmax = r->width-1;
		if (xmin <= xmax) {
			nsvg__scanlineSolid(&r->bitmap[y * r->stride] + xmin*4, xmax-xmin+1, &r->scanline[xmin], xmin, y, tx,ty, scale, cache);
		}
	}

}

static void nsvg__unpremultiplyAlpha(unsigned char* image, int w, int h, int stride)
{
	int x,y;

	// Unpremultiply
	for (y = 0; y < h; y++) {
		unsigned char *row = &image[y*stride];
		for (x = 0; x < w; x++) {
			int r = row[0], g = row[1], b = row[2], a = row[3];
			if (a != 0) {
				row[0] = (unsigned char)(r*255/a);
				row[1] = (unsigned char)(g*255/a);
				row[2] = (unsigned char)(b*255/a);
			}
			row += 4;
		}
	}

	// Defringe
	for (y = 0; y < h; y++) {
		unsigned char *row = &image[y*stride];
		for (x = 0; x < w; x++) {
			int r = 0, g = 0, b = 0, a = row[3], n = 0;
			if (a == 0) {
				if (x-1 > 0 && row[-1] != 0) {
					r += row[-4];
					g += row[-3];
					b += row[-2];
					n++;
				}
				if (x+1 < w && row[7] != 0) {
					r += row[4];
					g += row[5];
					b += row[6];
					n++;
				}
				if (y-1 > 0 && row[-stride+3] != 0) {
					r += row[-stride];
					g += row[-stride+1];
					b += row[-stride+2];
					n++;
				}
				if (y+1 < h && row[stride+3] != 0) {
					r += row[stride];
					g += row[stride+1];
					b += row[stride+2];
					n++;
				}
				if (n > 0) {
					row[0] = (unsigned char)(r/n);
					row[1] = (unsigned char)(g/n);
					row[2] = (unsigned char)(b/n);
				}
			}
			row += 4;
		}
	}
}


static void nsvg__initPaint(NSVGcachedPaint* cache, NSVGpaint* paint, float opacity)
{
	int i, j;
	NSVGgradient* grad;

	cache->type = paint->type;

	if (paint->type == NSVG_PAINT_COLOR) {
		cache->colors[0] = nsvg__applyOpacity(paint->color, opacity);
		return;
	}

	grad = paint->gradient;

	cache->spread = grad->spread;
	memcpy(cache->xform, grad->xform, sizeof(float)*6);

	if (grad->nstops == 0) {
		for (i = 0; i < 256; i++)
			cache->colors[i] = 0;
	} else if (grad->nstops == 1) {
		unsigned int color = nsvg__applyOpacity(grad->stops[0].color, opacity);
		for (i = 0; i < 256; i++)
			cache->colors[i] = color;
	} else {
		unsigned int ca, cb = 0;
		float ua, ub, du, u;
		int ia, ib, count;

		ca = nsvg__applyOpacity(grad->stops[0].color, opacity);
		ua = nsvg__clampf(grad->stops[0].offset, 0, 1);
		ub = nsvg__clampf(grad->stops[grad->nstops-1].offset, ua, 1);
		ia = (int)(ua * 255.0f);
		ib = (int)(ub * 255.0f);
		for (i = 0; i < ia; i++) {
			cache->colors[i] = ca;
		}

		for (i = 0; i < grad->nstops-1; i++) {
			ca = nsvg__applyOpacity(grad->stops[i].color, opacity);
			cb = nsvg__applyOpacity(grad->stops[i+1].color, opacity);
			ua = nsvg__clampf(grad->stops[i].offset, 0, 1);
			ub = nsvg__clampf(grad->stops[i+1].offset, 0, 1);
			ia = (int)(ua * 255.0f);
			ib = (int)(ub * 255.0f);
			count = ib - ia;
			if (count <= 0) continue;
			u = 0;
			du = 1.0f / (float)count;
			for (j = 0; j < count; j++) {
				cache->colors[ia+j] = nsvg__lerpRGBA(ca,cb,u);
				u += du;
			}
		}

		for (i = ib; i < 256; i++)
			cache->colors[i] = cb;
	}

}

/*
static void dumpEdges(NSVGrasterizer* r, const char* name)
{
	float xmin = 0, xmax = 0, ymin = 0, ymax = 0;
	NSVGedge *e = NULL;
	int i;
	if (r->nedges == 0) return;
	FILE* fp = fopen(name, "w");
	if (fp == NULL) return;

	xmin = xmax = r->edges[0].x0;
	ymin = ymax = r->edges[0].y0;
	for (i = 0; i < r->nedges; i++) {
		e = &r->edges[i];
		xmin = nsvg__minf(xmin, e->x0);
		xmin = nsvg__minf(xmin, e->x1);
		xmax = nsvg__maxf(xmax, e->x0);
		xmax = nsvg__maxf(xmax, e->x1);
		ymin = nsvg__minf(ymin, e->y0);
		ymin = nsvg__minf(ymin, e->y1);
		ymax = nsvg__maxf(ymax, e->y0);
		ymax = nsvg__maxf(ymax, e->y1);
	}

	fprintf(fp, "<svg viewBox=\"%f %f %f %f\" xmlns=\"http://www.w3.org/2000/svg\">", xmin, ymin, (xmax - xmin), (ymax - ymin));

	for (i = 0; i < r->nedges; i++) {
		e = &r->edges[i];
		fprintf(fp ,"<line x1=\"%f\" y1=\"%f\" x2=\"%f\" y2=\"%f\" style=\"stroke:#000;\" />", e->x0,e->y0, e->x1,e->y1);
	}

	for (i = 0; i < r->npoints; i++) {
		if (i+1 < r->npoints)
			fprintf(fp ,"<line x1=\"%f\" y1=\"%f\" x2=\"%f\" y2=\"%f\" style=\"stroke:#f00;\" />", r->points[i].x, r->points[i].y, r->points[i+1].x, r->points[i+1].y);
		fprintf(fp ,"<circle cx=\"%f\" cy=\"%f\" r=\"1\" style=\"fill:%s;\" />", r->points[i].x, r->points[i].y, r->points[i].flags == 0 ? "#f00" : "#0f0");
	}

	fprintf(fp, "</svg>");
	fclose(fp);
}
*/

void nsvgRasterize(NSVGrasterizer* r,
				   NSVGimage* image, float tx, float ty, float scale,
				   unsigned char* dst, int w, int h, int stride)
{
	NSVGshape *shape = NULL;
	NSVGedge *e = NULL;
	NSVGcachedPaint cache;
	int i;

	r->bitmap = dst;
	r->width = w;
	r->height = h;
	r->stride = stride;

	if (w > r->cscanline) {
		r->cscanline = w;
		r->scanline = (unsigned char*)realloc(r->scanline, w);
		if (r->scanline == NULL) return;
	}

	for (i = 0; i < h; i++)
		memset(&dst[i*stride], 0, w*4);

	for (shape = image->shapes; shape != NULL; shape = shape->next) {
		if (!(shape->flags & NSVG_FLAGS_VISIBLE))
			continue;

		if (shape->fill.type != NSVG_PAINT_NONE) {
			nsvg__resetPool(r);
			r->freelist = NULL;
			r->nedges = 0;

			nsvg__flattenShape(r, shape, scale);

			// Scale and translate edges
			for (i = 0; i < r->nedges; i++) {
				e = &r->edges[i];
				e->x0 = tx + e->x0;
				e->y0 = (ty + e->y0) * NSVG__SUBSAMPLES;
				e->x1 = tx + e->x1;
				e->y1 = (ty + e->y1) * NSVG__SUBSAMPLES;
			}

			// Rasterize edges
			if (r->nedges != 0)
				qsort(r->edges, r->nedges, sizeof(NSVGedge), nsvg__cmpEdge);

			// now, traverse the scanlines and find the intersections on each scanline, use non-zero rule
			nsvg__initPaint(&cache, &shape->fill, shape->opacity);

			nsvg__rasterizeSortedEdges(r, tx,ty,scale, &cache, shape->fillRule);
		}
		if (shape->stroke.type != NSVG_PAINT_NONE && (shape->strokeWidth * scale) > 0.01f) {
			nsvg__resetPool(r);
			r->freelist = NULL;
			r->nedges = 0;

			nsvg__flattenShapeStroke(r, shape, scale);

//			dumpEdges(r, "edge.svg");

			// Scale and translate edges
			for (i = 0; i < r->nedges; i++) {
				e = &r->edges[i];
				e->x0 = tx + e->x0;
				e->y0 = (ty + e->y0) * NSVG__SUBSAMPLES;
				e->x1 = tx + e->x1;
				e->y1 = (ty + e->y1) * NSVG__SUBSAMPLES;
			}

			// Rasterize edges
			if (r->nedges != 0)
				qsort(r->edges, r->nedges, sizeof(NSVGedge), nsvg__cmpEdge);

			// now, traverse the scanlines and find the intersections on each scanline, use non-zero rule
			nsvg__initPaint(&cache, &shape->stroke, shape->opacity);

			nsvg__rasterizeSortedEdges(r, tx,ty,scale, &cache, NSVG_FILLRULE_NONZERO);
		}
	}

	nsvg__unpremultiplyAlpha(dst, w, h, stride);

	r->bitmap = NULL;
	r->width = 0;
	r->height = 0;
	r->stride = 0;
}

#endif // NANOSVGRAST_IMPLEMENTATION

#endif // NANOSVGRAST_H

/* ---- inlined: svg-backend-nanosvg.c ----
 * [amalgamation] The log.h and nanosvg includes are already inlined
 * above; LOG_MODULE is set here for this section's log calls. */

#define LOG_MODULE "fcft/svg"

#include <math.h>
#include <float.h>
#include <assert.h>

#include <ft2build.h>
#include FT_OTSVG_H

#define LOG_MODULE "fcft/svg"
#define LOG_ENABLE_DBG 0

#define min(x, y) ((x) < (y) ? (x) : (y))
#define max(x, y) ((x) > (y) ? (x) : (y))

struct state {
    uint32_t cookie;  /* For debugging, to ensure the ‘generic’ field
                       * is ours */
    NSVGimage *svg;
    float scale;
    unsigned short glyph_id_start;
    unsigned short glyph_id_end;
    float x_ofs;
    float y_ofs;
    FT_Error error;
};

#define COOKIE 0xfcf77fcf

static void
slot_state_finalizer(void *object)
{
    FT_GlyphSlot slot = object;
    struct state *state = slot->generic.data;

    assert(state == NULL || state->cookie == COOKIE);

    free(state);
    slot->generic.data = NULL;
    slot->generic.finalizer = NULL;
}

static FT_Error
fcft_svg_init(FT_Pointer *state)
{
    *state = NULL;
    return FT_Err_Ok;
}

static void
fcft_svg_free(FT_Pointer *state)
{
}

static FT_Error
fcft_svg_render(FT_GlyphSlot slot, FT_Pointer *_state)
{
    assert(*_state == NULL);

    struct state *state = (struct state *)slot->generic.data;
    assert(state->cookie == COOKIE);

    if (state->error != FT_Err_Ok)
        return state->error;

    FT_Bitmap *bitmap = &slot->bitmap;

    /* TODO: implement this (note: we’re erroring out in preset_slot()
     * if this is not true) */
    assert(state->glyph_id_start == state->glyph_id_end);

    /* TODO: fix logging - svg->{width,height} is not the width/height we use */
    LOG_DBG("rendering to a %dx%d bitmap (svg size: %.2fx%.2f -> %.2fx%.2f)",
            bitmap->width, bitmap->rows,
            state->svg->width, state->svg->height,
            state->svg->width * state->scale,
            state->svg->height * state->scale);

    NSVGrasterizer *rast = nsvgCreateRasterizer();
    nsvgRasterize(
        rast, state->svg,
        state->x_ofs * state->scale, state->y_ofs * state->scale,
        state->scale, bitmap->buffer, bitmap->width, bitmap->rows,
        bitmap->pitch);
    nsvgDeleteRasterizer(rast);
    nsvgDelete(state->svg);

    bitmap->pixel_mode = FT_PIXEL_MODE_BGRA;
    bitmap->num_grays  = 256;
    slot->format = FT_GLYPH_FORMAT_BITMAP;

    /* Nanosvg produces non-premultiplied RGBA, while FreeType expects
     * premultiplied BGRA */
    for (size_t r = 0; r < bitmap->rows; r++) {
        for (size_t c  = 0; c < bitmap->pitch; c += 4) {
            uint8_t *pixel = &bitmap->buffer[r * bitmap->pitch + c];
            uint8_t red = pixel[0];
            uint8_t green = pixel[1];
            uint8_t blue = pixel[2];
            uint8_t alpha = pixel[3];

            if (alpha == 0x00)
                blue = green = red = 0x00;
            else {
                blue = blue * alpha / 0xff;
                green = green * alpha / 0xff;
                red = red * alpha / 0xff;
            }

            pixel[0] = blue;
            pixel[1] = green;
            pixel[2] = red;
            pixel[3] = alpha;
        }
    }

    /* Render slot boundaries */
#if 0
    for (size_t c = 0; c < bitmap->pitch; c += 4) {
            uint8_t *pixel = &bitmap->buffer[0 * bitmap->pitch + c];

            uint8_t red = 0xff;
            uint8_t green = 0;
            uint8_t blue = 0;
            uint8_t alpha = 0xff;
            if (alpha == 0x00)
                blue = green = red = 0x00;
            else {
                blue = blue * alpha / 0xff;
                green = green * alpha / 0xff;
                red = red * alpha / 0xff;
            }

            pixel[0] = blue;
            pixel[1] = green;
            pixel[2] = red;
            pixel[3] = alpha;
    }

    for (size_t c = 0; c < bitmap->pitch; c += 4) {
        uint8_t *pixel = &bitmap->buffer[(bitmap->rows - 1) * bitmap->pitch + c];

            uint8_t red = 0xff;
            uint8_t green = 0;
            uint8_t blue = 0;
            uint8_t alpha = 0xff;
            if (alpha == 0x00)
                blue = green = red = 0x00;
            else {
                blue = blue * alpha / 0xff;
                green = green * alpha / 0xff;
                red = red * alpha / 0xff;
            }

            pixel[0] = blue;
            pixel[1] = green;
            pixel[2] = red;
            pixel[3] = alpha;
    }

    for (size_t r = 0; r < bitmap->rows; r++) {
        uint8_t *pixel = &bitmap->buffer[r * bitmap->pitch + 0];

            uint8_t red = 0xff;
            uint8_t green = 0;
            uint8_t blue = 0;
            uint8_t alpha = 0xff;
            if (alpha == 0x00)
                blue = green = red = 0x00;
            else {
                blue = blue * alpha / 0xff;
                green = green * alpha / 0xff;
                red = red * alpha / 0xff;
            }

            pixel[0] = blue;
            pixel[1] = green;
            pixel[2] = red;
            pixel[3] = alpha;
    }

    for (size_t r = 0; r < bitmap->rows; r++) {
        uint8_t *pixel = &bitmap->buffer[r * bitmap->pitch + (bitmap->width - 1) * 4];

            uint8_t red = 0xff;
            uint8_t green = 0;
            uint8_t blue = 0;
            uint8_t alpha = 0xff;
            if (alpha == 0x00)
                blue = green = red = 0x00;
            else {
                blue = blue * alpha / 0xff;
                green = green * alpha / 0xff;
                red = red * alpha / 0xff;
            }

            pixel[0] = blue;
            pixel[1] = green;
            pixel[2] = red;
            pixel[3] = alpha;
    }
#endif
    return FT_Err_Ok;
}

static FT_Error
fcft_svg_preset_slot(FT_GlyphSlot slot, FT_Bool cache, FT_Pointer *_state)
{
    assert(*_state == NULL);
    struct state *state = NULL;
    struct state state_dummy = {0};

    FT_SVG_Document  document = (FT_SVG_Document)slot->other;
    FT_Size_Metrics  metrics  = document->metrics;

    if (cache) {
        if (slot->generic.data == NULL) {
            slot->generic.data = calloc(1, sizeof(*state));
            slot->generic.finalizer = &slot_state_finalizer;
            ((struct state *)slot->generic.data)->cookie = COOKIE;
        }
        state = slot->generic.data;
        state->error = FT_Err_Ok;
        assert(state->cookie == COOKIE);
    } else
        state = &state_dummy;

    /* The nanosvg rasterizer does not support rasterizing specific
     * element IDs */
    if (document->start_glyph_id != document->end_glyph_id) {
        static bool have_warned = false;
        if (!have_warned) {
            LOG_ERR("multi-glyph rendering is unsupported");
            have_warned = true;
        }

        state->error = FT_Err_Unimplemented_Feature;
        return FT_Err_Unimplemented_Feature;
    }

    state->glyph_id_start = document->start_glyph_id;
    state->glyph_id_end = document->end_glyph_id;

    char *svg_copy = malloc(document->svg_document_length + 1);
    memcpy(svg_copy, document->svg_document, document->svg_document_length);
    svg_copy[document->svg_document_length] = '\0';
    //LOG_DBG("SVG document:\n%s", svg_copy);

    state->svg = nsvgParse(svg_copy, "px", 0.);
    free(svg_copy);

    if (state->svg == NULL) {
        LOG_ERR("failed to parse SVG document");
        state->error = FT_Err_Invalid_SVG_Document;
        return FT_Err_Invalid_SVG_Document;
    }

    /*
     * Not sure if bug in nanosvg, but for images with negative
     * bounds, the image size (svg->width, svg->height) is
     * wrong. Workaround by figuring out the bounds ourselves, and
     * calculating the size from that.
     */
    float min_x = FLT_MAX;
    float min_y = FLT_MAX;
    float max_x = FLT_MIN;
    float max_y = FLT_MIN;

    LOG_DBG("shapes' bounds:");
    for (const struct NSVGshape *shape = state->svg->shapes;
         shape != NULL;
         shape = shape->next)
    {
#if 0
        LOG_DBG("  %s: %.2f %.2f %.2f %.2f", shape->id,
                shape->bounds[0], shape->bounds[1], shape->bounds[2],
                shape->bounds[3]);
#endif
#if 0   /* Verify the shape’s paths’ bounds don’t exceed the shape’s bounds */
        for (const struct NSVGpath *path = shape->paths;
             path != NULL;
             path = path->next)
        {
            assert(path->bounds[0] >= shape->bounds[0]);
            assert(path->bounds[1] >= shape->bounds[1]);
            assert(path->bounds[2] <= shape->bounds[2]);
            assert(path->bounds[3] <= shape->bounds[3]);

            LOG_DBG("    path: %0.2f %0.2f %0.2f %0.2f",
                    path->bounds[0], path->bounds[1],
                    path->bounds[2], path->bounds[3]);
        }
#endif

        min_x = min(min_x, shape->bounds[0]);
        min_y = min(min_y, shape->bounds[1]);
        max_x = max(max_x, shape->bounds[2]);
        max_y = max(max_y, shape->bounds[3]);
    }

    LOG_DBG("image bounds: min: x=%.2f, y=%.2f, max: x=%.2f, y=%.2f ",
            min_x, min_y, max_x, max_y);
    LOG_DBG("image size: %.2fx%.2f (calculated), %.2fx%.2f (NSVGimage)",
            max_x - min_x, max_y - min_y, state->svg->width, state->svg->height);

    /* For the rasterizer */
    state->x_ofs = -min_x;
    state->y_ofs = -min_y;

    float svg_width = max_x - min_x;
    float svg_height = max_y - min_y;

    if (svg_width == 0 || svg_height == 0) {
        svg_width = document->units_per_EM;
        svg_height = document->units_per_EM;
    }

    float x_scale = (float)metrics.x_ppem / floorf(svg_width);
    float y_scale = (float)metrics.y_ppem / floorf(svg_height);
    state->scale = x_scale < y_scale ? x_scale : y_scale;

    float width = floorf(svg_width) * state->scale;
    float height = floorf(svg_height) * state->scale;

    LOG_DBG(
        "dimensions: x-ppem=%hu, y-ppem=%hu, "
        "target width=%.2f, target height=%.2f, scale=%f",
        metrics.x_ppem, metrics.y_ppem, width, height, state->scale);

    /*
     * We need to take into account any transformations applied.  The end
     * user who applied the transformation doesn't know the internal details
     * of the SVG document.  Thus, we expect that the end user should just
     * write the transformation as if the glyph is a traditional one.  We
     * then do some maths on this to get the equivalent transformation in
     * SVG coordinates.
     */
    float xx =  (float)document->transform.xx / ( 1 << 16 );
    float xy = -(float)document->transform.xy / ( 1 << 16 );
    float yx = -(float)document->transform.yx / ( 1 << 16 );
    float yy =  (float)document->transform.yy / ( 1 << 16 );

    float x0 =
        (float)document->delta.x / 64 * svg_width / metrics.x_ppem;
    float y0 =
        -(float)document->delta.y / 64 * svg_height / metrics.y_ppem;

    LOG_DBG("transform: xx=%.2f, yy=%.2f, xy=%.2f, yx=%.2f, x0=%.2f, y0=%.2f",
            xx, yy, xy, yx, x0, y0);

    /*
     * User transformations
     *
     * Normally, we don’t set any in fcft. There’s one exception -
     * when FontConfig has added an FC_MATRIX pattern. This is
     * typically done when simulating italic fonts.
     *
     * Preferably, we’d like to error out here, and simply skip the
     * glyph. However, it seems FreeType ignores errors thrown from
     * this hook. This leads to a crash in the render hook, since
     * we’ve free:d the NSVG image.
     *
     * Therefore, we log a warning, and then *ignore* the
     * transform. For the normal use case, where the transform is
     * intended to simulate italics, it’s probably *better* to ignore
     * it, since most SVG glyphs are emojis, which doesn’t really look
     * good when slanted.
     */
    if (xx != 1. || yy != 1. || xy != 0. || yx != 0. || x0 != 0. || y0 != 0.) {
        static bool have_warned = false;
        if (!have_warned) {
            LOG_WARN("user transformations not supported");
            have_warned = true;
        }

#if 0   /* Spams too much */
        LOG_WARN(
            "user transformations not supported (%s, glyph index %04x): "
            "xx=%.2f, yy=%.2f, xy=%.2f, yx=%.2f, x0=%.2f, y0=%.2f",
            slot->face->family_name, slot->glyph_index,
            xx, yy, xy, yx, x0, y0);
#endif

#if 0
        nsvgDelete(state->svg);
        state->error = FT_Err_Unimplemented_Feature;
        return FT_Err_Unimplemented_Feature;
#endif
    }

    float ascender __attribute__((unused)) = metrics.ascender / 64.;
    float descender = metrics.descender / 64.;
    float line_height = metrics.height / 64.;
    float baseline = line_height + descender;

    LOG_DBG("ascender = %.2f, descender = %.2f, min_x=%.2f, min_y=%.2f, "
            "baseline=%.2f, x_ppem=%u, y_ppem=%u, line-height=%.2f",
            ascender, descender, min_x, min_y, baseline,
            metrics.x_ppem, metrics.y_ppem, line_height);

    slot->bitmap.rows = ceilf(height);
    slot->bitmap.width = ceilf(width);

    /* Centered */
    slot->bitmap_left = metrics.x_ppem >= width
        ? ((float)metrics.x_ppem - width) / 2.
        : 0;

    /*
     * Try to center the glyph on the *line* (i.e. *not* around the
     * baseline).
     *
     * Remember that 'top' refers to the distance between the
     * baseline, and the glyphs first scanline. So, to center the
     * glyph on the line, first calculate the (line) center point, and
     * then subtract that from the baseline.
     */
    float line_center = (line_height - height) / 2.;
    slot->bitmap_top = baseline >= line_center && line_center >= 0
        ? baseline - (line_height - height) / 2.
        : 0;

    /* Original version, based on FreeType2's example code, using
     * librsvg as 'backend' */
    //slot->bitmap_left = min_x * state->scale +
    //(metrics.x_ppem - (int)slot->bitmap.width) / 2;
    //slot->bitmap_top = min_y != 0. ? -min_y * state->scale : ascender;

    slot->bitmap.pitch = slot->bitmap.width * 4;
    slot->bitmap.pixel_mode = FT_PIXEL_MODE_BGRA;

    LOG_DBG("bitmap: x=%d, y=%d, width=%d, height=%d, scale=%f",
            slot->bitmap_left, slot->bitmap_top,
            slot->bitmap.width, slot->bitmap.rows, state->scale);

    /* Everything below is from rsvg reference hooks */

    /* Compute all the bearings and set them correctly. The outline is */
    /* scaled already, we just need to use the bounding box. */
    float horiBearingX = 0.;
    float horiBearingY = -slot->bitmap_top;

    /* XXX parentheses correct? */
    float vertBearingX =
        slot->metrics.horiBearingX / 64.0f - slot->metrics.horiAdvance / 64.0f / 2;
    float vertBearingY =
        (slot->metrics.vertAdvance / 64.0f - slot->metrics.height / 64.0f) / 2;

    /* Do conversion in two steps to avoid 'bad function cast' warning. */
    slot->metrics.width  = roundf(width * 64);
    slot->metrics.height = roundf(height * 64);

    slot->metrics.horiBearingX = horiBearingX * 64; /* XXX rounding? */
    slot->metrics.horiBearingY = horiBearingY * 64;
    slot->metrics.vertBearingX = vertBearingX * 64;
    slot->metrics.vertBearingY = vertBearingY * 64;

    if (slot->metrics.vertAdvance == 0)
        slot->metrics.vertAdvance = height * 1.2f * 64;

    if (!cache) {
        assert(state == &state_dummy);
        nsvgDelete(state->svg);
    }
    return FT_Err_Ok;
}

SVG_RendererHooks nanosvg_hooks = {
    .init_svg = &fcft_svg_init,
    .free_svg = &fcft_svg_free,
    .render_svg = &fcft_svg_render,
    .preset_slot = &fcft_svg_preset_slot,
};

/* ---- inlined: fcft/stride.h ---- */


#include <pixman.h>

static inline int
stride_for_format_and_width(pixman_format_code_t format, int width)
{
    return (((PIXMAN_FORMAT_BPP(format) * width + 7) / 8 + 4 - 1) & -4);
}

/* ---- inlined: emoji-data.h (generated upstream by
 * generate-emoji-data.py from unicode/emoji-data.txt;
 * `#pragma once` removed) ---- */

#include <stdint.h>
#include <stdbool.h>

struct emoji {
    bool emoji_presentation:1;
    bool modifier:1;
    bool modifier_base:1;
    bool component:1;
    bool pictographic:1;
    uint32_t cp:24;
    uint8_t count;
} __attribute__((packed));
_Static_assert(sizeof(struct emoji) == 5, "unexpected struct size");

#if defined(FCFT_HAVE_HARFBUZZ)

static const struct emoji emojis[264] = {
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = true,
       .pictographic = false,
       .cp = 0x00023,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = true,
       .pictographic = false,
       .cp = 0x0002a,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = true,
       .pictographic = false,
       .cp = 0x00030,
       .count = 10,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x000a9,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x000ae,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0203c,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02049,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02122,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02139,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02194,
       .count = 6,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x021a9,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0231a,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02328,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023cf,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023e9,
       .count = 4,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023ed,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023f0,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023f1,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023f3,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x023f8,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x024c2,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x025aa,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x025b6,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x025c0,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x025fb,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x025fd,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02600,
       .count = 5,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0260e,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02611,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02614,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02618,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x0261d,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02620,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02622,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02626,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0262a,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0262e,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02638,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02640,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02642,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02648,
       .count = 12,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0265f,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02663,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02665,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02668,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0267b,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0267e,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0267f,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02692,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02693,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02694,
       .count = 4,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02699,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0269b,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026a0,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026a1,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026a7,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026aa,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026b0,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026bd,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026c4,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026c8,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026ce,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026cf,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026d1,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026d3,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026d4,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026e9,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026ea,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026f0,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026f2,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026f4,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026f5,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026f7,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x026f9,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026fa,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x026fd,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02702,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02705,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02708,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x0270a,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x0270c,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0270f,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02712,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02714,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02716,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0271d,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02721,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02728,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02733,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02744,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02747,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0274c,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0274e,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02753,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02757,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02763,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02795,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x027a1,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x027b0,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x027bf,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02934,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02b05,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02b1b,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02b50,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x02b55,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x03030,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x0303d,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x03297,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x03299,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f004,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f0cf,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f170,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f17e,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f18e,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f191,
       .count = 10,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = true,
       .pictographic = false,
       .cp = 0x1f1e6,
       .count = 26,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f201,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f202,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f21a,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f22f,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f232,
       .count = 5,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f237,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f238,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f250,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f300,
       .count = 33,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f321,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f324,
       .count = 9,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f32d,
       .count = 9,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f336,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f337,
       .count = 70,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f37d,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f37e,
       .count = 7,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f385,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f386,
       .count = 14,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f396,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f399,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f39e,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3a0,
       .count = 34,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3c2,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3c5,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3c7,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3c8,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3ca,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3cb,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3cd,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3cf,
       .count = 5,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3d4,
       .count = 12,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3e0,
       .count = 17,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3f3,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3f4,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3f5,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3f7,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f3f8,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = true,
       .modifier_base = false,
       .component = true,
       .pictographic = false,
       .cp = 0x1f3fb,
       .count = 5,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f400,
       .count = 63,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f43f,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f440,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f441,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f442,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f444,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f446,
       .count = 11,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f451,
       .count = 21,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f466,
       .count = 19,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f479,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f47c,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f47d,
       .count = 4,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f481,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f484,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f485,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f488,
       .count = 7,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f48f,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f490,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f491,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f492,
       .count = 24,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f4aa,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f4ab,
       .count = 82,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f4fd,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f4ff,
       .count = 63,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f549,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f54b,
       .count = 4,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f550,
       .count = 24,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f56f,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f573,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f574,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f576,
       .count = 4,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f57a,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f587,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f58a,
       .count = 4,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f590,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f595,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5a4,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5a5,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5a8,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5b1,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5bc,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5c2,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5d1,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5dc,
       .count = 3,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5e1,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5e3,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5e8,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5ef,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5f3,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5fa,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f5fb,
       .count = 74,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f645,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f648,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f64b,
       .count = 5,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f680,
       .count = 35,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6a3,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6a4,
       .count = 16,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6b4,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6b7,
       .count = 9,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6c0,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6c1,
       .count = 5,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6cb,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6cc,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6cd,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6d0,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6d5,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6dc,
       .count = 4,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6e0,
       .count = 6,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6e9,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6eb,
       .count = 2,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6f0,
       .count = 1,
    },
    {
       .emoji_presentation = false,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6f3,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f6f4,
       .count = 9,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f7e0,
       .count = 12,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f7f0,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f90c,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f90d,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f90f,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f910,
       .count = 8,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f918,
       .count = 8,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f920,
       .count = 6,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f926,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f927,
       .count = 9,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f930,
       .count = 10,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f93a,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f93c,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f93f,
       .count = 7,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f947,
       .count = 48,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f977,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f978,
       .count = 56,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = true,
       .pictographic = true,
       .cp = 0x1f9b0,
       .count = 4,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9b4,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9b5,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9b7,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9b8,
       .count = 2,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9ba,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9bb,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9bc,
       .count = 17,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9cd,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9d0,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9d1,
       .count = 13,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1f9de,
       .count = 34,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1fa70,
       .count = 13,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1fa80,
       .count = 10,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1fa8f,
       .count = 52,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1fac3,
       .count = 3,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1fac6,
       .count = 1,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1face,
       .count = 15,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = false,
       .component = false,
       .pictographic = true,
       .cp = 0x1fadf,
       .count = 11,
    },
    {
       .emoji_presentation = true,
       .modifier = false,
       .modifier_base = true,
       .component = false,
       .pictographic = true,
       .cp = 0x1faf0,
       .count = 9,
    },
};
#else  /* !FCFT_HAVE_HARFBUZZ */
static const struct emoji emojis[0];
#endif  /* !FCFT_HAVE_HARFBUZZ */

/* ---- inlined: unicode-compose-table.h (generated upstream by
 * generate-unicode-precompose.sh from unicode/UnicodeData.txt;
 * `#pragma once` removed) ---- */


#include <stdint.h>

static const struct {
    uint32_t replacement;
    uint32_t base;
    uint32_t comb;
} precompose_table[] = {
    { 0x226E, 0x003C, 0x0338},
    { 0x2260, 0x003D, 0x0338},
    { 0x226F, 0x003E, 0x0338},
    { 0x00C0, 0x0041, 0x0300},
    { 0x00C1, 0x0041, 0x0301},
    { 0x00C2, 0x0041, 0x0302},
    { 0x00C3, 0x0041, 0x0303},
    { 0x0100, 0x0041, 0x0304},
    { 0x0102, 0x0041, 0x0306},
    { 0x0226, 0x0041, 0x0307},
    { 0x00C4, 0x0041, 0x0308},
    { 0x1EA2, 0x0041, 0x0309},
    { 0x00C5, 0x0041, 0x030A},
    { 0x01CD, 0x0041, 0x030C},
    { 0x0200, 0x0041, 0x030F},
    { 0x0202, 0x0041, 0x0311},
    { 0x1EA0, 0x0041, 0x0323},
    { 0x1E00, 0x0041, 0x0325},
    { 0x0104, 0x0041, 0x0328},
    { 0x1E02, 0x0042, 0x0307},
    { 0x1E04, 0x0042, 0x0323},
    { 0x1E06, 0x0042, 0x0331},
    { 0x0106, 0x0043, 0x0301},
    { 0x0108, 0x0043, 0x0302},
    { 0x010A, 0x0043, 0x0307},
    { 0x010C, 0x0043, 0x030C},
    { 0x00C7, 0x0043, 0x0327},
    { 0x1E0A, 0x0044, 0x0307},
    { 0x010E, 0x0044, 0x030C},
    { 0x1E0C, 0x0044, 0x0323},
    { 0x1E10, 0x0044, 0x0327},
    { 0x1E12, 0x0044, 0x032D},
    { 0x1E0E, 0x0044, 0x0331},
    { 0x00C8, 0x0045, 0x0300},
    { 0x00C9, 0x0045, 0x0301},
    { 0x00CA, 0x0045, 0x0302},
    { 0x1EBC, 0x0045, 0x0303},
    { 0x0112, 0x0045, 0x0304},
    { 0x0114, 0x0045, 0x0306},
    { 0x0116, 0x0045, 0x0307},
    { 0x00CB, 0x0045, 0x0308},
    { 0x1EBA, 0x0045, 0x0309},
    { 0x011A, 0x0045, 0x030C},
    { 0x0204, 0x0045, 0x030F},
    { 0x0206, 0x0045, 0x0311},
    { 0x1EB8, 0x0045, 0x0323},
    { 0x0228, 0x0045, 0x0327},
    { 0x0118, 0x0045, 0x0328},
    { 0x1E18, 0x0045, 0x032D},
    { 0x1E1A, 0x0045, 0x0330},
    { 0x1E1E, 0x0046, 0x0307},
    { 0x01F4, 0x0047, 0x0301},
    { 0x011C, 0x0047, 0x0302},
    { 0x1E20, 0x0047, 0x0304},
    { 0x011E, 0x0047, 0x0306},
    { 0x0120, 0x0047, 0x0307},
    { 0x01E6, 0x0047, 0x030C},
    { 0x0122, 0x0047, 0x0327},
    { 0x0124, 0x0048, 0x0302},
    { 0x1E22, 0x0048, 0x0307},
    { 0x1E26, 0x0048, 0x0308},
    { 0x021E, 0x0048, 0x030C},
    { 0x1E24, 0x0048, 0x0323},
    { 0x1E28, 0x0048, 0x0327},
    { 0x1E2A, 0x0048, 0x032E},
    { 0x00CC, 0x0049, 0x0300},
    { 0x00CD, 0x0049, 0x0301},
    { 0x00CE, 0x0049, 0x0302},
    { 0x0128, 0x0049, 0x0303},
    { 0x012A, 0x0049, 0x0304},
    { 0x012C, 0x0049, 0x0306},
    { 0x0130, 0x0049, 0x0307},
    { 0x00CF, 0x0049, 0x0308},
    { 0x1EC8, 0x0049, 0x0309},
    { 0x01CF, 0x0049, 0x030C},
    { 0x0208, 0x0049, 0x030F},
    { 0x020A, 0x0049, 0x0311},
    { 0x1ECA, 0x0049, 0x0323},
    { 0x012E, 0x0049, 0x0328},
    { 0x1E2C, 0x0049, 0x0330},
    { 0x0134, 0x004A, 0x0302},
    { 0x1E30, 0x004B, 0x0301},
    { 0x01E8, 0x004B, 0x030C},
    { 0x1E32, 0x004B, 0x0323},
    { 0x0136, 0x004B, 0x0327},
    { 0x1E34, 0x004B, 0x0331},
    { 0x0139, 0x004C, 0x0301},
    { 0x013D, 0x004C, 0x030C},
    { 0x1E36, 0x004C, 0x0323},
    { 0x013B, 0x004C, 0x0327},
    { 0x1E3C, 0x004C, 0x032D},
    { 0x1E3A, 0x004C, 0x0331},
    { 0x1E3E, 0x004D, 0x0301},
    { 0x1E40, 0x004D, 0x0307},
    { 0x1E42, 0x004D, 0x0323},
    { 0x01F8, 0x004E, 0x0300},
    { 0x0143, 0x004E, 0x0301},
    { 0x00D1, 0x004E, 0x0303},
    { 0x1E44, 0x004E, 0x0307},
    { 0x0147, 0x004E, 0x030C},
    { 0x1E46, 0x004E, 0x0323},
    { 0x0145, 0x004E, 0x0327},
    { 0x1E4A, 0x004E, 0x032D},
    { 0x1E48, 0x004E, 0x0331},
    { 0x00D2, 0x004F, 0x0300},
    { 0x00D3, 0x004F, 0x0301},
    { 0x00D4, 0x004F, 0x0302},
    { 0x00D5, 0x004F, 0x0303},
    { 0x014C, 0x004F, 0x0304},
    { 0x014E, 0x004F, 0x0306},
    { 0x022E, 0x004F, 0x0307},
    { 0x00D6, 0x004F, 0x0308},
    { 0x1ECE, 0x004F, 0x0309},
    { 0x0150, 0x004F, 0x030B},
    { 0x01D1, 0x004F, 0x030C},
    { 0x020C, 0x004F, 0x030F},
    { 0x020E, 0x004F, 0x0311},
    { 0x01A0, 0x004F, 0x031B},
    { 0x1ECC, 0x004F, 0x0323},
    { 0x01EA, 0x004F, 0x0328},
    { 0x1E54, 0x0050, 0x0301},
    { 0x1E56, 0x0050, 0x0307},
    { 0x0154, 0x0052, 0x0301},
    { 0x1E58, 0x0052, 0x0307},
    { 0x0158, 0x0052, 0x030C},
    { 0x0210, 0x0052, 0x030F},
    { 0x0212, 0x0052, 0x0311},
    { 0x1E5A, 0x0052, 0x0323},
    { 0x0156, 0x0052, 0x0327},
    { 0x1E5E, 0x0052, 0x0331},
    { 0x015A, 0x0053, 0x0301},
    { 0x015C, 0x0053, 0x0302},
    { 0x1E60, 0x0053, 0x0307},
    { 0x0160, 0x0053, 0x030C},
    { 0x1E62, 0x0053, 0x0323},
    { 0x0218, 0x0053, 0x0326},
    { 0x015E, 0x0053, 0x0327},
    { 0x1E6A, 0x0054, 0x0307},
    { 0x0164, 0x0054, 0x030C},
    { 0x1E6C, 0x0054, 0x0323},
    { 0x021A, 0x0054, 0x0326},
    { 0x0162, 0x0054, 0x0327},
    { 0x1E70, 0x0054, 0x032D},
    { 0x1E6E, 0x0054, 0x0331},
    { 0x00D9, 0x0055, 0x0300},
    { 0x00DA, 0x0055, 0x0301},
    { 0x00DB, 0x0055, 0x0302},
    { 0x0168, 0x0055, 0x0303},
    { 0x016A, 0x0055, 0x0304},
    { 0x016C, 0x0055, 0x0306},
    { 0x00DC, 0x0055, 0x0308},
    { 0x1EE6, 0x0055, 0x0309},
    { 0x016E, 0x0055, 0x030A},
    { 0x0170, 0x0055, 0x030B},
    { 0x01D3, 0x0055, 0x030C},
    { 0x0214, 0x0055, 0x030F},
    { 0x0216, 0x0055, 0x0311},
    { 0x01AF, 0x0055, 0x031B},
    { 0x1EE4, 0x0055, 0x0323},
    { 0x1E72, 0x0055, 0x0324},
    { 0x0172, 0x0055, 0x0328},
    { 0x1E76, 0x0055, 0x032D},
    { 0x1E74, 0x0055, 0x0330},
    { 0x1E7C, 0x0056, 0x0303},
    { 0x1E7E, 0x0056, 0x0323},
    { 0x1E80, 0x0057, 0x0300},
    { 0x1E82, 0x0057, 0x0301},
    { 0x0174, 0x0057, 0x0302},
    { 0x1E86, 0x0057, 0x0307},
    { 0x1E84, 0x0057, 0x0308},
    { 0x1E88, 0x0057, 0x0323},
    { 0x1E8A, 0x0058, 0x0307},
    { 0x1E8C, 0x0058, 0x0308},
    { 0x1EF2, 0x0059, 0x0300},
    { 0x00DD, 0x0059, 0x0301},
    { 0x0176, 0x0059, 0x0302},
    { 0x1EF8, 0x0059, 0x0303},
    { 0x0232, 0x0059, 0x0304},
    { 0x1E8E, 0x0059, 0x0307},
    { 0x0178, 0x0059, 0x0308},
    { 0x1EF6, 0x0059, 0x0309},
    { 0x1EF4, 0x0059, 0x0323},
    { 0x0179, 0x005A, 0x0301},
    { 0x1E90, 0x005A, 0x0302},
    { 0x017B, 0x005A, 0x0307},
    { 0x017D, 0x005A, 0x030C},
    { 0x1E92, 0x005A, 0x0323},
    { 0x1E94, 0x005A, 0x0331},
    { 0x00E0, 0x0061, 0x0300},
    { 0x00E1, 0x0061, 0x0301},
    { 0x00E2, 0x0061, 0x0302},
    { 0x00E3, 0x0061, 0x0303},
    { 0x0101, 0x0061, 0x0304},
    { 0x0103, 0x0061, 0x0306},
    { 0x0227, 0x0061, 0x0307},
    { 0x00E4, 0x0061, 0x0308},
    { 0x1EA3, 0x0061, 0x0309},
    { 0x00E5, 0x0061, 0x030A},
    { 0x01CE, 0x0061, 0x030C},
    { 0x0201, 0x0061, 0x030F},
    { 0x0203, 0x0061, 0x0311},
    { 0x1EA1, 0x0061, 0x0323},
    { 0x1E01, 0x0061, 0x0325},
    { 0x0105, 0x0061, 0x0328},
    { 0x1E03, 0x0062, 0x0307},
    { 0x1E05, 0x0062, 0x0323},
    { 0x1E07, 0x0062, 0x0331},
    { 0x0107, 0x0063, 0x0301},
    { 0x0109, 0x0063, 0x0302},
    { 0x010B, 0x0063, 0x0307},
    { 0x010D, 0x0063, 0x030C},
    { 0x00E7, 0x0063, 0x0327},
    { 0x1E0B, 0x0064, 0x0307},
    { 0x010F, 0x0064, 0x030C},
    { 0x1E0D, 0x0064, 0x0323},
    { 0x1E11, 0x0064, 0x0327},
    { 0x1E13, 0x0064, 0x032D},
    { 0x1E0F, 0x0064, 0x0331},
    { 0x00E8, 0x0065, 0x0300},
    { 0x00E9, 0x0065, 0x0301},
    { 0x00EA, 0x0065, 0x0302},
    { 0x1EBD, 0x0065, 0x0303},
    { 0x0113, 0x0065, 0x0304},
    { 0x0115, 0x0065, 0x0306},
    { 0x0117, 0x0065, 0x0307},
    { 0x00EB, 0x0065, 0x0308},
    { 0x1EBB, 0x0065, 0x0309},
    { 0x011B, 0x0065, 0x030C},
    { 0x0205, 0x0065, 0x030F},
    { 0x0207, 0x0065, 0x0311},
    { 0x1EB9, 0x0065, 0x0323},
    { 0x0229, 0x0065, 0x0327},
    { 0x0119, 0x0065, 0x0328},
    { 0x1E19, 0x0065, 0x032D},
    { 0x1E1B, 0x0065, 0x0330},
    { 0x1E1F, 0x0066, 0x0307},
    { 0x01F5, 0x0067, 0x0301},
    { 0x011D, 0x0067, 0x0302},
    { 0x1E21, 0x0067, 0x0304},
    { 0x011F, 0x0067, 0x0306},
    { 0x0121, 0x0067, 0x0307},
    { 0x01E7, 0x0067, 0x030C},
    { 0x0123, 0x0067, 0x0327},
    { 0x0125, 0x0068, 0x0302},
    { 0x1E23, 0x0068, 0x0307},
    { 0x1E27, 0x0068, 0x0308},
    { 0x021F, 0x0068, 0x030C},
    { 0x1E25, 0x0068, 0x0323},
    { 0x1E29, 0x0068, 0x0327},
    { 0x1E2B, 0x0068, 0x032E},
    { 0x1E96, 0x0068, 0x0331},
    { 0x00EC, 0x0069, 0x0300},
    { 0x00ED, 0x0069, 0x0301},
    { 0x00EE, 0x0069, 0x0302},
    { 0x0129, 0x0069, 0x0303},
    { 0x012B, 0x0069, 0x0304},
    { 0x012D, 0x0069, 0x0306},
    { 0x00EF, 0x0069, 0x0308},
    { 0x1EC9, 0x0069, 0x0309},
    { 0x01D0, 0x0069, 0x030C},
    { 0x0209, 0x0069, 0x030F},
    { 0x020B, 0x0069, 0x0311},
    { 0x1ECB, 0x0069, 0x0323},
    { 0x012F, 0x0069, 0x0328},
    { 0x1E2D, 0x0069, 0x0330},
    { 0x0135, 0x006A, 0x0302},
    { 0x01F0, 0x006A, 0x030C},
    { 0x1E31, 0x006B, 0x0301},
    { 0x01E9, 0x006B, 0x030C},
    { 0x1E33, 0x006B, 0x0323},
    { 0x0137, 0x006B, 0x0327},
    { 0x1E35, 0x006B, 0x0331},
    { 0x013A, 0x006C, 0x0301},
    { 0x013E, 0x006C, 0x030C},
    { 0x1E37, 0x006C, 0x0323},
    { 0x013C, 0x006C, 0x0327},
    { 0x1E3D, 0x006C, 0x032D},
    { 0x1E3B, 0x006C, 0x0331},
    { 0x1E3F, 0x006D, 0x0301},
    { 0x1E41, 0x006D, 0x0307},
    { 0x1E43, 0x006D, 0x0323},
    { 0x01F9, 0x006E, 0x0300},
    { 0x0144, 0x006E, 0x0301},
    { 0x00F1, 0x006E, 0x0303},
    { 0x1E45, 0x006E, 0x0307},
    { 0x0148, 0x006E, 0x030C},
    { 0x1E47, 0x006E, 0x0323},
    { 0x0146, 0x006E, 0x0327},
    { 0x1E4B, 0x006E, 0x032D},
    { 0x1E49, 0x006E, 0x0331},
    { 0x00F2, 0x006F, 0x0300},
    { 0x00F3, 0x006F, 0x0301},
    { 0x00F4, 0x006F, 0x0302},
    { 0x00F5, 0x006F, 0x0303},
    { 0x014D, 0x006F, 0x0304},
    { 0x014F, 0x006F, 0x0306},
    { 0x022F, 0x006F, 0x0307},
    { 0x00F6, 0x006F, 0x0308},
    { 0x1ECF, 0x006F, 0x0309},
    { 0x0151, 0x006F, 0x030B},
    { 0x01D2, 0x006F, 0x030C},
    { 0x020D, 0x006F, 0x030F},
    { 0x020F, 0x006F, 0x0311},
    { 0x01A1, 0x006F, 0x031B},
    { 0x1ECD, 0x006F, 0x0323},
    { 0x01EB, 0x006F, 0x0328},
    { 0x1E55, 0x0070, 0x0301},
    { 0x1E57, 0x0070, 0x0307},
    { 0x0155, 0x0072, 0x0301},
    { 0x1E59, 0x0072, 0x0307},
    { 0x0159, 0x0072, 0x030C},
    { 0x0211, 0x0072, 0x030F},
    { 0x0213, 0x0072, 0x0311},
    { 0x1E5B, 0x0072, 0x0323},
    { 0x0157, 0x0072, 0x0327},
    { 0x1E5F, 0x0072, 0x0331},
    { 0x015B, 0x0073, 0x0301},
    { 0x015D, 0x0073, 0x0302},
    { 0x1E61, 0x0073, 0x0307},
    { 0x0161, 0x0073, 0x030C},
    { 0x1E63, 0x0073, 0x0323},
    { 0x0219, 0x0073, 0x0326},
    { 0x015F, 0x0073, 0x0327},
    { 0x1E6B, 0x0074, 0x0307},
    { 0x1E97, 0x0074, 0x0308},
    { 0x0165, 0x0074, 0x030C},
    { 0x1E6D, 0x0074, 0x0323},
    { 0x021B, 0x0074, 0x0326},
    { 0x0163, 0x0074, 0x0327},
    { 0x1E71, 0x0074, 0x032D},
    { 0x1E6F, 0x0074, 0x0331},
    { 0x00F9, 0x0075, 0x0300},
    { 0x00FA, 0x0075, 0x0301},
    { 0x00FB, 0x0075, 0x0302},
    { 0x0169, 0x0075, 0x0303},
    { 0x016B, 0x0075, 0x0304},
    { 0x016D, 0x0075, 0x0306},
    { 0x00FC, 0x0075, 0x0308},
    { 0x1EE7, 0x0075, 0x0309},
    { 0x016F, 0x0075, 0x030A},
    { 0x0171, 0x0075, 0x030B},
    { 0x01D4, 0x0075, 0x030C},
    { 0x0215, 0x0075, 0x030F},
    { 0x0217, 0x0075, 0x0311},
    { 0x01B0, 0x0075, 0x031B},
    { 0x1EE5, 0x0075, 0x0323},
    { 0x1E73, 0x0075, 0x0324},
    { 0x0173, 0x0075, 0x0328},
    { 0x1E77, 0x0075, 0x032D},
    { 0x1E75, 0x0075, 0x0330},
    { 0x1E7D, 0x0076, 0x0303},
    { 0x1E7F, 0x0076, 0x0323},
    { 0x1E81, 0x0077, 0x0300},
    { 0x1E83, 0x0077, 0x0301},
    { 0x0175, 0x0077, 0x0302},
    { 0x1E87, 0x0077, 0x0307},
    { 0x1E85, 0x0077, 0x0308},
    { 0x1E98, 0x0077, 0x030A},
    { 0x1E89, 0x0077, 0x0323},
    { 0x1E8B, 0x0078, 0x0307},
    { 0x1E8D, 0x0078, 0x0308},
    { 0x1EF3, 0x0079, 0x0300},
    { 0x00FD, 0x0079, 0x0301},
    { 0x0177, 0x0079, 0x0302},
    { 0x1EF9, 0x0079, 0x0303},
    { 0x0233, 0x0079, 0x0304},
    { 0x1E8F, 0x0079, 0x0307},
    { 0x00FF, 0x0079, 0x0308},
    { 0x1EF7, 0x0079, 0x0309},
    { 0x1E99, 0x0079, 0x030A},
    { 0x1EF5, 0x0079, 0x0323},
    { 0x017A, 0x007A, 0x0301},
    { 0x1E91, 0x007A, 0x0302},
    { 0x017C, 0x007A, 0x0307},
    { 0x017E, 0x007A, 0x030C},
    { 0x1E93, 0x007A, 0x0323},
    { 0x1E95, 0x007A, 0x0331},
    { 0x1FED, 0x00A8, 0x0300},
    { 0x0385, 0x00A8, 0x0301},
    { 0x1FC1, 0x00A8, 0x0342},
    { 0x1EA6, 0x00C2, 0x0300},
    { 0x1EA4, 0x00C2, 0x0301},
    { 0x1EAA, 0x00C2, 0x0303},
    { 0x1EA8, 0x00C2, 0x0309},
    { 0x01DE, 0x00C4, 0x0304},
    { 0x01FA, 0x00C5, 0x0301},
    { 0x01FC, 0x00C6, 0x0301},
    { 0x01E2, 0x00C6, 0x0304},
    { 0x1E08, 0x00C7, 0x0301},
    { 0x1EC0, 0x00CA, 0x0300},
    { 0x1EBE, 0x00CA, 0x0301},
    { 0x1EC4, 0x00CA, 0x0303},
    { 0x1EC2, 0x00CA, 0x0309},
    { 0x1E2E, 0x00CF, 0x0301},
    { 0x1ED2, 0x00D4, 0x0300},
    { 0x1ED0, 0x00D4, 0x0301},
    { 0x1ED6, 0x00D4, 0x0303},
    { 0x1ED4, 0x00D4, 0x0309},
    { 0x1E4C, 0x00D5, 0x0301},
    { 0x022C, 0x00D5, 0x0304},
    { 0x1E4E, 0x00D5, 0x0308},
    { 0x022A, 0x00D6, 0x0304},
    { 0x01FE, 0x00D8, 0x0301},
    { 0x01DB, 0x00DC, 0x0300},
    { 0x01D7, 0x00DC, 0x0301},
    { 0x01D5, 0x00DC, 0x0304},
    { 0x01D9, 0x00DC, 0x030C},
    { 0x1EA7, 0x00E2, 0x0300},
    { 0x1EA5, 0x00E2, 0x0301},
    { 0x1EAB, 0x00E2, 0x0303},
    { 0x1EA9, 0x00E2, 0x0309},
    { 0x01DF, 0x00E4, 0x0304},
    { 0x01FB, 0x00E5, 0x0301},
    { 0x01FD, 0x00E6, 0x0301},
    { 0x01E3, 0x00E6, 0x0304},
    { 0x1E09, 0x00E7, 0x0301},
    { 0x1EC1, 0x00EA, 0x0300},
    { 0x1EBF, 0x00EA, 0x0301},
    { 0x1EC5, 0x00EA, 0x0303},
    { 0x1EC3, 0x00EA, 0x0309},
    { 0x1E2F, 0x00EF, 0x0301},
    { 0x1ED3, 0x00F4, 0x0300},
    { 0x1ED1, 0x00F4, 0x0301},
    { 0x1ED7, 0x00F4, 0x0303},
    { 0x1ED5, 0x00F4, 0x0309},
    { 0x1E4D, 0x00F5, 0x0301},
    { 0x022D, 0x00F5, 0x0304},
    { 0x1E4F, 0x00F5, 0x0308},
    { 0x022B, 0x00F6, 0x0304},
    { 0x01FF, 0x00F8, 0x0301},
    { 0x01DC, 0x00FC, 0x0300},
    { 0x01D8, 0x00FC, 0x0301},
    { 0x01D6, 0x00FC, 0x0304},
    { 0x01DA, 0x00FC, 0x030C},
    { 0x1EB0, 0x0102, 0x0300},
    { 0x1EAE, 0x0102, 0x0301},
    { 0x1EB4, 0x0102, 0x0303},
    { 0x1EB2, 0x0102, 0x0309},
    { 0x1EB1, 0x0103, 0x0300},
    { 0x1EAF, 0x0103, 0x0301},
    { 0x1EB5, 0x0103, 0x0303},
    { 0x1EB3, 0x0103, 0x0309},
    { 0x1E14, 0x0112, 0x0300},
    { 0x1E16, 0x0112, 0x0301},
    { 0x1E15, 0x0113, 0x0300},
    { 0x1E17, 0x0113, 0x0301},
    { 0x1E50, 0x014C, 0x0300},
    { 0x1E52, 0x014C, 0x0301},
    { 0x1E51, 0x014D, 0x0300},
    { 0x1E53, 0x014D, 0x0301},
    { 0x1E64, 0x015A, 0x0307},
    { 0x1E65, 0x015B, 0x0307},
    { 0x1E66, 0x0160, 0x0307},
    { 0x1E67, 0x0161, 0x0307},
    { 0x1E78, 0x0168, 0x0301},
    { 0x1E79, 0x0169, 0x0301},
    { 0x1E7A, 0x016A, 0x0308},
    { 0x1E7B, 0x016B, 0x0308},
    { 0x1E9B, 0x017F, 0x0307},
    { 0x1EDC, 0x01A0, 0x0300},
    { 0x1EDA, 0x01A0, 0x0301},
    { 0x1EE0, 0x01A0, 0x0303},
    { 0x1EDE, 0x01A0, 0x0309},
    { 0x1EE2, 0x01A0, 0x0323},
    { 0x1EDD, 0x01A1, 0x0300},
    { 0x1EDB, 0x01A1, 0x0301},
    { 0x1EE1, 0x01A1, 0x0303},
    { 0x1EDF, 0x01A1, 0x0309},
    { 0x1EE3, 0x01A1, 0x0323},
    { 0x1EEA, 0x01AF, 0x0300},
    { 0x1EE8, 0x01AF, 0x0301},
    { 0x1EEE, 0x01AF, 0x0303},
    { 0x1EEC, 0x01AF, 0x0309},
    { 0x1EF0, 0x01AF, 0x0323},
    { 0x1EEB, 0x01B0, 0x0300},
    { 0x1EE9, 0x01B0, 0x0301},
    { 0x1EEF, 0x01B0, 0x0303},
    { 0x1EED, 0x01B0, 0x0309},
    { 0x1EF1, 0x01B0, 0x0323},
    { 0x01EE, 0x01B7, 0x030C},
    { 0x01EC, 0x01EA, 0x0304},
    { 0x01ED, 0x01EB, 0x0304},
    { 0x01E0, 0x0226, 0x0304},
    { 0x01E1, 0x0227, 0x0304},
    { 0x1E1C, 0x0228, 0x0306},
    { 0x1E1D, 0x0229, 0x0306},
    { 0x0230, 0x022E, 0x0304},
    { 0x0231, 0x022F, 0x0304},
    { 0x01EF, 0x0292, 0x030C},
    { 0x0344, 0x0308, 0x0301},
    { 0x1FBA, 0x0391, 0x0300},
    { 0x0386, 0x0391, 0x0301},
    { 0x1FB9, 0x0391, 0x0304},
    { 0x1FB8, 0x0391, 0x0306},
    { 0x1F08, 0x0391, 0x0313},
    { 0x1F09, 0x0391, 0x0314},
    { 0x1FBC, 0x0391, 0x0345},
    { 0x1FC8, 0x0395, 0x0300},
    { 0x0388, 0x0395, 0x0301},
    { 0x1F18, 0x0395, 0x0313},
    { 0x1F19, 0x0395, 0x0314},
    { 0x1FCA, 0x0397, 0x0300},
    { 0x0389, 0x0397, 0x0301},
    { 0x1F28, 0x0397, 0x0313},
    { 0x1F29, 0x0397, 0x0314},
    { 0x1FCC, 0x0397, 0x0345},
    { 0x1FDA, 0x0399, 0x0300},
    { 0x038A, 0x0399, 0x0301},
    { 0x1FD9, 0x0399, 0x0304},
    { 0x1FD8, 0x0399, 0x0306},
    { 0x03AA, 0x0399, 0x0308},
    { 0x1F38, 0x0399, 0x0313},
    { 0x1F39, 0x0399, 0x0314},
    { 0x1FF8, 0x039F, 0x0300},
    { 0x038C, 0x039F, 0x0301},
    { 0x1F48, 0x039F, 0x0313},
    { 0x1F49, 0x039F, 0x0314},
    { 0x1FEC, 0x03A1, 0x0314},
    { 0x1FEA, 0x03A5, 0x0300},
    { 0x038E, 0x03A5, 0x0301},
    { 0x1FE9, 0x03A5, 0x0304},
    { 0x1FE8, 0x03A5, 0x0306},
    { 0x03AB, 0x03A5, 0x0308},
    { 0x1F59, 0x03A5, 0x0314},
    { 0x1FFA, 0x03A9, 0x0300},
    { 0x038F, 0x03A9, 0x0301},
    { 0x1F68, 0x03A9, 0x0313},
    { 0x1F69, 0x03A9, 0x0314},
    { 0x1FFC, 0x03A9, 0x0345},
    { 0x1FB4, 0x03AC, 0x0345},
    { 0x1FC4, 0x03AE, 0x0345},
    { 0x1F70, 0x03B1, 0x0300},
    { 0x03AC, 0x03B1, 0x0301},
    { 0x1FB1, 0x03B1, 0x0304},
    { 0x1FB0, 0x03B1, 0x0306},
    { 0x1F00, 0x03B1, 0x0313},
    { 0x1F01, 0x03B1, 0x0314},
    { 0x1FB6, 0x03B1, 0x0342},
    { 0x1FB3, 0x03B1, 0x0345},
    { 0x1F72, 0x03B5, 0x0300},
    { 0x03AD, 0x03B5, 0x0301},
    { 0x1F10, 0x03B5, 0x0313},
    { 0x1F11, 0x03B5, 0x0314},
    { 0x1F74, 0x03B7, 0x0300},
    { 0x03AE, 0x03B7, 0x0301},
    { 0x1F20, 0x03B7, 0x0313},
    { 0x1F21, 0x03B7, 0x0314},
    { 0x1FC6, 0x03B7, 0x0342},
    { 0x1FC3, 0x03B7, 0x0345},
    { 0x1F76, 0x03B9, 0x0300},
    { 0x03AF, 0x03B9, 0x0301},
    { 0x1FD1, 0x03B9, 0x0304},
    { 0x1FD0, 0x03B9, 0x0306},
    { 0x03CA, 0x03B9, 0x0308},
    { 0x1F30, 0x03B9, 0x0313},
    { 0x1F31, 0x03B9, 0x0314},
    { 0x1FD6, 0x03B9, 0x0342},
    { 0x1F78, 0x03BF, 0x0300},
    { 0x03CC, 0x03BF, 0x0301},
    { 0x1F40, 0x03BF, 0x0313},
    { 0x1F41, 0x03BF, 0x0314},
    { 0x1FE4, 0x03C1, 0x0313},
    { 0x1FE5, 0x03C1, 0x0314},
    { 0x1F7A, 0x03C5, 0x0300},
    { 0x03CD, 0x03C5, 0x0301},
    { 0x1FE1, 0x03C5, 0x0304},
    { 0x1FE0, 0x03C5, 0x0306},
    { 0x03CB, 0x03C5, 0x0308},
    { 0x1F50, 0x03C5, 0x0313},
    { 0x1F51, 0x03C5, 0x0314},
    { 0x1FE6, 0x03C5, 0x0342},
    { 0x1F7C, 0x03C9, 0x0300},
    { 0x03CE, 0x03C9, 0x0301},
    { 0x1F60, 0x03C9, 0x0313},
    { 0x1F61, 0x03C9, 0x0314},
    { 0x1FF6, 0x03C9, 0x0342},
    { 0x1FF3, 0x03C9, 0x0345},
    { 0x1FD2, 0x03CA, 0x0300},
    { 0x0390, 0x03CA, 0x0301},
    { 0x1FD7, 0x03CA, 0x0342},
    { 0x1FE2, 0x03CB, 0x0300},
    { 0x03B0, 0x03CB, 0x0301},
    { 0x1FE7, 0x03CB, 0x0342},
    { 0x1FF4, 0x03CE, 0x0345},
    { 0x03D3, 0x03D2, 0x0301},
    { 0x03D4, 0x03D2, 0x0308},
    { 0x0407, 0x0406, 0x0308},
    { 0x04D0, 0x0410, 0x0306},
    { 0x04D2, 0x0410, 0x0308},
    { 0x0403, 0x0413, 0x0301},
    { 0x0400, 0x0415, 0x0300},
    { 0x04D6, 0x0415, 0x0306},
    { 0x0401, 0x0415, 0x0308},
    { 0x04C1, 0x0416, 0x0306},
    { 0x04DC, 0x0416, 0x0308},
    { 0x04DE, 0x0417, 0x0308},
    { 0x040D, 0x0418, 0x0300},
    { 0x04E2, 0x0418, 0x0304},
    { 0x0419, 0x0418, 0x0306},
    { 0x04E4, 0x0418, 0x0308},
    { 0x040C, 0x041A, 0x0301},
    { 0x04E6, 0x041E, 0x0308},
    { 0x04EE, 0x0423, 0x0304},
    { 0x040E, 0x0423, 0x0306},
    { 0x04F0, 0x0423, 0x0308},
    { 0x04F2, 0x0423, 0x030B},
    { 0x04F4, 0x0427, 0x0308},
    { 0x04F8, 0x042B, 0x0308},
    { 0x04EC, 0x042D, 0x0308},
    { 0x04D1, 0x0430, 0x0306},
    { 0x04D3, 0x0430, 0x0308},
    { 0x0453, 0x0433, 0x0301},
    { 0x0450, 0x0435, 0x0300},
    { 0x04D7, 0x0435, 0x0306},
    { 0x0451, 0x0435, 0x0308},
    { 0x04C2, 0x0436, 0x0306},
    { 0x04DD, 0x0436, 0x0308},
    { 0x04DF, 0x0437, 0x0308},
    { 0x045D, 0x0438, 0x0300},
    { 0x04E3, 0x0438, 0x0304},
    { 0x0439, 0x0438, 0x0306},
    { 0x04E5, 0x0438, 0x0308},
    { 0x045C, 0x043A, 0x0301},
    { 0x04E7, 0x043E, 0x0308},
    { 0x04EF, 0x0443, 0x0304},
    { 0x045E, 0x0443, 0x0306},
    { 0x04F1, 0x0443, 0x0308},
    { 0x04F3, 0x0443, 0x030B},
    { 0x04F5, 0x0447, 0x0308},
    { 0x04F9, 0x044B, 0x0308},
    { 0x04ED, 0x044D, 0x0308},
    { 0x0457, 0x0456, 0x0308},
    { 0x0476, 0x0474, 0x030F},
    { 0x0477, 0x0475, 0x030F},
    { 0x04DA, 0x04D8, 0x0308},
    { 0x04DB, 0x04D9, 0x0308},
    { 0x04EA, 0x04E8, 0x0308},
    { 0x04EB, 0x04E9, 0x0308},
    { 0xFB2E, 0x05D0, 0x05B7},
    { 0xFB2F, 0x05D0, 0x05B8},
    { 0xFB30, 0x05D0, 0x05BC},
    { 0xFB31, 0x05D1, 0x05BC},
    { 0xFB4C, 0x05D1, 0x05BF},
    { 0xFB32, 0x05D2, 0x05BC},
    { 0xFB33, 0x05D3, 0x05BC},
    { 0xFB34, 0x05D4, 0x05BC},
    { 0xFB4B, 0x05D5, 0x05B9},
    { 0xFB35, 0x05D5, 0x05BC},
    { 0xFB36, 0x05D6, 0x05BC},
    { 0xFB38, 0x05D8, 0x05BC},
    { 0xFB1D, 0x05D9, 0x05B4},
    { 0xFB39, 0x05D9, 0x05BC},
    { 0xFB3A, 0x05DA, 0x05BC},
    { 0xFB3B, 0x05DB, 0x05BC},
    { 0xFB4D, 0x05DB, 0x05BF},
    { 0xFB3C, 0x05DC, 0x05BC},
    { 0xFB3E, 0x05DE, 0x05BC},
    { 0xFB40, 0x05E0, 0x05BC},
    { 0xFB41, 0x05E1, 0x05BC},
    { 0xFB43, 0x05E3, 0x05BC},
    { 0xFB44, 0x05E4, 0x05BC},
    { 0xFB4E, 0x05E4, 0x05BF},
    { 0xFB46, 0x05E6, 0x05BC},
    { 0xFB47, 0x05E7, 0x05BC},
    { 0xFB48, 0x05E8, 0x05BC},
    { 0xFB49, 0x05E9, 0x05BC},
    { 0xFB2A, 0x05E9, 0x05C1},
    { 0xFB2B, 0x05E9, 0x05C2},
    { 0xFB4A, 0x05EA, 0x05BC},
    { 0xFB1F, 0x05F2, 0x05B7},
    { 0x0622, 0x0627, 0x0653},
    { 0x0623, 0x0627, 0x0654},
    { 0x0625, 0x0627, 0x0655},
    { 0x0624, 0x0648, 0x0654},
    { 0x0626, 0x064A, 0x0654},
    { 0x06C2, 0x06C1, 0x0654},
    { 0x06D3, 0x06D2, 0x0654},
    { 0x06C0, 0x06D5, 0x0654},
    { 0x0958, 0x0915, 0x093C},
    { 0x0959, 0x0916, 0x093C},
    { 0x095A, 0x0917, 0x093C},
    { 0x095B, 0x091C, 0x093C},
    { 0x095C, 0x0921, 0x093C},
    { 0x095D, 0x0922, 0x093C},
    { 0x0929, 0x0928, 0x093C},
    { 0x095E, 0x092B, 0x093C},
    { 0x095F, 0x092F, 0x093C},
    { 0x0931, 0x0930, 0x093C},
    { 0x0934, 0x0933, 0x093C},
    { 0x09DC, 0x09A1, 0x09BC},
    { 0x09DD, 0x09A2, 0x09BC},
    { 0x09DF, 0x09AF, 0x09BC},
    { 0x09CB, 0x09C7, 0x09BE},
    { 0x09CC, 0x09C7, 0x09D7},
    { 0x0A59, 0x0A16, 0x0A3C},
    { 0x0A5A, 0x0A17, 0x0A3C},
    { 0x0A5B, 0x0A1C, 0x0A3C},
    { 0x0A5E, 0x0A2B, 0x0A3C},
    { 0x0A33, 0x0A32, 0x0A3C},
    { 0x0A36, 0x0A38, 0x0A3C},
    { 0x0B5C, 0x0B21, 0x0B3C},
    { 0x0B5D, 0x0B22, 0x0B3C},
    { 0x0B4B, 0x0B47, 0x0B3E},
    { 0x0B48, 0x0B47, 0x0B56},
    { 0x0B4C, 0x0B47, 0x0B57},
    { 0x0B94, 0x0B92, 0x0BD7},
    { 0x0BCA, 0x0BC6, 0x0BBE},
    { 0x0BCC, 0x0BC6, 0x0BD7},
    { 0x0BCB, 0x0BC7, 0x0BBE},
    { 0x0C48, 0x0C46, 0x0C56},
    { 0x0CC0, 0x0CBF, 0x0CD5},
    { 0x0CCA, 0x0CC6, 0x0CC2},
    { 0x0CC7, 0x0CC6, 0x0CD5},
    { 0x0CC8, 0x0CC6, 0x0CD6},
    { 0x0CCB, 0x0CCA, 0x0CD5},
    { 0x0D4A, 0x0D46, 0x0D3E},
    { 0x0D4C, 0x0D46, 0x0D57},
    { 0x0D4B, 0x0D47, 0x0D3E},
    { 0x0DDA, 0x0DD9, 0x0DCA},
    { 0x0DDC, 0x0DD9, 0x0DCF},
    { 0x0DDE, 0x0DD9, 0x0DDF},
    { 0x0DDD, 0x0DDC, 0x0DCA},
    { 0x0F69, 0x0F40, 0x0FB5},
    { 0x0F43, 0x0F42, 0x0FB7},
    { 0x0F4D, 0x0F4C, 0x0FB7},
    { 0x0F52, 0x0F51, 0x0FB7},
    { 0x0F57, 0x0F56, 0x0FB7},
    { 0x0F5C, 0x0F5B, 0x0FB7},
    { 0x0F73, 0x0F71, 0x0F72},
    { 0x0F75, 0x0F71, 0x0F74},
    { 0x0F81, 0x0F71, 0x0F80},
    { 0x0FB9, 0x0F90, 0x0FB5},
    { 0x0F93, 0x0F92, 0x0FB7},
    { 0x0F9D, 0x0F9C, 0x0FB7},
    { 0x0FA2, 0x0FA1, 0x0FB7},
    { 0x0FA7, 0x0FA6, 0x0FB7},
    { 0x0FAC, 0x0FAB, 0x0FB7},
    { 0x0F76, 0x0FB2, 0x0F80},
    { 0x0F78, 0x0FB3, 0x0F80},
    { 0x1026, 0x1025, 0x102E},
    { 0x1B06, 0x1B05, 0x1B35},
    { 0x1B08, 0x1B07, 0x1B35},
    { 0x1B0A, 0x1B09, 0x1B35},
    { 0x1B0C, 0x1B0B, 0x1B35},
    { 0x1B0E, 0x1B0D, 0x1B35},
    { 0x1B12, 0x1B11, 0x1B35},
    { 0x1B3B, 0x1B3A, 0x1B35},
    { 0x1B3D, 0x1B3C, 0x1B35},
    { 0x1B40, 0x1B3E, 0x1B35},
    { 0x1B41, 0x1B3F, 0x1B35},
    { 0x1B43, 0x1B42, 0x1B35},
    { 0x1E38, 0x1E36, 0x0304},
    { 0x1E39, 0x1E37, 0x0304},
    { 0x1E5C, 0x1E5A, 0x0304},
    { 0x1E5D, 0x1E5B, 0x0304},
    { 0x1E68, 0x1E62, 0x0307},
    { 0x1E69, 0x1E63, 0x0307},
    { 0x1EAC, 0x1EA0, 0x0302},
    { 0x1EB6, 0x1EA0, 0x0306},
    { 0x1EAD, 0x1EA1, 0x0302},
    { 0x1EB7, 0x1EA1, 0x0306},
    { 0x1EC6, 0x1EB8, 0x0302},
    { 0x1EC7, 0x1EB9, 0x0302},
    { 0x1ED8, 0x1ECC, 0x0302},
    { 0x1ED9, 0x1ECD, 0x0302},
    { 0x1F02, 0x1F00, 0x0300},
    { 0x1F04, 0x1F00, 0x0301},
    { 0x1F06, 0x1F00, 0x0342},
    { 0x1F80, 0x1F00, 0x0345},
    { 0x1F03, 0x1F01, 0x0300},
    { 0x1F05, 0x1F01, 0x0301},
    { 0x1F07, 0x1F01, 0x0342},
    { 0x1F81, 0x1F01, 0x0345},
    { 0x1F82, 0x1F02, 0x0345},
    { 0x1F83, 0x1F03, 0x0345},
    { 0x1F84, 0x1F04, 0x0345},
    { 0x1F85, 0x1F05, 0x0345},
    { 0x1F86, 0x1F06, 0x0345},
    { 0x1F87, 0x1F07, 0x0345},
    { 0x1F0A, 0x1F08, 0x0300},
    { 0x1F0C, 0x1F08, 0x0301},
    { 0x1F0E, 0x1F08, 0x0342},
    { 0x1F88, 0x1F08, 0x0345},
    { 0x1F0B, 0x1F09, 0x0300},
    { 0x1F0D, 0x1F09, 0x0301},
    { 0x1F0F, 0x1F09, 0x0342},
    { 0x1F89, 0x1F09, 0x0345},
    { 0x1F8A, 0x1F0A, 0x0345},
    { 0x1F8B, 0x1F0B, 0x0345},
    { 0x1F8C, 0x1F0C, 0x0345},
    { 0x1F8D, 0x1F0D, 0x0345},
    { 0x1F8E, 0x1F0E, 0x0345},
    { 0x1F8F, 0x1F0F, 0x0345},
    { 0x1F12, 0x1F10, 0x0300},
    { 0x1F14, 0x1F10, 0x0301},
    { 0x1F13, 0x1F11, 0x0300},
    { 0x1F15, 0x1F11, 0x0301},
    { 0x1F1A, 0x1F18, 0x0300},
    { 0x1F1C, 0x1F18, 0x0301},
    { 0x1F1B, 0x1F19, 0x0300},
    { 0x1F1D, 0x1F19, 0x0301},
    { 0x1F22, 0x1F20, 0x0300},
    { 0x1F24, 0x1F20, 0x0301},
    { 0x1F26, 0x1F20, 0x0342},
    { 0x1F90, 0x1F20, 0x0345},
    { 0x1F23, 0x1F21, 0x0300},
    { 0x1F25, 0x1F21, 0x0301},
    { 0x1F27, 0x1F21, 0x0342},
    { 0x1F91, 0x1F21, 0x0345},
    { 0x1F92, 0x1F22, 0x0345},
    { 0x1F93, 0x1F23, 0x0345},
    { 0x1F94, 0x1F24, 0x0345},
    { 0x1F95, 0x1F25, 0x0345},
    { 0x1F96, 0x1F26, 0x0345},
    { 0x1F97, 0x1F27, 0x0345},
    { 0x1F2A, 0x1F28, 0x0300},
    { 0x1F2C, 0x1F28, 0x0301},
    { 0x1F2E, 0x1F28, 0x0342},
    { 0x1F98, 0x1F28, 0x0345},
    { 0x1F2B, 0x1F29, 0x0300},
    { 0x1F2D, 0x1F29, 0x0301},
    { 0x1F2F, 0x1F29, 0x0342},
    { 0x1F99, 0x1F29, 0x0345},
    { 0x1F9A, 0x1F2A, 0x0345},
    { 0x1F9B, 0x1F2B, 0x0345},
    { 0x1F9C, 0x1F2C, 0x0345},
    { 0x1F9D, 0x1F2D, 0x0345},
    { 0x1F9E, 0x1F2E, 0x0345},
    { 0x1F9F, 0x1F2F, 0x0345},
    { 0x1F32, 0x1F30, 0x0300},
    { 0x1F34, 0x1F30, 0x0301},
    { 0x1F36, 0x1F30, 0x0342},
    { 0x1F33, 0x1F31, 0x0300},
    { 0x1F35, 0x1F31, 0x0301},
    { 0x1F37, 0x1F31, 0x0342},
    { 0x1F3A, 0x1F38, 0x0300},
    { 0x1F3C, 0x1F38, 0x0301},
    { 0x1F3E, 0x1F38, 0x0342},
    { 0x1F3B, 0x1F39, 0x0300},
    { 0x1F3D, 0x1F39, 0x0301},
    { 0x1F3F, 0x1F39, 0x0342},
    { 0x1F42, 0x1F40, 0x0300},
    { 0x1F44, 0x1F40, 0x0301},
    { 0x1F43, 0x1F41, 0x0300},
    { 0x1F45, 0x1F41, 0x0301},
    { 0x1F4A, 0x1F48, 0x0300},
    { 0x1F4C, 0x1F48, 0x0301},
    { 0x1F4B, 0x1F49, 0x0300},
    { 0x1F4D, 0x1F49, 0x0301},
    { 0x1F52, 0x1F50, 0x0300},
    { 0x1F54, 0x1F50, 0x0301},
    { 0x1F56, 0x1F50, 0x0342},
    { 0x1F53, 0x1F51, 0x0300},
    { 0x1F55, 0x1F51, 0x0301},
    { 0x1F57, 0x1F51, 0x0342},
    { 0x1F5B, 0x1F59, 0x0300},
    { 0x1F5D, 0x1F59, 0x0301},
    { 0x1F5F, 0x1F59, 0x0342},
    { 0x1F62, 0x1F60, 0x0300},
    { 0x1F64, 0x1F60, 0x0301},
    { 0x1F66, 0x1F60, 0x0342},
    { 0x1FA0, 0x1F60, 0x0345},
    { 0x1F63, 0x1F61, 0x0300},
    { 0x1F65, 0x1F61, 0x0301},
    { 0x1F67, 0x1F61, 0x0342},
    { 0x1FA1, 0x1F61, 0x0345},
    { 0x1FA2, 0x1F62, 0x0345},
    { 0x1FA3, 0x1F63, 0x0345},
    { 0x1FA4, 0x1F64, 0x0345},
    { 0x1FA5, 0x1F65, 0x0345},
    { 0x1FA6, 0x1F66, 0x0345},
    { 0x1FA7, 0x1F67, 0x0345},
    { 0x1F6A, 0x1F68, 0x0300},
    { 0x1F6C, 0x1F68, 0x0301},
    { 0x1F6E, 0x1F68, 0x0342},
    { 0x1FA8, 0x1F68, 0x0345},
    { 0x1F6B, 0x1F69, 0x0300},
    { 0x1F6D, 0x1F69, 0x0301},
    { 0x1F6F, 0x1F69, 0x0342},
    { 0x1FA9, 0x1F69, 0x0345},
    { 0x1FAA, 0x1F6A, 0x0345},
    { 0x1FAB, 0x1F6B, 0x0345},
    { 0x1FAC, 0x1F6C, 0x0345},
    { 0x1FAD, 0x1F6D, 0x0345},
    { 0x1FAE, 0x1F6E, 0x0345},
    { 0x1FAF, 0x1F6F, 0x0345},
    { 0x1FB2, 0x1F70, 0x0345},
    { 0x1FC2, 0x1F74, 0x0345},
    { 0x1FF2, 0x1F7C, 0x0345},
    { 0x1FB7, 0x1FB6, 0x0345},
    { 0x1FCD, 0x1FBF, 0x0300},
    { 0x1FCE, 0x1FBF, 0x0301},
    { 0x1FCF, 0x1FBF, 0x0342},
    { 0x1FC7, 0x1FC6, 0x0345},
    { 0x1FF7, 0x1FF6, 0x0345},
    { 0x1FDD, 0x1FFE, 0x0300},
    { 0x1FDE, 0x1FFE, 0x0301},
    { 0x1FDF, 0x1FFE, 0x0342},
    { 0x219A, 0x2190, 0x0338},
    { 0x219B, 0x2192, 0x0338},
    { 0x21AE, 0x2194, 0x0338},
    { 0x21CD, 0x21D0, 0x0338},
    { 0x21CF, 0x21D2, 0x0338},
    { 0x21CE, 0x21D4, 0x0338},
    { 0x2204, 0x2203, 0x0338},
    { 0x2209, 0x2208, 0x0338},
    { 0x220C, 0x220B, 0x0338},
    { 0x2224, 0x2223, 0x0338},
    { 0x2226, 0x2225, 0x0338},
    { 0x2241, 0x223C, 0x0338},
    { 0x2244, 0x2243, 0x0338},
    { 0x2247, 0x2245, 0x0338},
    { 0x2249, 0x2248, 0x0338},
    { 0x226D, 0x224D, 0x0338},
    { 0x2262, 0x2261, 0x0338},
    { 0x2270, 0x2264, 0x0338},
    { 0x2271, 0x2265, 0x0338},
    { 0x2274, 0x2272, 0x0338},
    { 0x2275, 0x2273, 0x0338},
    { 0x2278, 0x2276, 0x0338},
    { 0x2279, 0x2277, 0x0338},
    { 0x2280, 0x227A, 0x0338},
    { 0x2281, 0x227B, 0x0338},
    { 0x22E0, 0x227C, 0x0338},
    { 0x22E1, 0x227D, 0x0338},
    { 0x2284, 0x2282, 0x0338},
    { 0x2285, 0x2283, 0x0338},
    { 0x2288, 0x2286, 0x0338},
    { 0x2289, 0x2287, 0x0338},
    { 0x22E2, 0x2291, 0x0338},
    { 0x22E3, 0x2292, 0x0338},
    { 0x22AC, 0x22A2, 0x0338},
    { 0x22AD, 0x22A8, 0x0338},
    { 0x22AE, 0x22A9, 0x0338},
    { 0x22AF, 0x22AB, 0x0338},
    { 0x22EA, 0x22B2, 0x0338},
    { 0x22EB, 0x22B3, 0x0338},
    { 0x22EC, 0x22B4, 0x0338},
    { 0x22ED, 0x22B5, 0x0338},
    { 0x2ADC, 0x2ADD, 0x0338},
    { 0x3094, 0x3046, 0x3099},
    { 0x304C, 0x304B, 0x3099},
    { 0x304E, 0x304D, 0x3099},
    { 0x3050, 0x304F, 0x3099},
    { 0x3052, 0x3051, 0x3099},
    { 0x3054, 0x3053, 0x3099},
    { 0x3056, 0x3055, 0x3099},
    { 0x3058, 0x3057, 0x3099},
    { 0x305A, 0x3059, 0x3099},
    { 0x305C, 0x305B, 0x3099},
    { 0x305E, 0x305D, 0x3099},
    { 0x3060, 0x305F, 0x3099},
    { 0x3062, 0x3061, 0x3099},
    { 0x3065, 0x3064, 0x3099},
    { 0x3067, 0x3066, 0x3099},
    { 0x3069, 0x3068, 0x3099},
    { 0x3070, 0x306F, 0x3099},
    { 0x3071, 0x306F, 0x309A},
    { 0x3073, 0x3072, 0x3099},
    { 0x3074, 0x3072, 0x309A},
    { 0x3076, 0x3075, 0x3099},
    { 0x3077, 0x3075, 0x309A},
    { 0x3079, 0x3078, 0x3099},
    { 0x307A, 0x3078, 0x309A},
    { 0x307C, 0x307B, 0x3099},
    { 0x307D, 0x307B, 0x309A},
    { 0x309E, 0x309D, 0x3099},
    { 0x30F4, 0x30A6, 0x3099},
    { 0x30AC, 0x30AB, 0x3099},
    { 0x30AE, 0x30AD, 0x3099},
    { 0x30B0, 0x30AF, 0x3099},
    { 0x30B2, 0x30B1, 0x3099},
    { 0x30B4, 0x30B3, 0x3099},
    { 0x30B6, 0x30B5, 0x3099},
    { 0x30B8, 0x30B7, 0x3099},
    { 0x30BA, 0x30B9, 0x3099},
    { 0x30BC, 0x30BB, 0x3099},
    { 0x30BE, 0x30BD, 0x3099},
    { 0x30C0, 0x30BF, 0x3099},
    { 0x30C2, 0x30C1, 0x3099},
    { 0x30C5, 0x30C4, 0x3099},
    { 0x30C7, 0x30C6, 0x3099},
    { 0x30C9, 0x30C8, 0x3099},
    { 0x30D0, 0x30CF, 0x3099},
    { 0x30D1, 0x30CF, 0x309A},
    { 0x30D3, 0x30D2, 0x3099},
    { 0x30D4, 0x30D2, 0x309A},
    { 0x30D6, 0x30D5, 0x3099},
    { 0x30D7, 0x30D5, 0x309A},
    { 0x30D9, 0x30D8, 0x3099},
    { 0x30DA, 0x30D8, 0x309A},
    { 0x30DC, 0x30DB, 0x3099},
    { 0x30DD, 0x30DB, 0x309A},
    { 0x30F7, 0x30EF, 0x3099},
    { 0x30F8, 0x30F0, 0x3099},
    { 0x30F9, 0x30F1, 0x3099},
    { 0x30FA, 0x30F2, 0x3099},
    { 0x30FE, 0x30FD, 0x3099},
    { 0xFB2C, 0xFB49, 0x05C1},
    { 0xFB2D, 0xFB49, 0x05C2},
    { 0x105C9, 0x105D2, 0x0307},
    { 0x105E4, 0x105DA, 0x0307},
    { 0x1109A, 0x11099, 0x110BA},
    { 0x1109C, 0x1109B, 0x110BA},
    { 0x110AB, 0x110A5, 0x110BA},
    { 0x1112E, 0x11131, 0x11127},
    { 0x1112F, 0x11132, 0x11127},
    { 0x1134B, 0x11347, 0x1133E},
    { 0x1134C, 0x11347, 0x11357},
    { 0x11383, 0x11382, 0x113C9},
    { 0x11385, 0x11384, 0x113BB},
    { 0x1138E, 0x1138B, 0x113C2},
    { 0x11391, 0x11390, 0x113C9},
    { 0x113C7, 0x113C2, 0x113B8},
    { 0x113C5, 0x113C2, 0x113C2},
    { 0x113C8, 0x113C2, 0x113C9},
    { 0x114BC, 0x114B9, 0x114B0},
    { 0x114BB, 0x114B9, 0x114BA},
    { 0x114BE, 0x114B9, 0x114BD},
    { 0x115BA, 0x115B8, 0x115AF},
    { 0x115BB, 0x115B9, 0x115AF},
    { 0x11938, 0x11935, 0x11930},
    { 0x16121, 0x1611E, 0x1611E},
    { 0x16123, 0x1611E, 0x1611F},
    { 0x16125, 0x1611E, 0x16120},
    { 0x16122, 0x1611E, 0x16129},
    { 0x16126, 0x16121, 0x1611F},
    { 0x16128, 0x16121, 0x16120},
    { 0x16127, 0x16122, 0x1611F},
    { 0x16124, 0x16129, 0x1611F},
    { 0x16D69, 0x16D63, 0x16D67},
    { 0x16D68, 0x16D67, 0x16D67},
    { 0x16D6A, 0x16D69, 0x16D67},
    { 0x1D15E, 0x1D157, 0x1D165},
    { 0x1D15F, 0x1D158, 0x1D165},
    { 0x1D160, 0x1D15F, 0x1D16E},
    { 0x1D161, 0x1D15F, 0x1D16F},
    { 0x1D162, 0x1D15F, 0x1D170},
    { 0x1D163, 0x1D15F, 0x1D171},
    { 0x1D164, 0x1D15F, 0x1D172},
    { 0x1D1BB, 0x1D1B9, 0x1D165},
    { 0x1D1BC, 0x1D1BA, 0x1D165},
    { 0x1D1BD, 0x1D1BB, 0x1D16E},
    { 0x1D1BF, 0x1D1BB, 0x1D16F},
    { 0x1D1BE, 0x1D1BC, 0x1D16E},
    { 0x1D1C0, 0x1D1BC, 0x1D16F},
};

/* ---- generated: version.h ---- */
#define FCFT_VERSION "3.3.3"

/* ---- inlined: fcft.c ---- */

/* [amalgamation] fcft.h is included at the top of this file. */

#include <assert.h>
#include <byteswap.h>
#include <locale.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <threads.h>

#include <wchar.h>  /* TODO: remove */

#include <pthread.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MODULE_H
#include FT_LCD_FILTER_H
#include FT_TRUETYPE_TABLES_H
#include FT_SYNTHESIS_H
#include FT_TRUETYPE_TAGS_H
#include <fontconfig/fontconfig.h>

#if defined(FCFT_HAVE_HARFBUZZ)
 #include <harfbuzz/hb.h>
 #include <harfbuzz/hb-ft.h>
#endif
#if defined(FCFT_HAVE_UTF8PROC)
 #include <utf8proc.h>
#endif

/* [amalgamation] tllist.c is included at the top of this file. */

/* [amalgamation] LOG_MODULE was "fcft/svg" in the section above. */
#undef LOG_MODULE
#define LOG_MODULE "fcft"
#define LOG_ENABLE_DBG 0
/* [amalgamation] log.h is inlined above. */
/* [amalgamation] fcft/stride.h is inlined above. */

/* [amalgamation] emoji-data.h is inlined above. */
/* [amalgamation] unicode-compose-table.h is inlined above. */
/* [amalgamation] FCFT_VERSION is defined above. */

#if defined(FCFT_ENABLE_SVG_NANOSVG)
 /* [amalgamation] svg-backend-nanosvg.c is inlined above;
 * its nanosvg_hooks definition is visible here. */
#endif
#if defined(FCFT_ENABLE_SVG_LIBRSVG)
 #include "3rd-party/freetype-rsvg/rsvg-port.h"
#endif

#define min(x, y) ((x) < (y) ? (x) : (y))
#define max(x, y) ((x) > (y) ? (x) : (y))
#define ALEN(v) (sizeof(v) / sizeof((v)[0]))

static FT_Library ft_lib = NULL;
static mtx_t ft_lock;
static bool can_set_lcd_filter = false;

/* fcft_set_scaling_filter() is deprecated; -1 means use the per-font
   scaling filter */
static enum fcft_scaling_filter scaling_filter = -1;

static const size_t glyph_cache_initial_size = 256;
#if defined(FCFT_HAVE_HARFBUZZ)
static const size_t grapheme_cache_initial_size = 256;
#endif

#if defined(_DEBUG)
static size_t glyph_cache_lookups = 0;
static size_t glyph_cache_collisions = 0;

#if defined(FCFT_HAVE_HARFBUZZ)
static size_t grapheme_cache_lookups = 0;
static size_t grapheme_cache_collisions = 0;
#endif
#endif

static int cpwidth(uint32_t cp);

void fcft_log_init(enum fcft_log_colorize _colorize, bool _do_syslog,
                   enum fcft_log_class _log_level);

struct glyph_priv {
    struct fcft_glyph public;
    enum fcft_subpixel subpixel;
    bool valid;
};

struct grapheme_priv {
    struct fcft_grapheme public;

    size_t len;
    uint32_t *cluster;  /* ‘len’ characters */

    enum fcft_subpixel subpixel;
    bool valid;
};

struct instance {
    char *name;
    char *path;
    FT_Face face;
    int load_flags;

#if defined(FCFT_HAVE_HARFBUZZ)
    hb_font_t *hb_font;
    hb_buffer_t *hb_buf;
    hb_feature_t hb_feats[32];
    size_t hb_feats_count;
#endif

    bool antialias;
    bool embolden;
    bool is_color;
    int render_flags_normal;
    int render_flags_subpixel;

    FT_LcdFilter lcd_filter;

    double pixel_size_fixup; /* Scale factor - should only be used with ARGB32 glyphs */
    bool pixel_fixup_estimated;
    bool bgr;  /* True for FC_RGBA_BGR and FC_RGBA_VBGR */

    struct fcft_font metrics;
};

struct fallback {
    FcPattern *pattern;
    FcCharSet *charset;
    FcLangSet *langset;
    struct instance *font;

    /* User-requested size(s) - i.e. sizes from *base* pattern */
    double req_pt_size;
    double req_px_size;
};

struct font_priv {
    /* Must be first */
    struct fcft_font public;

    mtx_t lock;
    pthread_rwlock_t glyph_cache_lock;
    struct {
        struct glyph_priv **table;
        size_t size;
        size_t count;
    } glyph_cache;

#if defined(FCFT_HAVE_HARFBUZZ)
    pthread_rwlock_t grapheme_cache_lock;
    struct {
        struct grapheme_priv **table;
        size_t size;
        size_t count;
    } grapheme_cache;
#endif

    tll(struct fallback) fallbacks;

    struct fcft_font_options options;
    size_t ref_counter;
};

/* Global font cache */
struct fcft_font_cache_entry {
    uint64_t hash;

    char **names;
    char *attributes;
    size_t name_count;
    struct fcft_font_options options;

    struct font_priv *font;

    int waiters;
    cnd_t cond;
};
static tll(struct fcft_font_cache_entry) font_cache = tll_init();
static mtx_t font_cache_lock;

FCFT_EXPORT enum fcft_capabilities
fcft_capabilities(void)
{
    enum fcft_capabilities ret = 0;

#if defined(FCFT_HAVE_HARFBUZZ)
    ret |= FCFT_CAPABILITY_GRAPHEME_SHAPING;
#endif
#if defined(FCFT_HAVE_HARFBUZZ) && defined(FCFT_HAVE_UTF8PROC)
    ret |= FCFT_CAPABILITY_TEXT_RUN_SHAPING;
#endif
#if defined(FCFT_ENABLE_SVG_LIBRSVG) || defined(FCFT_ENABLE_SVG_NANOSVG)
    ret |= FCFT_CAPABILITY_SVG;
#endif

    return ret;
}

static const char *
ft_error_string(FT_Error err)
{
    #undef FTERRORS_H_
    #undef __FTERRORS_H__
    #define FT_ERRORDEF( e, v, s )  case e: return s;
    #define FT_ERROR_START_LIST     switch (err) {
    #define FT_ERROR_END_LIST       }
    #include FT_ERRORS_H
    return "unknown error";
}

FCFT_EXPORT bool
fcft_init(enum fcft_log_colorize colorize, bool do_syslog,
          enum fcft_log_class log_level)
{
    fcft_log_init(colorize, do_syslog, log_level);

    FT_Error ft_err = FT_Init_FreeType(&ft_lib);
    if (ft_err != FT_Err_Ok) {
        LOG_ERR("failed to initialize FreeType: %s",
                ft_error_string(ft_err));
        return false;
    }

#if defined(FCFT_ENABLE_SVG_NANOSVG)
    FT_Property_Set(ft_lib, "ot-svg", "svg-hooks", &nanosvg_hooks);
#elif defined(FCFT_ENABLE_SVG_LIBRSVG)
    FT_Property_Set(ft_lib, "ot-svg", "svg-hooks", &rsvg_hooks);
#endif

    FcInit();

    /*
     * Some FreeType builds use the older ClearType-style subpixel
     * rendering. This mode requires an LCD filter to be set, or it
     * will produce *severe* color fringes.
     *
     * Which subpixel rendering mode to use depends on a FreeType
     * build-time #define, FT_CONFIG_OPTION_SUBPIXEL_RENDERING. By
     * default, it is *unset*, meaning FreeType will use the newer
     * 'Harmony' subpixel rendering mode (i.e. disabling
     * FT_CONFIG_OPTION_SUBPIXEL_RENDERING does *not* disable subpixel
     * rendering).
     *
     * If defined, ClearType-style subpixel rendering is instead enabled.
     *
     * The FT_Library_SetLcdFilter() configures a library instance
     * global LCD filter. This call will *fail* if
     * FT_CONFIG_OPTION_SUBPIXEL_RENDERING has not been set.
     *
     * In theory, different fonts can have different LCD filters, and
     * for this reason we need to set the filter *each* time we need
     * to render a glyph. Since FT_Library_SetLcdFilter() is per
     * library instance, this means taking the library global lock.
     *
     * For performance reasons, we want to skip this altogether if we
     * know that the call will fail (i.e. when FreeType is using
     * Harmony). So, detect here in init(), whether we can set an LCD
     * filter or not.
     *
     * When rendering a glyph, we will only configure the LCD filter
     * (and thus take the library global lock) if we know we *can* set
     * the filter, and if we need to (the rendering mode includes
     * FT_RENDER_MODE_LCD{,_V}).
     */

    FT_Error err = FT_Library_SetLcdFilter(ft_lib, FT_LCD_FILTER_DEFAULT);
    can_set_lcd_filter = err == 0;
    LOG_DBG("can set LCD filter: %s (%d)", ft_error_string(err), err);

    if (can_set_lcd_filter)
        FT_Library_SetLcdFilter(ft_lib, FT_LCD_FILTER_NONE);

#if defined(FCFT_HAVE_HARFBUZZ)
    /* Not thread safe first time called */
    hb_language_get_default();
#endif

    mtx_init(&ft_lock, mtx_plain);
    mtx_init(&font_cache_lock, mtx_plain);
    return true;
}

FCFT_EXPORT void
fcft_fini(void)
{
    while (tll_length(font_cache) > 0) {
        struct fcft_font_cache_entry *e = &tll_front(font_cache);

        if (e->font == NULL) {
            for (size_t i = 0; i < e->name_count; i++)
                free(e->names[i]);
            free(e->names);
            free(e->attributes);
            tll_pop_front(font_cache);
        } else
            fcft_destroy(&e->font->public);
    }

    assert(tll_length(font_cache) == 0);

    mtx_destroy(&font_cache_lock);
    mtx_destroy(&ft_lock);

    FT_Done_FreeType(ft_lib);
    FcFini();

    LOG_DBG("glyph cache: lookups=%zu, collisions=%zu",
            glyph_cache_lookups, glyph_cache_collisions);

#if defined(FCFT_HAVE_HARFBUZZ)
    LOG_DBG("grapheme cache: lookups=%zu, collisions=%zu",
            grapheme_cache_lookups, grapheme_cache_collisions);
#endif
}

static bool
is_assertions_enabled(void)
{
#if defined(NDEBUG)
    return false;
#else
    return true;
#endif
}

static void
log_version_information(void)
{
    static bool has_already_logged = false;

    mtx_lock(&font_cache_lock);
    if (has_already_logged) {
        mtx_unlock(&font_cache_lock);
        return;
    }
    has_already_logged = true;
    mtx_unlock(&font_cache_lock);

    enum fcft_capabilities caps = fcft_capabilities();

    char caps_str[256];
    snprintf(
        caps_str, sizeof(caps_str),
        "%cgraphemes %cruns %csvg%s %cassertions",
        caps & FCFT_CAPABILITY_GRAPHEME_SHAPING ? '+' : '-',
        caps & FCFT_CAPABILITY_TEXT_RUN_SHAPING ? '+' : '-',
        caps & FCFT_CAPABILITY_SVG ? '+' : '-',
#if defined(FCFT_ENABLE_SVG_LIBRSVG)
        "(librsvg)",
#elif defined(FCFT_ENABLE_SVG_NANOSVG)
        "(nanosvg)",
#else
        "",
#endif
        is_assertions_enabled() ? '+' : '-');

    LOG_INFO("fcft: %s %s", FCFT_VERSION, caps_str);

    char deps_str[128];
    int deps_idx = 0;

    {
        int raw_version = FcGetVersion();

        /* See FC_VERSION in <fontconfig/fontconfig.h> */
        const int major = raw_version / 10000; raw_version %= 10000;
        const int minor = raw_version / 100; raw_version %= 100;
        const int patch = raw_version;

        deps_idx += snprintf(
            &deps_str[deps_idx], sizeof(deps_str) - deps_idx,
            "fontconfig: %d.%d.%d", major, minor, patch);
    }

    {
        int major, minor, patch;
        FT_Library_Version(ft_lib, &major, &minor, &patch);
        deps_idx += snprintf(
            &deps_str[deps_idx], sizeof(deps_str) - deps_idx,
            ", freetype: %d.%d.%d", major, minor, patch);
    }

#if defined(FCFT_HAVE_HARFBUZZ)
    deps_idx += snprintf(
        &deps_str[deps_idx], sizeof(deps_str) - deps_idx,
        ", harfbuzz: %s", hb_version_string());
#endif

#if defined(FCFT_HAVE_UTF8PROC)
    deps_idx += snprintf(
        &deps_str[deps_idx], sizeof(deps_str) - deps_idx,
        ", utf8proc: %s (Unicode %s)",
        utf8proc_version(), utf8proc_unicode_version());
#endif

    LOG_INFO("%.*s", deps_idx, deps_str);
}

FCFT_EXPORT bool
fcft_set_scaling_filter(enum fcft_scaling_filter filter)
{
    switch (filter) {
    case FCFT_SCALING_FILTER_NONE:
    case FCFT_SCALING_FILTER_NEAREST:
    case FCFT_SCALING_FILTER_BILINEAR:
    case FCFT_SCALING_FILTER_IMPULSE:
    case FCFT_SCALING_FILTER_BOX:
    case FCFT_SCALING_FILTER_LINEAR:
    case FCFT_SCALING_FILTER_CUBIC:
    case FCFT_SCALING_FILTER_GAUSSIAN:
    case FCFT_SCALING_FILTER_LANCZOS2:
    case FCFT_SCALING_FILTER_LANCZOS3:
    case FCFT_SCALING_FILTER_LANCZOS3_STRETCHED:
        scaling_filter = filter;
        return true;
    }

    return false;
}

static void
glyph_destroy_private(struct glyph_priv *glyph)
{
    if (glyph->valid) {
        void *image = pixman_image_get_data(glyph->public.pix);
        pixman_image_unref(glyph->public.pix);
        free(image);
    }

    free(glyph);
}

static void
glyph_destroy(const struct fcft_glyph *glyph)
{
    glyph_destroy_private((struct glyph_priv *)glyph);
}

static void
instance_destroy(struct instance *inst)
{
    if (inst == NULL)
        return;

#if defined(FCFT_HAVE_HARFBUZZ)
    hb_font_destroy(inst->hb_font);
    hb_buffer_destroy(inst->hb_buf);
#endif

    mtx_lock(&ft_lock);
    FT_Done_Face(inst->face);
    mtx_unlock(&ft_lock);

    free(inst->path);
    free(inst->name);
    free(inst);
}

static void
fallback_destroy(struct fallback *fallback)
{
    FcPatternDestroy(fallback->pattern);
    FcCharSetDestroy(fallback->charset);
    if (fallback->langset != NULL)
        FcLangSetDestroy(fallback->langset);
    instance_destroy(fallback->font);
}

static void
underline_strikeout_metrics(FT_Face ft_face, struct fcft_font *font)
{
    double y_scale = ft_face->size->metrics.y_scale / 65536.;
    double ascent = ft_face->size->metrics.ascender / 64.;
    double descent = ft_face->size->metrics.descender / 64.;

    double underline_position = ft_face->underline_position * y_scale / 64.;
    double underline_thickness = ft_face->underline_thickness * y_scale / 64.;

    if (underline_position == 0.) {
        LOG_DBG("estimating underline position and thickness");
        underline_thickness = fabs(descent / 5.);

        //underline_position = descent / 2.;           /* Alacritty's algorithm */
        underline_position = -2 * underline_thickness; /* My own */
    }

    /*
     * Position refers to the line's center, thus we need to take the
     * thickness into account to determine the line top.
     *
     * Since a *negative* number means the position is *under* the
     * baseline, we need to *add* half the width to adjust the
     * position "upwards".
     *
     * When rounding the thickness, take care not go below 1.0 as that
     * would make it invisible.
     */
    font->underline.position = trunc(underline_position + underline_thickness / 2.);
    font->underline.thickness = round(max(1., underline_thickness));

    LOG_DBG("underline: pos=%f, thick=%f -> pos=%f, pos=%d, thick=%d",
            underline_position, underline_thickness,
            underline_position + underline_thickness / 2.,
            font->underline.position, font->underline.thickness);

    double strikeout_position = 0., strikeout_thickness = 0.;
    TT_OS2 *os2 = FT_Get_Sfnt_Table(ft_face, ft_sfnt_os2);
    if (os2 != NULL) {
        strikeout_position = os2->yStrikeoutPosition * y_scale / 64.;
        strikeout_thickness = os2->yStrikeoutSize * y_scale / 64.;
    }

    if (strikeout_position == 0.) {
        LOG_DBG("estimating strikeout position and thickness");
        strikeout_thickness = underline_thickness;

        //strikeout_position = height / 2. + descent;                     /* Alacritty's algorithm */
        strikeout_position = 3. * ascent / 8. - underline_thickness / 2.; /* xterm's algorithm */
    }

    font->strikeout.position = trunc(strikeout_position + strikeout_thickness / 2.);
    font->strikeout.thickness = round(max(1., strikeout_thickness));

    LOG_DBG("strikeout: pos=%f, thick=%f -> pos=%f, pos=%d, thick=%d",
            strikeout_position, strikeout_thickness,
            strikeout_position + strikeout_thickness / 2.,
            font->strikeout.position, font->strikeout.thickness);
}

static FcPattern *
base_pattern_from_name(const char *name, FcFontSet **set)
{
    /* Fontconfig fails to parse floating point values unless locale
     * (LC_NUMERIC) is e.g C, or en_US.UTF-8 */

    locale_t c_locale = newlocale(LC_NUMERIC_MASK, "C", (locale_t)0);
    if (c_locale == (locale_t)0) {
        LOG_ERRNO("%s: failed to create temporary locale", name);
        return NULL;
    }

    locale_t old_locale = uselocale(c_locale);
    if (old_locale == (locale_t)0) {
        LOG_ERRNO("%s: failed to set temporary C locale", name);
        freelocale(c_locale);
        return NULL;
    }

    FcPattern *pattern = FcNameParse((const unsigned char *)name);

    /* Restore locale */
    uselocale(old_locale);
    freelocale(c_locale);

    if (pattern == NULL) {
        LOG_ERR("%s: failed to lookup font", name);
        return NULL;
    }

    if (!FcConfigSubstitute(NULL, pattern, FcMatchPattern)) {
        LOG_ERR("%s: failed to do config substitution", name);
        FcPatternDestroy(pattern);
        return NULL;
    }

    FcDefaultSubstitute(pattern);

    FcResult result;
    *set = FcFontSort(NULL, pattern, FcTrue, NULL, &result);
    if (result != FcResultMatch) {
        LOG_ERR("%s: failed to match font", name);
        FcPatternDestroy(pattern);
        return NULL;
    }

    return pattern;
}

static FcPattern *
pattern_from_font_set(FcPattern *base_pattern, FcFontSet *set, size_t idx)
{
    FcPattern *pattern = FcFontRenderPrepare(NULL, base_pattern, set->fonts[idx]);
    if (pattern == NULL) {
        LOG_ERR("failed to prepare 'final' pattern");
        return NULL;
    }

    return pattern;
}

static bool
instantiate_pattern(FcPattern *pattern, double req_pt_size, double req_px_size,
                    struct instance *font, bool is_primary)
{
    FcChar8 *face_file = NULL;
    if (FcPatternGetString(pattern, FC_FT_FACE, 0, &face_file) != FcResultMatch &&
        FcPatternGetString(pattern, FC_FILE, 0, &face_file) != FcResultMatch)
    {
        LOG_ERR("no face file path in pattern");
        return false;
    }

    double dpi;
    if (FcPatternGetDouble(pattern, FC_DPI, 0, &dpi) != FcResultMatch)
        dpi = 75;

    double size;
    if (FcPatternGetDouble(pattern, FC_SIZE, 0, &size) != FcResultMatch)
        LOG_WARN("%s: failed to get size", face_file);

    double pixel_size;
    if (FcPatternGetDouble(pattern, FC_PIXEL_SIZE, 0, &pixel_size) != FcResultMatch) {
        LOG_ERR("%s: failed to get pixel size", face_file);
        return false;
    }

    int face_index;
    if (FcPatternGetInteger(pattern, FC_INDEX, 0, &face_index) != FcResultMatch) {
        LOG_WARN("%s: failed to get face index", face_file);
        face_index = 0;
    }

    FcChar8 *full_name = NULL;
    if (FcPatternGetString(pattern, FC_FULLNAME, 0, &full_name) != FcResultMatch)
        LOG_WARN("failed to get full font name");

    mtx_lock(&ft_lock);
    FT_Face ft_face;
    FT_Error ft_err = FT_New_Face(ft_lib, (const char *)face_file, face_index, &ft_face);
    mtx_unlock(&ft_lock);
    if (ft_err != FT_Err_Ok) {
        LOG_ERR("%s: failed to create FreeType face; %s",
                face_file, ft_error_string(ft_err));
        return false;
    }

    /*
     * Using FT_Set_Char_Size() instead of FT_Set_Pixel_Sizes() allows
     * us to use "fractional" pixel values. This _does_ make a
     * difference.
     *
     * Since FT_Set_Char_Size() expects a size in *points*, not
     * pixels, we use a DPI of 72. This means a pixel have the same
     * size as a point.
     */
    if ((ft_err = FT_Set_Char_Size(ft_face, pixel_size * 64., 0, 72, 72))) {
        LOG_ERR("%s: failed to set character size: %s", face_file, ft_error_string(ft_err));
        goto err_done_face;
    }

    do {
        /*
         * Detect (and reject) COLRv1 fonts by reading the COLR table
         * and checking the version field.
         *
         * // Big-endian
         * struct COLRHeaderV0 {
         *     uint16_t version;
         *     uint16_t numBaseGlyphRecords;
         *     uint32_t baseGlyphRecordsOffset;
         *     uint32_t layerRecordsOffset;
         * };
         *
         * struct COLRHeaderV1 {
         *     struct COLRHeaderV0 v0;
         *     uint32_t clipListOffset;
         *     uint32_t varIndexMapOffset;
         *     uint32_t itemVariationStoreOffset;
         * };
         */

        uint16_t version;
        FT_ULong length = sizeof(version);

        if ((ft_err = FT_Load_Sfnt_Table(ft_face, TTAG_COLR, 0, (FT_Byte *)&version, &length)) != FT_Err_Ok) {
            /* Stay silent, and assume we failed simply because the table doesn't exist */
            //LOG_ERR("%s: failed to load COLR table: %s", face_file, FT_Error_String(ft_err));
            break;
        }

        if (length < sizeof(version)) {
            LOG_ERR("%s: failed to read version field from the COLR table", face_file);
            goto err_done_face;
        }

#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        version = bswap_16(version);
#endif

        LOG_DBG("%s: COLR: version=%d", version);

        if (version >= 1) {
            if (is_primary)
                LOG_ERR("%s: COLRv1 not supported", face_file);
            else
                LOG_WARN("%s: skipping, COLRv1 not supported", face_file);
            goto err_done_face;
        }
    } while (0);

    FcBool scalable;
    if (FcPatternGetBool(pattern, FC_SCALABLE, 0, &scalable) != FcResultMatch)
        scalable = FcTrue;

    FcBool outline;
    if (FcPatternGetBool(pattern, FC_OUTLINE, 0, &outline) != FcResultMatch)
        outline = FcTrue;

    FcBool is_color;
    if (FcPatternGetBool(pattern, FC_COLOR, 0, &is_color) != FcResultMatch)
        is_color = FcFalse;

    double pixel_fixup = 1.;
    bool fixup_estimated = false;
    if (FcPatternGetDouble(pattern, "pixelsizefixupfactor", 0, &pixel_fixup) != FcResultMatch) {
        /*
         * Force a fixup factor on scalable bitmap fonts (typically
         * emoji fonts). The fixup factor is
         *   requested-pixel-size / actual-pixels-size
         */
        if (scalable && !outline) {
            if (req_px_size < 0.)
                req_px_size = req_pt_size * dpi / 72.;

            pixel_fixup = req_px_size / ft_face->size->metrics.y_ppem;
            fixup_estimated = true;
            LOG_DBG("estimated pixel fixup factor to %f (from pixel size: %f)",
                    pixel_fixup, req_px_size);
        } else
            pixel_fixup = 1.;
    }

#if 0
    LOG_DBG("FIXED SIZES: %d", ft_face->num_fixed_sizes);
    for (int i = 0; i < ft_face->num_fixed_sizes; i++)
        LOG_DBG("  #%d: height=%d, y_ppem=%f", i, ft_face->available_sizes[i].height, ft_face->available_sizes[i].y_ppem / 64.);
#endif

    FcBool fc_hinting;
    if (FcPatternGetBool(pattern, FC_HINTING,0,  &fc_hinting) != FcResultMatch)
        fc_hinting = FcTrue;

    FcBool fc_antialias;
    if (FcPatternGetBool(pattern, FC_ANTIALIAS, 0, &fc_antialias) != FcResultMatch)
        fc_antialias = FcTrue;

    int fc_hintstyle;
    if (FcPatternGetInteger(pattern, FC_HINT_STYLE, 0, &fc_hintstyle) != FcResultMatch)
        fc_hintstyle = FC_HINT_SLIGHT;

    int fc_rgba;
    if (FcPatternGetInteger(pattern, FC_RGBA, 0, &fc_rgba) != FcResultMatch)
        fc_rgba = FC_RGBA_UNKNOWN;

    int load_flags = FT_LOAD_DEFAULT;
    int load_target = FT_LOAD_TARGET_NORMAL;

    if (!fc_antialias) {
        if (!fc_hinting || fc_hintstyle == FC_HINT_NONE)
            load_flags |= FT_LOAD_NO_HINTING;
        else
            load_target = FT_LOAD_TARGET_MONO;

        load_flags |= FT_LOAD_MONOCHROME;
    }

    else {
        if (!fc_hinting || fc_hintstyle == FC_HINT_NONE)
            load_flags |= FT_LOAD_NO_HINTING;

        else if (fc_hintstyle == FC_HINT_SLIGHT)
            load_target = FT_LOAD_TARGET_LIGHT;

        else if (fc_hintstyle == FC_HINT_MEDIUM)
            ;

        else if (fc_rgba == FC_RGBA_RGB || fc_rgba == FC_RGBA_BGR)
            load_target = FT_LOAD_TARGET_LCD;

        else if (fc_rgba == FC_RGBA_VRGB || fc_rgba == FC_RGBA_VBGR)
            load_target = FT_LOAD_TARGET_LCD_V;
    }

    FcBool fc_embeddedbitmap;
    if (FcPatternGetBool(pattern, FC_EMBEDDED_BITMAP, 0, &fc_embeddedbitmap) != FcResultMatch)
        fc_embeddedbitmap = FcTrue;

    if (!fc_embeddedbitmap && outline)
        load_flags |= FT_LOAD_NO_BITMAP;

    FcBool fc_autohint;
    if (FcPatternGetBool(pattern, FC_AUTOHINT, 0, &fc_autohint) != FcResultMatch)
        fc_autohint = FcFalse;

    if (fc_autohint)
        load_flags |= FT_LOAD_FORCE_AUTOHINT;

    int render_flags_normal, render_flags_subpixel;
    if (!fc_antialias)
        render_flags_normal = render_flags_subpixel = FT_RENDER_MODE_MONO;

    else {
        if (fc_rgba == FC_RGBA_RGB || fc_rgba == FC_RGBA_BGR) {
            render_flags_subpixel = FT_RENDER_MODE_LCD;
            render_flags_normal = FT_RENDER_MODE_NORMAL;
        }

        else if (fc_rgba == FC_RGBA_VRGB || fc_rgba == FC_RGBA_VBGR) {
            render_flags_subpixel = FT_RENDER_MODE_LCD_V;
            render_flags_normal = FT_RENDER_MODE_NORMAL;
        }

        else
            render_flags_normal = render_flags_subpixel = FT_RENDER_MODE_NORMAL;
    }

    int fc_lcdfilter;
    if (FcPatternGetInteger(pattern, FC_LCD_FILTER, 0, &fc_lcdfilter) != FcResultMatch)
        fc_lcdfilter = FC_LCD_DEFAULT;

    font->lcd_filter = FT_LCD_FILTER_DEFAULT;

    switch (fc_lcdfilter) {
    case FC_LCD_NONE:    font->lcd_filter = FT_LCD_FILTER_NONE; break;
    case FC_LCD_DEFAULT: font->lcd_filter = FT_LCD_FILTER_DEFAULT; break;
    case FC_LCD_LIGHT:   font->lcd_filter = FT_LCD_FILTER_LIGHT; break;
    case FC_LCD_LEGACY:  font->lcd_filter = FT_LCD_FILTER_LEGACY; break;
    }

    FcBool fc_embolden;
    if (FcPatternGetBool(pattern, FC_EMBOLDEN, 0, &fc_embolden) != FcResultMatch)
        fc_embolden = FcFalse;

    FcMatrix *fc_matrix;
    if (FcPatternGetMatrix(pattern, FC_MATRIX, 0, &fc_matrix) == FcResultMatch) {
        FT_Matrix m = {
            .xx = fc_matrix->xx * 0x10000,
            .xy = fc_matrix->xy * 0x10000,
            .yx = fc_matrix->yx * 0x10000,
            .yy = fc_matrix->yy * 0x10000,
        };
        FT_Set_Transform(ft_face, &m, NULL);
    }

    font->name = full_name != NULL ? strdup((char *)full_name) : NULL;
    font->path = strdup((char *)face_file);
    if (font->path == NULL) {
        free(font->name);
        free(font->path);
        goto err_done_face;
    }

    font->face = ft_face;
    font->load_flags = load_target | load_flags | FT_LOAD_COLOR;
    font->antialias = fc_antialias;
    font->embolden = fc_embolden;
    font->is_color = is_color;
    font->render_flags_normal = render_flags_normal;
    font->render_flags_subpixel = render_flags_subpixel;
    font->pixel_size_fixup = pixel_fixup;
    font->pixel_fixup_estimated = fixup_estimated;
    font->bgr = fc_rgba == FC_RGBA_BGR || fc_rgba == FC_RGBA_VBGR;

    /* For logging: e.g. "+ss01 -dlig" */
    char features[256] = {0};

#if defined(FCFT_HAVE_HARFBUZZ)
    font->hb_feats_count = 0;

    font->hb_font = hb_ft_font_create_referenced(ft_face);
    if (font->hb_font == NULL) {
        LOG_ERR("%s: failed to instantiate harfbuzz font", face_file);
        goto err_free_path;
    }

    font->hb_buf = hb_buffer_create();
    if (font->hb_buf == NULL) {
        LOG_ERR("%s: failed to instantiate harfbuzz buffer", face_file);
        goto err_hb_font_destroy;
    }

    for (size_t feat_no = 0; feat_no < ALEN(font->hb_feats); feat_no++) {
        FcChar8 *fc_feat;
        if (FcPatternGetString(
            pattern, FC_FONT_FEATURES, feat_no, &fc_feat) != FcResultMatch)
        {
            break;
        }

        hb_feature_t *feat = &font->hb_feats[font->hb_feats_count];

        if (!hb_feature_from_string((const char *)fc_feat, -1, feat))
            continue;

        const char tag[4] = {
            (feat->tag >> 24) & 0xff,
            (feat->tag >> 16) & 0xff,
            (feat->tag >> 8) & 0xff,
            (feat->tag >> 0) & 0xff,
        };

        size_t ofs = font->hb_feats_count * 6;
        snprintf(&features[ofs], sizeof(features) - ofs,
                 " %c%.4s", feat->value ? '+' : '-', tag);

        LOG_DBG("feature: %.4s=%s", tag, feat->value ? "on" : "off");
        font->hb_feats_count++;
    }
#endif

    double max_x_advance = ft_face->size->metrics.max_advance / 64.;
    double max_y_advance = ft_face->size->metrics.height / 64.;
    double height = ft_face->size->metrics.height / 64.;
    double descent = ft_face->size->metrics.descender / 64.;
    double ascent = ft_face->size->metrics.ascender / 64.;

    font->metrics.height = ceil(height * font->pixel_size_fixup);
    font->metrics.descent = ceil(-descent * font->pixel_size_fixup);
    font->metrics.ascent = ceil(ascent * font->pixel_size_fixup);
    font->metrics.max_advance.x = ceil(max_x_advance * font->pixel_size_fixup);
    font->metrics.max_advance.y = ceil(max_y_advance * font->pixel_size_fixup);
    font->metrics.antialias = fc_antialias;
    font->metrics.subpixel = !fc_antialias
        ? FCFT_SUBPIXEL_NONE
        : (fc_rgba == FC_RGBA_RGB ? FCFT_SUBPIXEL_HORIZONTAL_RGB :
           fc_rgba == FC_RGBA_BGR ? FCFT_SUBPIXEL_HORIZONTAL_BGR :
           fc_rgba == FC_RGBA_VRGB ? FCFT_SUBPIXEL_VERTICAL_RGB :
           fc_rgba == FC_RGBA_VBGR ? FCFT_SUBPIXEL_VERTICAL_BGR :
           FCFT_SUBPIXEL_NONE);
    font->metrics.name = font->name;

    underline_strikeout_metrics(ft_face, &font->metrics);

#if defined(LOG_ENABLE_DBG) && LOG_ENABLE_DBG
    LOG_DBG("%s: size=%.2fpt/%.2fpx, dpi=%.2f, fixup-factor: %.4f, "
            "line-height: %dpx, ascent: %dpx, descent: %dpx, "
            "x-advance (max): %dpx, features:%s",
            font->path, size, pixel_size, dpi, font->pixel_size_fixup,
            font->metrics.height, font->metrics.ascent, font->metrics.descent,
            font->metrics.max_advance.x, features);
#else
    LOG_INFO("%s: size=%.2fpt/%.2fpx, dpi=%.2f%s",
             font->path, size, pixel_size, dpi, features);
#endif

    return true;

#if defined(FCFT_HAVE_HARFBUZZ)
err_hb_font_destroy:
    hb_font_destroy(font->hb_font);
err_free_path:
    free(font->path);
    free(font->name);
#endif

err_done_face:
    mtx_lock(&ft_lock);
    FT_Done_Face(ft_face);
    mtx_unlock(&ft_lock);
    return false;
}

static uint64_t
sdbm_hash(const char *s)
{
    uint64_t hash = 0;

    for (; *s != '\0'; s++) {
        int c = *s;
        hash = c + (hash << 6) + (hash << 16) - hash;
    }

    return hash;
}

static uint64_t
font_hash(size_t count, const char *names[static count], const char *attributes,
          const struct fcft_font_options *options)
{
    uint64_t hash = 0;
    for (size_t i = 0; i < count; i++)
        hash ^= sdbm_hash(names[i]);

    if (attributes != NULL)
        hash ^= sdbm_hash(attributes);

    _Static_assert(sizeof(*options) % 8 == 0, "struct fcft_font_options not a multiple of 8 bytes");

    for (size_t i = 0; i < sizeof(*options) / 8; i++) {
        const uint64_t v = ((const uint16_t *)options)[i];
        hash ^= v;
    }

    return hash;
}

static const struct fcft_font_options default_font_options = {
    .scaling_filter = FCFT_SCALING_FILTER_CUBIC,
    .emoji_presentation = FCFT_EMOJI_PRESENTATION_DEFAULT,
    .color_glyphs = {
        .srgb_decode = false,
        .format = PIXMAN_a8r8g8b8,
    },
};

FCFT_EXPORT struct fcft_font_options *
fcft_font_options_create(void)
{
    struct fcft_font_options *ret = calloc(1, sizeof(*ret));
    *ret = default_font_options;
    return ret;
}

FCFT_EXPORT void
fcft_font_options_destroy(struct fcft_font_options *options)
{
    free(options);
}

FCFT_EXPORT struct fcft_font *
fcft_from_name(size_t count, const char *names[static count],
               const char *attributes)
{
    return fcft_from_name2(count, names, attributes, NULL);
}


FCFT_EXPORT struct fcft_font *
fcft_from_name2(
    size_t count, const char *names[static count], const char *attributes,
    const struct fcft_font_options *options)
{
    if (ft_lib == NULL) {
        LOG_ERR("fcft_init() not called");
        return NULL;
    }

    log_version_information();

    if (count == 0)
        return NULL;

    if (options == NULL)
        options = &default_font_options;

#if 0
    if (options->color_glyphs.format != PIXMAN_a8r8g8b8 &&
        options->color_glyphs.format != PIXMAN_a2r10g10b10 &&
        options->color_glyphs.format != PIXMAN_a2b10g10r10)
    {
        /* Unsupported format */
        return NULL;
    }
#endif
    uint64_t hash = font_hash(count, names, attributes, options);
    struct fcft_font_cache_entry *cache_entry = NULL;

    mtx_lock(&font_cache_lock);
    tll_foreach(font_cache, it) {
        if (it->item.hash != hash)
            continue;

        if (memcmp(&it->item.options, options, sizeof(*options)) != 0)
            continue;

        if (it->item.name_count != count)
            continue;

        if ((attributes == NULL && it->item.attributes != NULL) ||
            (attributes != NULL && it->item.attributes == NULL))
        {
            continue;
        }

        if (attributes != NULL &&
            strcmp(it->item.attributes, attributes) != 0)
        {
            continue;
        }

        for (size_t i = 0; i < count; i++) {
            if (strcmp(it->item.names[i], names[i]) != 0)
                continue;
        }

        struct fcft_font_cache_entry *e = &it->item;

        if (e->font != (void *)(uintptr_t)-1) {
            /* Font has already been fully initialized */

            if (e->font != NULL) {
                mtx_lock(&e->font->lock);
                e->font->ref_counter++;
                mtx_unlock(&e->font->lock);
            }

            mtx_unlock(&font_cache_lock);
            return e->font != NULL ? &e->font->public : NULL;
        }

        /*
         * Cache entry is only a reservation - font hasn't yet
         * been initialized.
         */

        /* Let instantiating thread know (yet) another thread
         * wants a reference to it */
        e->waiters++;

        while (e->font == (void *)(uintptr_t)-1)
            cnd_wait(&e->cond, &font_cache_lock);
        mtx_unlock(&font_cache_lock);
        return e->font == NULL ? NULL : &e->font->public;
    }

    /* Pre-allocate entry */
    tll_push_back(
        font_cache,
        ((struct fcft_font_cache_entry){.hash = hash, .font = (void *)(uintptr_t)-1}));

    cache_entry = &tll_back(font_cache);

    cache_entry->name_count = count;
    cache_entry->names = malloc(count * sizeof(char *));
    cache_entry->attributes = attributes != NULL ? strdup(attributes) : NULL;
    memcpy(&cache_entry->options, options, sizeof(*options));

    for (size_t i = 0; i < count; i++)
        cache_entry->names[i] = strdup(names[i]);

    if (cnd_init(&cache_entry->cond) != thrd_success) {
        LOG_ERR("%s: failed to instantiate font cache condition variable", names[0]);
        tll_pop_back(font_cache);
        mtx_unlock(&font_cache_lock);
        return NULL;
    }
    mtx_unlock(&font_cache_lock);

    struct font_priv *font = NULL;

    bool have_attrs = attributes != NULL && strlen(attributes) > 0;
    size_t attr_len = have_attrs ? strlen(attributes) + 1 : 0;

    tll(struct fallback) fc_fallbacks = tll_init();

    bool first = true;
    for (size_t i = 0; i < count; i++) {
        const char *base_name = names[i];

        char name[strlen(base_name) + attr_len + 1];
        strcpy(name, base_name);
        if (have_attrs) {
            strcat(name, ":");
            strcat(name, attributes);
        }

        FcFontSet *set;
        FcPattern *base_pattern = base_pattern_from_name(name, &set);
        if (base_pattern == NULL)
            break;

        FcPattern *pattern = pattern_from_font_set(base_pattern, set, 0);
        if (pattern == NULL)
            break;

        FcCharSet *charset;
        if (FcPatternGetCharSet(base_pattern, FC_CHARSET, 0, &charset) != FcResultMatch &&
            FcPatternGetCharSet(pattern, FC_CHARSET, 0, &charset) != FcResultMatch)
        {
            LOG_ERR("%s: failed to get charset", name);
            FcPatternDestroy(pattern);
            FcPatternDestroy(base_pattern);
            FcFontSetDestroy(set);
            break;
        }

        FcLangSet *langset;
        if (FcPatternGetLangSet(pattern, FC_LANG, 0, &langset) != FcResultMatch)
            langset = NULL;

        double req_px_size = -1., req_pt_size = -1.;
        FcPatternGetDouble(base_pattern, FC_PIXEL_SIZE, 0, &req_px_size);
        FcPatternGetDouble(base_pattern, FC_SIZE, 0, &req_pt_size);

        if (first) {
            first = false;

            bool lock_failed = true;
            bool glyph_cache_lock_failed = true;
            bool grapheme_cache_lock_failed = true;
            bool pattern_failed = true;

            font = calloc(1, sizeof(*font));
            if (font == NULL)
                goto fc_destroy;

            if (mtx_init(&font->lock, mtx_plain) != thrd_success)
                LOG_WARN("%s: failed to instantiate mutex", name);
            else
                lock_failed = false;

            if (pthread_rwlock_init(&font->glyph_cache_lock, NULL) != 0)
                LOG_WARN("%s: failed to instantiate glyph cache rwlock", name);
            else
                glyph_cache_lock_failed = false;

            struct instance *primary = malloc(sizeof(*primary));
            if (primary == NULL ||
                !instantiate_pattern(pattern, req_pt_size, req_px_size, primary, true))
            {
                ;
            } else
                pattern_failed = false;

            struct glyph_priv **glyph_cache_table = calloc(
                glyph_cache_initial_size, sizeof(glyph_cache_table[0]));

#if defined(FCFT_HAVE_HARFBUZZ)
            if (pthread_rwlock_init(&font->grapheme_cache_lock, NULL) != 0)
                LOG_WARN("%s: failed to instantiate grapheme cache rwlock", name);
            else
                grapheme_cache_lock_failed = false;

            struct grapheme_priv **grapheme_cache_table = calloc(
                grapheme_cache_initial_size, sizeof(grapheme_cache_table[0]));
#else
            struct grapheme_priv **grapheme_cache_table = NULL;
            grapheme_cache_lock_failed = false;
#endif

            /* Handle failure(s) */
            if (lock_failed || glyph_cache_lock_failed ||
                grapheme_cache_lock_failed || pattern_failed ||
                glyph_cache_table == NULL
#if defined(FCFT_HAVE_HARFBUZZ)
                || grapheme_cache_table == NULL
#endif
                )
            {
                if (!lock_failed)
                    mtx_destroy(&font->lock);
                if (!glyph_cache_lock_failed)
                    pthread_rwlock_destroy(&font->glyph_cache_lock);
#if defined(FCFT_HAVE_HARFBUZZ)
                if (!grapheme_cache_lock_failed)
                    pthread_rwlock_destroy(&font->grapheme_cache_lock);
#endif
                free(primary);
                free(font);
                font = NULL;
                free(glyph_cache_table);
                free(grapheme_cache_table);
fc_destroy:
                FcPatternDestroy(pattern);
                FcPatternDestroy(base_pattern);
                FcFontSetDestroy(set);
                break;
            }

            font->ref_counter = 1;
            font->glyph_cache.size = glyph_cache_initial_size;
            font->glyph_cache.count = 0;
            font->glyph_cache.table = glyph_cache_table;
            font->options = *options;
            font->public = primary->metrics;

#if defined(FCFT_HAVE_HARFBUZZ)
            font->grapheme_cache.size = grapheme_cache_initial_size;
            font->grapheme_cache.count = 0;
            font->grapheme_cache.table = grapheme_cache_table;
#endif

            tll_push_back(font->fallbacks, ((struct fallback){
                        .pattern = pattern,
                        .charset = FcCharSetCopy(charset),
                        .langset = langset != NULL ? FcLangSetCopy(langset) : NULL,
                        .font = primary,
                        .req_px_size = req_px_size,
                        .req_pt_size = req_pt_size}));

            for (size_t i = 1; i < set->nfont; i++) {
                FcPattern *fallback_pattern = pattern_from_font_set(base_pattern, set, i);
                if (fallback_pattern == NULL)
                    continue;

                FcCharSet *fallback_charset;
                if (FcPatternGetCharSet(base_pattern, FC_CHARSET, 0, &fallback_charset) != FcResultMatch &&
                    FcPatternGetCharSet(fallback_pattern, FC_CHARSET, 0, &fallback_charset) != FcResultMatch)
                {
                    LOG_ERR("%s: failed to get charset", name);
                    FcPatternDestroy(fallback_pattern);
                    continue;
                }

                FcLangSet *fallback_langset;
                if (FcPatternGetLangSet(fallback_pattern, FC_LANG, 0, &fallback_langset) != FcResultMatch)
                    fallback_langset = NULL;

                FcPatternGetDouble(base_pattern, FC_PIXEL_SIZE, 0, &req_px_size);
                FcPatternGetDouble(base_pattern, FC_SIZE, 0, &req_pt_size);

                tll_push_back(fc_fallbacks, ((struct fallback){
                            .pattern = fallback_pattern,
                            .charset = FcCharSetCopy(fallback_charset),
                            .langset = fallback_langset != NULL ? FcLangSetCopy(fallback_langset) : NULL,
                            .req_px_size = req_px_size,
                            .req_pt_size = req_pt_size}));
            }

        } else {
            assert(font != NULL);
            tll_push_back(font->fallbacks, ((struct fallback){
                        .pattern = pattern,
                        .charset = FcCharSetCopy(charset),
                        .langset = langset != NULL ? FcLangSetCopy(langset) : NULL,
                        .req_px_size = req_px_size,
                        .req_pt_size = req_pt_size}));
        }

        FcFontSetDestroy(set);
        FcPatternDestroy(base_pattern);
    }

    /* Append fontconfig-based fallbacks at the end of our fallback list */
    if (font != NULL) {
        tll_foreach(fc_fallbacks, it)
            tll_push_back(font->fallbacks, it->item);
        tll_free(fc_fallbacks);
    }

    mtx_lock(&font_cache_lock);
    cache_entry->font = font;
    if (cache_entry->font != NULL)
        cache_entry->font->ref_counter += cache_entry->waiters;
    cnd_broadcast(&cache_entry->cond);
    mtx_unlock(&font_cache_lock);

    assert(font == NULL || (void *)&font->public == (void *)font);
    return font != NULL ? &font->public : NULL;
}

FCFT_EXPORT struct fcft_font *
fcft_clone(const struct fcft_font *_font)
{
    if (_font == NULL)
        return NULL;

    struct font_priv *font = (struct font_priv *)_font;

    mtx_lock(&font->lock);
    {
        assert(font->ref_counter >= 1);
        font->ref_counter++;
    }
    mtx_unlock(&font->lock);

    return &font->public;
}

static bool
glyph_for_index(const struct instance *inst, uint32_t index,
                enum fcft_subpixel subpixel,
                const struct fcft_font_options *options,
                struct glyph_priv *glyph)
{
    glyph->valid = false;
    glyph->subpixel = subpixel;

    pixman_image_t *pix = NULL;
    uint8_t *data = NULL;

    FT_Error err;
    if ((err = FT_Load_Glyph(inst->face, index, inst->load_flags)) != FT_Err_Ok) {
        LOG_ERR("%s: failed to load glyph #%d: %s",
                inst->path, index, ft_error_string(err));
        goto err;
    }

    if (inst->embolden && inst->face->glyph->format == FT_GLYPH_FORMAT_OUTLINE)
        FT_GlyphSlot_Embolden(inst->face->glyph);

    int render_flags;
    bool bgr;

    if (inst->antialias) {
        switch (subpixel) {
        case FCFT_SUBPIXEL_NONE:
            render_flags = inst->render_flags_normal;
            bgr = false;
            break;

        case FCFT_SUBPIXEL_HORIZONTAL_RGB:
        case FCFT_SUBPIXEL_HORIZONTAL_BGR:
            render_flags = FT_RENDER_MODE_LCD;
            bgr = subpixel == FCFT_SUBPIXEL_HORIZONTAL_BGR;
            break;

        case FCFT_SUBPIXEL_VERTICAL_RGB:
        case FCFT_SUBPIXEL_VERTICAL_BGR:
            render_flags = FT_RENDER_MODE_LCD_V;
            bgr = subpixel == FCFT_SUBPIXEL_VERTICAL_BGR;
            break;

        case FCFT_SUBPIXEL_DEFAULT:
        default:
            render_flags = inst->render_flags_subpixel;
            bgr = inst->bgr;
            break;
        }
    } else {
        render_flags = inst->render_flags_normal;
        bgr = false;
    }

#if FREETYPE_MAJOR >= 3 || (FREETYPE_MAJOR >= 2 && FREETYPE_MINOR >= 12)
    if (inst->face->glyph->format == FT_GLYPH_FORMAT_SVG) {
        /* Up to, and include, 2.12.1, FreeType rejects everything
         * else with “bad argument” */
        render_flags = FT_RENDER_MODE_NORMAL;
    }
#endif

    /*
     * LCD filter is per library instance, hence we need to re-set it
     * every time. But only if we need it, and only if we _can_, to
     * avoid locking a global mutex. See init().
     */
    bool unlock_ft_lock = false;
    if (can_set_lcd_filter &&
        ((render_flags & FT_RENDER_MODE_LCD) ||
         (render_flags & FT_RENDER_MODE_LCD_V)))
    {
        mtx_lock(&ft_lock);
        unlock_ft_lock = true;

        FT_Error err = FT_Library_SetLcdFilter(ft_lib, inst->lcd_filter);

        if (err != FT_Err_Ok) {
            LOG_WARN("failed to set LCD filter (%d): %s",
                     inst->lcd_filter, ft_error_string(err));
        }
    }

    if (inst->face->glyph->format != FT_GLYPH_FORMAT_BITMAP) {
        if ((err = FT_Render_Glyph(inst->face->glyph, render_flags)) != FT_Err_Ok) {
            LOG_ERR("%s: failed to render glyph: %s",
                    inst->path, ft_error_string(err));
            if (unlock_ft_lock)
                mtx_unlock(&ft_lock);
            goto err;
        }
    }

    if (unlock_ft_lock)
        mtx_unlock(&ft_lock);

    if (inst->face->glyph->format != FT_GLYPH_FORMAT_BITMAP) {
        LOG_ERR("%s: rasterized glyph is not a bitmap", inst->path);
        goto err;
    }

    const FT_Bitmap *bitmap = &inst->face->glyph->bitmap;
    pixman_format_code_t pix_format;
    int width;
    int rows;

    switch (bitmap->pixel_mode) {
    case FT_PIXEL_MODE_MONO:
        pix_format = PIXMAN_a1;
        width = bitmap->width;
        rows = bitmap->rows;
        break;

    case FT_PIXEL_MODE_GRAY:
        pix_format = PIXMAN_a8;
        width = bitmap->width;
        rows = bitmap->rows;
        break;

    case FT_PIXEL_MODE_LCD:
        pix_format = PIXMAN_x8r8g8b8;
        width = bitmap->width / 3;
        rows = bitmap->rows;
        break;

    case FT_PIXEL_MODE_LCD_V:
        pix_format = PIXMAN_x8r8g8b8;
        width = bitmap->width;
        rows = bitmap->rows / 3;
        break;

    case FT_PIXEL_MODE_BGRA:
        pix_format = options->color_glyphs.srgb_decode
            ? PIXMAN_a8r8g8b8_sRGB
            : PIXMAN_a8r8g8b8;
        width = bitmap->width;
        rows = bitmap->rows;
        break;

    default:
        LOG_ERR("unimplemented: FT pixel mode: %d", bitmap->pixel_mode);
        goto err;
        break;
    }

    int stride = stride_for_format_and_width(pix_format, width);
    assert(stride >= bitmap->pitch);

    assert(bitmap->buffer != NULL || rows * stride == 0);
    data = malloc(rows * stride);
    if (data == NULL)
        goto err;

    /* Convert FT bitmap to pixman image */
    switch (bitmap->pixel_mode) {
    case FT_PIXEL_MODE_MONO:  /* PIXMAN_a1 */
        /*
         * FreeType: left-most pixel is stored in MSB  ABCDEFGH IJKLMNOP
         * Pixman: LE: left-most pixel in LSB          HGFEDCBA PONMLKJI
         *         BE: left-most pixel in MSB          ABCDEFGH IJKLMNOP
         *
         * Thus, we need to reverse each byte on little-endian systems.
         */
        for (size_t r = 0; r < bitmap->rows; r++) {
            for (size_t c = 0; c < (bitmap->width + 7) / 8; c++) {
                uint8_t v = bitmap->buffer[r * bitmap->pitch + c];
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
                uint8_t reversed = 0;
                for (size_t i = 0; i < min(8, bitmap->width - c * 8); i++)
                    reversed |= ((v >> (7 - i)) & 1) << i;

                data[r * stride + c] = reversed;
#else
                data[r * stride + c] = v;
#endif
            }
        }
        break;

    case FT_PIXEL_MODE_GRAY: /* PIXMAN_a8 */
        /*
         * One pixel, one byte. No endianness to worry about
         */
        if (stride == bitmap->pitch) {
            if (bitmap->buffer != NULL)
                memcpy(data, bitmap->buffer, rows * stride);
        } else {
            for (size_t r = 0; r < bitmap->rows; r++) {
                for (size_t c = 0; c < bitmap->width; c++)
                    data[r * stride + c] = bitmap->buffer[r * bitmap->pitch + c];
            }
        }
        break;

    case FT_PIXEL_MODE_BGRA: /* PIXMAN_a8r8g8b8 by default */
        /*
         * FreeType: blue comes *first* in memory
         * Pixman: LE: blue comes *first* in memory
         *         BE: alpha comes *first* in memory
         *
         * Pixman is ARGB *when loaded into a register*, assuming
         * machine native 32-bit loads. Thus, it’s in-memory layout
         * depends on the host’s endianness.
         */
        assert(stride == bitmap->pitch);
        for (size_t r = 0; r < bitmap->rows; r++) {
            for (size_t c = 0; c < bitmap->width * 4; c += 4) {
                unsigned char _b = bitmap->buffer[r * bitmap->pitch + c + 0];
                unsigned char _g = bitmap->buffer[r * bitmap->pitch + c + 1];
                unsigned char _r = bitmap->buffer[r * bitmap->pitch + c + 2];
                unsigned char _a = bitmap->buffer[r * bitmap->pitch + c + 3];

                uint32_t *p = (uint32_t *)&data[r * stride + c];
                *p = (uint32_t)_a << 24 | _r << 16 | _g << 8 | _b;
            }
        }

        break;

    case FT_PIXEL_MODE_LCD: /* PIXMAN_x8r8g8b8 */
        /*
         * FreeType: red comes *first* in memory
         * Pixman: LE: blue comes *first* in memory
         *         BE: x comes *first* in memory
         *
         * Same as above, except that the FreeType data is now RGBx
         * instead of BGRA.
         */
        for (size_t r = 0; r < bitmap->rows; r++) {
            for (size_t c = 0; c < bitmap->width; c += 3) {
                unsigned char _r = bitmap->buffer[r * bitmap->pitch + c + (bgr ? 2 : 0)];
                unsigned char _g = bitmap->buffer[r * bitmap->pitch + c + 1];
                unsigned char _b = bitmap->buffer[r * bitmap->pitch + c + (bgr ? 0 : 2)];

                uint32_t *p = (uint32_t *)&data[r * stride + 4 * (c / 3)];
                *p = _r << 16 | _g << 8 | _b;
            }
        }
        break;

    case FT_PIXEL_MODE_LCD_V: /* PIXMAN_x8r8g8b8 */
        /*
         * FreeType: red comes *first* in memory
         * Pixman: LE: blue comes *first* in memory
         *         BE: x comes *first* in memory
         *
         * Same as above, except that the FreeType data is now RGBx
         * instead of BGRA.
         */
        for (size_t r = 0; r < bitmap->rows; r += 3) {
            for (size_t c = 0; c < bitmap->width; c++) {
                unsigned char _r = bitmap->buffer[(r + (bgr ? 2 : 0)) * bitmap->pitch + c];
                unsigned char _g = bitmap->buffer[(r + 1) * bitmap->pitch + c];
                unsigned char _b = bitmap->buffer[(r + (bgr ? 0 : 2)) * bitmap->pitch + c];

                uint32_t *p = (uint32_t *)&data[r / 3 * stride + 4 * c];
                *p =  _r << 16 | _g << 8 | _b;
            }
        }
        break;

    default:
        abort();
        break;
    }

    if ((pix = pixman_image_create_bits_no_clear(
             pix_format, width, rows, (uint32_t *)data, stride)) == NULL)
        goto err;

    if (bitmap->pixel_mode == FT_PIXEL_MODE_BGRA &&
        options->color_glyphs.format != pix_format)
    {
        /*
         * Backing buffer is currently in sRGB, a8r8g8b8. Need to
         * decode and/or convert to requested output format.
         */
        assert(pix_format == PIXMAN_a8r8g8b8 ||
               pix_format == PIXMAN_a8r8g8b8_sRGB);

        /* Old pixman image + backing buffer will be replaced */
        pixman_image_t *a8r8g8b8 = pix;
        uint8_t *a8_data = data;

        /* New backing buffer */
        pix_format = options->color_glyphs.format;
        stride = stride_for_format_and_width(pix_format, width);
        data = malloc(rows * stride);

        if (data == NULL) {
            data = a8_data;
            pix = a8r8g8b8;
            goto err;
        }

        /* User requested output format */
        pix = pixman_image_create_bits_no_clear(
            pix_format, width, rows, (uint32_t *)data, stride);

        if (pix == NULL) {
            free(data);
            data = a8_data;
            pix = a8r8g8b8;
            goto err;
        }

        /* "copy" a8r8g8b8 source to user requested output
           format. This also decodes from sRGB, if requested */
        pixman_image_composite32(
            PIXMAN_OP_SRC, a8r8g8b8, NULL, pix, 0, 0, 0, 0, 0, 0, width, rows);

        pixman_image_unref(a8r8g8b8);
        free(a8_data);
    }

    pixman_image_set_component_alpha(
        pix,
        bitmap->pixel_mode == FT_PIXEL_MODE_LCD ||
        bitmap->pixel_mode == FT_PIXEL_MODE_LCD_V);

    int x = inst->face->glyph->bitmap_left;
    int y = inst->face->glyph->bitmap_top;

    if (inst->pixel_size_fixup == 0.)
        x = y = width = rows = 0;

    else if (inst->pixel_size_fixup != 1.) {
        struct pixman_f_transform scale;
        pixman_f_transform_init_scale(
            &scale,
            1. / inst->pixel_size_fixup,
            1. / inst->pixel_size_fixup);

        struct pixman_transform _scale;
        pixman_transform_from_pixman_f_transform(&_scale, &scale);
        pixman_image_set_transform(pix, &_scale);

        const enum fcft_scaling_filter filter_to_use = inst->is_color
            ? (scaling_filter != (enum fcft_scaling_filter)-1
                ? scaling_filter
                : options->scaling_filter)
            : FCFT_SCALING_FILTER_NONE;

        switch (filter_to_use) {
        case FCFT_SCALING_FILTER_NONE:
            break;

        case FCFT_SCALING_FILTER_NEAREST:
            pixman_image_set_filter(pix, PIXMAN_FILTER_NEAREST, NULL, 0);
            break;

        case FCFT_SCALING_FILTER_BILINEAR:
            pixman_image_set_filter(pix, PIXMAN_FILTER_BILINEAR, NULL, 0);
            break;

        case FCFT_SCALING_FILTER_IMPULSE:
        case FCFT_SCALING_FILTER_BOX:
        case FCFT_SCALING_FILTER_LINEAR:
        case FCFT_SCALING_FILTER_CUBIC:
        case FCFT_SCALING_FILTER_GAUSSIAN:
        case FCFT_SCALING_FILTER_LANCZOS2:
        case FCFT_SCALING_FILTER_LANCZOS3:
        case FCFT_SCALING_FILTER_LANCZOS3_STRETCHED: {
            /*
             * TODO:
             *   - find out how the subsample_bit_{x,y} parameters should be set
             */
            int param_count = 0;
            pixman_kernel_t kernel;

            switch (filter_to_use) {
            case FCFT_SCALING_FILTER_IMPULSE: kernel = PIXMAN_KERNEL_IMPULSE; break;
            case FCFT_SCALING_FILTER_BOX: kernel = PIXMAN_KERNEL_BOX; break;
            case FCFT_SCALING_FILTER_LINEAR: kernel = PIXMAN_KERNEL_LINEAR; break;
            case FCFT_SCALING_FILTER_CUBIC: kernel = PIXMAN_KERNEL_CUBIC; break;
            case FCFT_SCALING_FILTER_GAUSSIAN: kernel = PIXMAN_KERNEL_GAUSSIAN; break;
            case FCFT_SCALING_FILTER_LANCZOS2: kernel = PIXMAN_KERNEL_LANCZOS2; break;
            case FCFT_SCALING_FILTER_LANCZOS3: kernel = PIXMAN_KERNEL_LANCZOS3; break;
            case FCFT_SCALING_FILTER_LANCZOS3_STRETCHED:  kernel = PIXMAN_KERNEL_LANCZOS3_STRETCHED; break;

            default: assert(false); kernel = PIXMAN_KERNEL_CUBIC; break;
            }

            pixman_fixed_t *params = pixman_filter_create_separable_convolution(
                &param_count,
                pixman_double_to_fixed(1. / inst->pixel_size_fixup),
                pixman_double_to_fixed(1. / inst->pixel_size_fixup),
                kernel, kernel,
                kernel, kernel,
                pixman_int_to_fixed(1),
                pixman_int_to_fixed(1));

            pixman_image_set_filter(
                pix, PIXMAN_FILTER_SEPARABLE_CONVOLUTION,
                params, param_count);
            free(params);
            break;
        }
        }

        int scaled_width = width / (1. / inst->pixel_size_fixup);
        int scaled_rows = rows / (1. / inst->pixel_size_fixup);
        int scaled_stride = stride_for_format_and_width(pix_format, scaled_width);

        if (bitmap->pixel_mode == FT_PIXEL_MODE_BGRA) {
            uint8_t *scaled_data = malloc(scaled_rows * scaled_stride);
            if (scaled_data == NULL)
                goto err;

            pixman_image_t *scaled_pix = pixman_image_create_bits_no_clear(
                pix_format, scaled_width, scaled_rows,
                (uint32_t *)scaled_data, scaled_stride);

            if (scaled_pix == NULL) {
                free(scaled_data);
                goto err;
            }

            pixman_image_composite32(
                PIXMAN_OP_SRC, pix, NULL, scaled_pix, 0, 0, 0, 0,
                0, 0, scaled_width, scaled_rows);

            pixman_image_unref(pix);
            free(data);

            data = scaled_data;
            pix = scaled_pix;
        }

        rows = scaled_rows;
        width = scaled_width;
        stride = scaled_stride;

        x *= inst->pixel_size_fixup;
        y *= inst->pixel_size_fixup;
    }

    *glyph = (struct glyph_priv){
        .public = {
            .font_name = inst->name,
            .pix = pix,
            .x = x,
            .y = y,
            .advance = {
                .x = (inst->face->glyph->advance.x / 64. *
                      (inst->pixel_fixup_estimated ? inst->pixel_size_fixup : 1.)),
                .y = (inst->face->glyph->advance.y / 64. *
                      (inst->pixel_fixup_estimated ? inst->pixel_size_fixup : 1.)),
            },
            .width = width,
            .height = rows,
            .is_color_glyph = bitmap->pixel_mode == FT_PIXEL_MODE_BGRA,
        },
        .subpixel = subpixel,
        .valid = true,
    };

    return true;

err:
    if (pix != NULL)
        pixman_image_unref(pix);
    free(data);
    assert(!glyph->valid);
    return false;
}

static bool
glyph_for_codepoint(const struct instance *inst, uint32_t cp,
                    enum fcft_subpixel subpixel,
                    const struct fcft_font_options *options,
                    struct glyph_priv *glyph)
{
    FT_UInt idx = -1;

#if defined(FCFT_HAVE_HARFBUZZ)
    /*
     * Use HarfBuzz if we have any font features. If we don’t, there’s
     * no point in using HarfBuzz since it only slows things down, and
     * we can just lookup the glyph index directly using FreeType’s
     * API.x
     */
    if (inst->hb_feats_count > 0) {
        hb_buffer_add_utf32(inst->hb_buf, &cp, 1, 0, 1);
        hb_buffer_guess_segment_properties(inst->hb_buf);
        hb_shape(inst->hb_font, inst->hb_buf, inst->hb_feats, inst->hb_feats_count);

        unsigned count = hb_buffer_get_length(inst->hb_buf);
        if (count == 1) {
            const hb_glyph_info_t *info = hb_buffer_get_glyph_infos(inst->hb_buf, NULL);
            idx = info[0].codepoint;
        }

        hb_buffer_clear_contents(inst->hb_buf);
    }
#endif

    if (idx == (FT_UInt)-1)
        idx = FT_Get_Char_Index(inst->face, cp);

    bool ret = glyph_for_index(inst, idx, subpixel, options, glyph);
    glyph->public.cp = cp;
    glyph->public.cols = cpwidth(cp);
    return ret;
}

static size_t
hash_index_for_size(size_t size, size_t v)
{
    return (v * 2654435761) & (size - 1);
}

static size_t
glyph_hash_index(const struct font_priv *font, size_t v)
{
    return hash_index_for_size(font->glyph_cache.size, v);
}

static uint32_t
hash_value_for_cp(uint32_t cp, enum fcft_subpixel subpixel)
{
    return subpixel << 29 | cp;
}

static struct glyph_priv **
glyph_cache_lookup(struct font_priv *font, uint32_t cp,
                   enum fcft_subpixel subpixel)
{
    size_t idx = glyph_hash_index(font, hash_value_for_cp(cp, subpixel));
    struct glyph_priv **glyph = &font->glyph_cache.table[idx];

    while (*glyph != NULL && !((*glyph)->public.cp == cp &&
                               (*glyph)->subpixel == subpixel))
    {
        idx = (idx + 1) & (font->glyph_cache.size - 1);
        glyph = &font->glyph_cache.table[idx];

#if defined(_DEBUG)
        glyph_cache_collisions++;
#endif
    }

#if defined(_DEBUG)
    glyph_cache_lookups++;
#endif
    return glyph;
}

static bool
glyph_cache_resize(struct font_priv *font)
{
    if (font->glyph_cache.count * 100 / font->glyph_cache.size < 75)
        return false;

    size_t size = 2 * font->glyph_cache.size;
    assert(__builtin_popcount(size) == 1);

    struct glyph_priv **table = calloc(size, sizeof(table[0]));
    if (table == NULL)
        return false;

    for (size_t i = 0; i < font->glyph_cache.size; i++) {
        struct glyph_priv *entry = font->glyph_cache.table[i];

        if (entry == NULL)
            continue;

        size_t idx = hash_index_for_size(
            size, hash_value_for_cp(entry->public.cp, entry->subpixel));

        while (table[idx] != NULL) {
            assert(!(table[idx]->public.cp == entry->public.cp &&
                     table[idx]->subpixel == entry->subpixel));
            idx = (idx + 1) & (size - 1);
        }

        assert(table[idx] == NULL);
        table[idx] = entry;
    }

    pthread_rwlock_wrlock(&font->glyph_cache_lock);
    {
        free(font->glyph_cache.table);

        LOG_DBG("resized glyph cache from %zu to %zu", font->glyph_cache.size, size);
        font->glyph_cache.table = table;
        font->glyph_cache.size = size;
    }
    pthread_rwlock_unlock(&font->glyph_cache_lock);
    return true;
}

static int
emoji_compare(const void *_key, const void *_emoji)
{
    const uint32_t key = *(const uint32_t *)_key;
    const struct emoji *emoji = _emoji;

    if (key < emoji->cp)
        return -1;
    if (key >= emoji->cp + emoji->count)
        return 1;
    assert(key >= emoji->cp && key < emoji->cp + emoji->count);
    return 0;
}

static const struct emoji *
emoji_lookup(uint32_t cp)
{
    return bsearch(&cp, emojis, ALEN(emojis), sizeof(emojis[0]), &emoji_compare);
}

#if defined(_DEBUG)
static void __attribute__((constructor))
test_emoji_compare(void)
{
#if defined(FCFT_HAVE_HARFBUZZ)
    /* WHITE SMILING FACE */
    const struct emoji *e = emoji_lookup(0x263a);

    assert(e != NULL);
    assert(0x263a >= e->cp);
    assert(0x263a < e->cp + e->count);
    assert(!e->emoji_presentation);

    e = emoji_lookup(L'a');
    assert(e == NULL);
#else
    assert(ALEN(emojis) == 0);
#endif
}
#endif

FCFT_EXPORT const struct fcft_glyph *
fcft_rasterize_char_utf32(struct fcft_font *_font, uint32_t cp,
                          enum fcft_subpixel subpixel)
{
    struct font_priv *font = (struct font_priv *)_font;

    pthread_rwlock_rdlock(&font->glyph_cache_lock);
    struct glyph_priv **entry = glyph_cache_lookup(font, cp, subpixel);

    if (*entry != NULL) {
        const struct glyph_priv *glyph = *entry;
        pthread_rwlock_unlock(&font->glyph_cache_lock);
        return glyph->valid ? &glyph->public : NULL;
    }

    pthread_rwlock_unlock(&font->glyph_cache_lock);
    mtx_lock(&font->lock);

    /* Check again - another thread may have resized the cache, or
     * populated the entry while we acquired the write-lock */
    entry = glyph_cache_lookup(font, cp, subpixel);
    if (*entry != NULL) {
        const struct glyph_priv *glyph = *entry;
        mtx_unlock(&font->lock);
        return glyph->valid ? &glyph->public : NULL;
    }

    if (glyph_cache_resize(font)) {
        /* Entry pointer is invalid if the cache was resized */
        entry = glyph_cache_lookup(font, cp, subpixel);
    }

    struct glyph_priv *glyph = malloc(sizeof(*glyph));
    if (glyph == NULL) {
        mtx_unlock(&font->lock);
        return NULL;
    }

    glyph->public.cp = cp;
    glyph->valid = false;

    const struct emoji *emoji = emoji_lookup(cp);
    assert(emoji == NULL || (cp >= emoji->cp && cp < emoji->cp + emoji->count));

    bool force_text_presentation = false;
    bool force_emoji_presentation = false;
    bool enforce_presentation_style = emoji != NULL;

    if (emoji != NULL && !emoji->component) {
        switch (font->options.emoji_presentation) {
        case FCFT_EMOJI_PRESENTATION_TEXT:
            force_text_presentation = true;
            force_emoji_presentation = false;
            break;

        case FCFT_EMOJI_PRESENTATION_EMOJI:
            force_text_presentation = false;
            force_emoji_presentation = true;
            break;

        case FCFT_EMOJI_PRESENTATION_DEFAULT:
            force_text_presentation = !emoji->emoji_presentation;
            force_emoji_presentation = emoji->emoji_presentation;
            break;
        }
    }

    assert(tll_length(font->fallbacks) > 0);

    bool no_one = true;
    bool got_glyph = false;

search_fonts:

    tll_foreach(font->fallbacks, it) {
        if (!FcCharSetHasChar(it->item.charset, cp))
            continue;

        static const FcChar8 *const lang_emoji = (const FcChar8 *)"und-zsye";

        if (enforce_presentation_style && it->item.langset != NULL) {
            bool has_lang_emoji =
                FcLangSetHasLang(it->item.langset, lang_emoji) == FcLangEqual;

            if (force_text_presentation && has_lang_emoji)
                continue;
            if (force_emoji_presentation && !has_lang_emoji)
                continue;
        }

        if (it->item.font == NULL) {
            struct instance *inst = malloc(sizeof(*inst));
            if (inst == NULL)
                continue;

            if (!instantiate_pattern(
                    it->item.pattern,
                    it->item.req_pt_size, it->item.req_px_size,
                    inst, false))
            {
                /* Remove, so that we don't have to keep trying to
                 * instantiate it */
                free(inst);
                fallback_destroy(&it->item);
                tll_remove(font->fallbacks, it);
                continue;
            }

            it->item.font = inst;
        }

        assert(it->item.font != NULL);
        got_glyph = glyph_for_codepoint(it->item.font, cp, subpixel, &font->options, glyph);
        no_one = false;
        break;
    }

    if (no_one && enforce_presentation_style) {
        enforce_presentation_style = false;
        goto search_fonts;
    }

    if (no_one) {
        /*
         * No font claimed this glyph - use the primary font anyway.
         */
        assert(tll_length(font->fallbacks) > 0);
        struct instance *inst = tll_front(font->fallbacks).font;

        assert(inst != NULL);
        got_glyph = glyph_for_codepoint(inst, cp, subpixel, &font->options, glyph);
    }

    assert(*entry == NULL);
    *entry = glyph;
    font->glyph_cache.count++;

    mtx_unlock(&font->lock);
    return got_glyph ? &glyph->public : NULL;
}

#if defined(FCFT_HAVE_HARFBUZZ)

static size_t
grapheme_hash_index(const struct font_priv *font, size_t v)
{
    return hash_index_for_size(font->grapheme_cache.size, v);
}

static uint64_t
sdbm_hash_wide(const uint32_t *s, size_t len)
{
    uint64_t hash = 0;

    for (size_t i = 0; i < len; i++, s++)
        hash = (hash << 4) ^ *s;
    return hash;
}

static uint64_t
hash_value_for_grapheme(size_t len, const uint32_t grapheme[static len],
                        enum fcft_subpixel subpixel)
{
    uint64_t hash = sdbm_hash_wide(grapheme, len);
    hash &= (1ull << 29) - 1;
    return subpixel << 29 | hash;
}

static struct grapheme_priv **
grapheme_cache_lookup(struct font_priv *font,
                      size_t len, const uint32_t cluster[static len],
                      enum fcft_subpixel subpixel)
{
    size_t idx = grapheme_hash_index(
        font, hash_value_for_grapheme(len, cluster, subpixel));
    struct grapheme_priv **entry = &font->grapheme_cache.table[idx];

    while (*entry != NULL && !(
               (*entry)->len == len &&
               memcmp((*entry)->cluster, cluster, len * sizeof(cluster[0])) == 0 &&
               (*entry)->subpixel == subpixel))
    {
        idx = (idx + 1) & (font->grapheme_cache.size - 1);
        entry = &font->grapheme_cache.table[idx];

#if defined(_DEBUG)
        grapheme_cache_collisions++;
#endif
    }

#if defined(_DEBUG)
    grapheme_cache_lookups++;
#endif
    return entry;
}

static bool
grapheme_cache_resize(struct font_priv *font)
{
    if (font->grapheme_cache.count * 100 / font->grapheme_cache.size < 75)
        return false;

    size_t size = 2 * font->grapheme_cache.size;
    assert(__builtin_popcount(size) == 1);

    struct grapheme_priv **table = calloc(size, sizeof(table[0]));
    if (table == NULL)
        return false;

    for (size_t i = 0; i < font->grapheme_cache.size; i++) {
        struct grapheme_priv *entry = font->grapheme_cache.table[i];

        if (entry == NULL)
            continue;

        size_t idx = hash_index_for_size(
            size, hash_value_for_grapheme(
                entry->len, entry->cluster, entry->subpixel));

        while (table[idx] != NULL) {
            assert(
                !(table[idx]->len == entry->len &&
                  memcmp(table[idx]->cluster, entry->cluster,
                         entry->len * sizeof(entry->cluster[0])) == 0 &&
                  table[idx]->subpixel == entry->subpixel));
            idx = (idx + 1) & (size - 1);
        }

        assert(table[idx] == NULL);
        table[idx] = entry;
    }

    pthread_rwlock_wrlock(&font->grapheme_cache_lock);
    {
        free(font->grapheme_cache.table);

        LOG_DBG("resized grapheme cache from %zu to %zu (count: %zu)", font->grapheme_cache.size, size, font->grapheme_cache.count);
        font->grapheme_cache.table = table;
        font->grapheme_cache.size = size;
    }
    pthread_rwlock_unlock(&font->grapheme_cache_lock);
    return true;
}

/* Must only be called while font->lock is held */
static bool
font_for_grapheme(struct font_priv *font,
                  size_t len, const uint32_t cluster[static len],
                  struct instance **inst, bool enforce_presentation_style)
{
    static const FcChar8 *const lang_emoji = (const FcChar8 *)"und-zsye";

    tll_foreach(font->fallbacks, it) {
        const bool has_lang_emoji = it->item.langset != NULL &&
            FcLangSetHasLang(it->item.langset, lang_emoji) == FcLangEqual;

        bool has_all_code_points = true;
        for (size_t i = 0; i < len && has_all_code_points; i++) {

            const struct emoji *emoji = emoji_lookup(cluster[i]);
            assert(emoji == NULL || (cluster[i] >= emoji->cp &&
                                     cluster[i] < emoji->cp + emoji->count));

            if (enforce_presentation_style &&
                emoji != NULL && !emoji->component &&
                (i + 1 >= len || (cluster[i + 1] != 0xfe0e &&
                                  cluster[i + 1] != 0xfe0f))) {
                /*
                 * We have an emoji, that is either the last codepoint
                 * in the grapheme, *or* is followed by a codepoint
                 * that is *not* a presentation selector.
                 */
                bool force_text_presentation = false;
                bool force_emoji_presentation = false;

                switch (font->options.emoji_presentation) {
                case FCFT_EMOJI_PRESENTATION_TEXT:
                    force_text_presentation = true;
                    force_emoji_presentation = false;
                    break;

                case FCFT_EMOJI_PRESENTATION_EMOJI:
                    force_text_presentation = false;
                    force_emoji_presentation = true;
                    break;

                case FCFT_EMOJI_PRESENTATION_DEFAULT:
                    force_text_presentation = !emoji->emoji_presentation;
                    force_emoji_presentation = emoji->emoji_presentation;
                    break;
                }

                if (force_text_presentation && has_lang_emoji) {
                    has_all_code_points = false;
                    continue;
                }

                if (force_emoji_presentation && !has_lang_emoji) {
                    has_all_code_points = false;
                    continue;
                }
            }

            if (cluster[i] == 0x200d) {
                /* ZWJ */
                continue;
            }

            if (cluster[i] == 0xfe0f) {
                /* Explicit emoji selector */

#if 0
                /* Require colored emoji? */
                if (!it->item.is_color) {
                    /* Skip font if it is not a colored font */
                    has_all_code_points = false;
                }
#endif
                if (!has_lang_emoji) {
                    /* Skip font if it isn't an emoji font */
                    has_all_code_points = false;
                }

                continue;
            }

            else if (cluster[i] == 0xfe0e) {
                /* Explicit text selector */

                if (has_lang_emoji) {
                    /* Skip font if it is an emoji font */
                    has_all_code_points = false;
                }

                continue;
            }

            if (!FcCharSetHasChar(it->item.charset, cluster[i])) {
                has_all_code_points = false;
                break;
            }
        }

        if (has_all_code_points) {
            if (it->item.font == NULL) {
                *inst = malloc(sizeof(**inst));
                if (*inst == NULL)
                    return false;

                if (!instantiate_pattern(
                        it->item.pattern,
                        it->item.req_pt_size, it->item.req_px_size,
                        *inst, false))
                {
                    /* Remove, so that we don't have to keep trying to
                     * instantiate it */
                    free(*inst);
                    fallback_destroy(&it->item);
                    tll_remove(font->fallbacks, it);
                    continue;
                }

                it->item.font = *inst;
            } else
                *inst = it->item.font;

            return true;
        }
    }

    if (enforce_presentation_style)
        return font_for_grapheme(font, len, cluster, inst, false);

    /* No font found, use primary font anyway */
    *inst = tll_front(font->fallbacks).font;
    return *inst != NULL;
}

FCFT_EXPORT const struct fcft_grapheme *
fcft_rasterize_grapheme_utf32(struct fcft_font *_font,
                              size_t len, const uint32_t cluster[static len],
                              enum fcft_subpixel subpixel)
{
    struct font_priv *font = (struct font_priv *)_font;
    struct instance *inst = NULL;

    pthread_rwlock_rdlock(&font->grapheme_cache_lock);
    struct grapheme_priv **entry = grapheme_cache_lookup(
        font, len, cluster, subpixel);

    if (*entry != NULL) {
        const struct grapheme_priv *grapheme = *entry;
        pthread_rwlock_unlock(&font->grapheme_cache_lock);
        return grapheme->valid ? &grapheme->public : NULL;
    }

    pthread_rwlock_unlock(&font->grapheme_cache_lock);
    mtx_lock(&font->lock);

    /* Check again - another thread may have resized the cache, or
     * populated the entry while we acquired the write-lock */
    entry = grapheme_cache_lookup(font, len, cluster, subpixel);
    if (*entry != NULL) {
        const struct grapheme_priv *grapheme = *entry;
        mtx_unlock(&font->lock);
        return grapheme->valid ? &grapheme->public : NULL;
    }

    if (grapheme_cache_resize(font)) {
        /* Entry pointer is invalid if the cache was resized */
        entry = grapheme_cache_lookup(font, len, cluster, subpixel);
    }

    struct grapheme_priv *grapheme = malloc(sizeof(*grapheme));
    uint32_t *cluster_copy = malloc(len * sizeof(cluster_copy[0]));
    if (grapheme == NULL || cluster_copy == NULL) {
        /* Can’t update cache entry since we can’t store the cluster */
        free(grapheme);
        free(cluster_copy);
        mtx_unlock(&font->lock);
        return NULL;
    }

    size_t glyph_idx = 0;
    memcpy(cluster_copy, cluster, len * sizeof(cluster[0]));
    grapheme->valid = false;
    grapheme->len = len;
    grapheme->cluster = cluster_copy;
    grapheme->subpixel = subpixel;
    grapheme->public.glyphs = NULL;
    grapheme->public.count = 0;

    /* Find a font that has all codepoints in the grapheme */
    if (!font_for_grapheme(font, len, cluster, &inst, true))
        goto err;

    assert(inst->hb_font != NULL);

    hb_buffer_add_utf32(inst->hb_buf, (const uint32_t *)cluster, len, 0, len);
    hb_buffer_guess_segment_properties(inst->hb_buf);

    hb_shape(inst->hb_font, inst->hb_buf, inst->hb_feats, inst->hb_feats_count);

    unsigned count = hb_buffer_get_length(inst->hb_buf);
    const hb_glyph_info_t *info = hb_buffer_get_glyph_infos(inst->hb_buf, NULL);
    const hb_glyph_position_t *pos = hb_buffer_get_glyph_positions(inst->hb_buf, NULL);

    int grapheme_width = 0;
    int min_grapheme_width = 0;
    for (size_t i = 0; i < len; i++) {
        if (cluster[i] == 0xfe0f)
            min_grapheme_width = 2;
        grapheme_width += cpwidth(cluster[i]);
    }

    LOG_DBG("length: %u", hb_buffer_get_length(inst->hb_buf));
    LOG_DBG("infos: %u", count);

    struct fcft_glyph **glyphs = calloc(count, sizeof(glyphs[0]));
    if (glyphs == NULL)
        goto err;

    grapheme->public.cols = max(grapheme_width, min_grapheme_width);
    grapheme->public.glyphs = (const struct fcft_glyph **)glyphs;

    const unsigned count_from_the_beginning = count;

    for (unsigned i = 0; i < count_from_the_beginning; i++) {
        LOG_DBG("code point: %04x, cluster: %u", info[i].codepoint, info[i].cluster);
        LOG_DBG("x-advance: %d, x-offset: %d, y-advance: %d, y-offset: %d",
                pos[i].x_advance, pos[i].x_offset,
                pos[i].y_advance, pos[i].y_offset);

        struct glyph_priv *glyph = malloc(sizeof(*glyph));
        if (glyph == NULL ||
            !glyph_for_index(inst, info[i].codepoint, subpixel, &font->options, glyph))
        {
            assert(glyph == NULL || !glyph->valid);
            free(glyph);
            goto err;
        }

        assert(glyph->valid);

        assert(info[i].cluster < len);
        glyph->public.cp = cluster[info[i].cluster];
        glyph->public.cols = cpwidth(glyph->public.cp);

#if 0
        LOG_DBG("grapheme: x: advance: %d -> %d, offset: %d -> %d",
                glyph->public.advance.x,
                (int)(pos[i].x_advance / 64. * inst->pixel_size_fixup),
                glyph->public.x,
                (int)(pos[i].x_offset / 64. * inst->pixel_size_fixup));
        LOG_DBG("grapheme: y: advance: %d -> %d, offset: %d -> %d",
                glyph->public.advance.y,
                (int)(pos[i].y_advance / 64. * inst->pixel_size_fixup),
                glyph->public.y,
                (int)(pos[i].y_offset / 64. * inst->pixel_size_fixup));
#endif

        glyph->public.x += pos[i].x_offset / 64. * inst->pixel_size_fixup;
        glyph->public.y += pos[i].y_offset / 64. * inst->pixel_size_fixup;
        glyph->public.advance.x = pos[i].x_advance / 64. * inst->pixel_size_fixup;
        glyph->public.advance.y = pos[i].y_advance / 64. * inst->pixel_size_fixup;

        grapheme->public.glyphs[glyph_idx++] = &glyph->public;
    }

#if defined(_DEBUG)
    assert(glyph_idx == count);
    for (size_t i = 0; i < count; i++) {
        const struct glyph_priv *g
            = (const struct glyph_priv *)grapheme->public.glyphs[i];

        assert(g != NULL);
        assert(g->valid);
    }
#endif

    hb_buffer_clear_contents(inst->hb_buf);

    assert(*entry == NULL);
    grapheme->public.count = glyph_idx;
    grapheme->valid = true;
    *entry = grapheme;
    font->grapheme_cache.count++;

    mtx_unlock(&font->lock);
    return &grapheme->public;

err:
    hb_buffer_clear_contents(inst->hb_buf);
    for (size_t i = 0; i < glyph_idx; i++)
        glyph_destroy(grapheme->public.glyphs[i]);
    free(grapheme->public.glyphs);

    assert(*entry == NULL);
    assert(!grapheme->valid);
    grapheme->public.count = 0;
    grapheme->public.glyphs = NULL;
    *entry = grapheme;
    font->grapheme_cache.count++;
    mtx_unlock(&font->lock);
    return NULL;
}
#else /* !FCFT_HAVE_HARFBUZZ */

FCFT_EXPORT const struct fcft_grapheme *
fcft_rasterize_grapheme_utf32(struct fcft_font *_font,
                              size_t len, const uint32_t cluster[static len],
                              enum fcft_subpixel subpixel)
{
    return NULL;
}

#endif

#if defined(FCFT_HAVE_HARFBUZZ) && defined(FCFT_HAVE_UTF8PROC)
struct text_run {
    struct fcft_text_run *public;
    size_t size;
};

static bool
rasterize_partial_run(struct text_run *run, const struct instance *inst,
                      const uint32_t *text, size_t len,
                      size_t run_start, size_t run_len,
                      enum fcft_subpixel subpixel,
                      const struct fcft_font_options *options)
{
    hb_buffer_add_utf32(inst->hb_buf, text, len, run_start, run_len);
    hb_buffer_guess_segment_properties(inst->hb_buf);

    hb_segment_properties_t props;
    hb_buffer_get_segment_properties(inst->hb_buf, &props);

    assert(props.direction == HB_DIRECTION_LTR ||
           props.direction == HB_DIRECTION_RTL);

    if (props.direction != HB_DIRECTION_LTR &&
        props.direction != HB_DIRECTION_RTL)
    {
        LOG_ERR("unimplemented: hb_direction=%d", props.direction);
        return false;
    }

    hb_shape(inst->hb_font, inst->hb_buf, inst->hb_feats, inst->hb_feats_count);

    unsigned count = hb_buffer_get_length(inst->hb_buf);
    const hb_glyph_info_t *infos = hb_buffer_get_glyph_infos(inst->hb_buf, NULL);
    const hb_glyph_position_t *poss = hb_buffer_get_glyph_positions(inst->hb_buf, NULL);

    for (int i = 0; i < count; i++) {
        const hb_glyph_info_t *info = &infos[i];
        const hb_glyph_position_t *pos = &poss[i];

        LOG_DBG("#%u: codepoint=%04x, cluster=%d", i, info->codepoint, info->cluster);

        struct glyph_priv *glyph = malloc(sizeof(*glyph));
        if (glyph == NULL)
            return false;

        if (!glyph_for_index(inst, info->codepoint, subpixel, options, glyph)) {
            free(glyph);
            continue;
        }

        assert(info->cluster < len);
        glyph->public.cp = text[info->cluster];
        glyph->public.cols = cpwidth(glyph->public.cp);

        /* TODO: can’t reference font data, since the font may be
         * free:d before the text-run (and thus all the text-run’s
         * glyphs) */
        glyph->public.font_name = NULL;
        glyph->public.x += pos->x_offset / 64. * inst->pixel_size_fixup;
        glyph->public.y += pos->y_offset / 64. * inst->pixel_size_fixup;
        glyph->public.advance.x = pos->x_advance / 64. * inst->pixel_size_fixup;
        glyph->public.advance.y = pos->y_advance / 64. * inst->pixel_size_fixup;

        if (run->public->count >= run->size) {
            size_t new_glyphs_size = run->size * 2;
            const struct fcft_glyph **new_glyphs = realloc(
                run->public->glyphs, new_glyphs_size * sizeof(new_glyphs[0]));
            int *new_cluster = realloc(
                run->public->cluster, new_glyphs_size * sizeof(new_cluster[0]));

            if (new_glyphs == NULL || new_cluster == NULL) {
                free(new_glyphs);
                free(new_cluster);
                return false;
            }

            run->public->glyphs = new_glyphs;
            run->public->cluster = new_cluster;
            run->size = new_glyphs_size;
        }

        assert(run->public->count < run->size);
        run->public->cluster[run->public->count] = info->cluster;
        run->public->glyphs[run->public->count] = &glyph->public;
        run->public->count++;
    }

    return true;
}

FCFT_EXPORT struct fcft_text_run *
fcft_rasterize_text_run_utf32(
    struct fcft_font *_font, size_t len, const uint32_t text[static len],
    enum fcft_subpixel subpixel)
{
    struct font_priv *font = (struct font_priv *)_font;
    mtx_lock(&font->lock);

    LOG_DBG("rasterizing a %zu character text run", len);

    struct partial_run {
        size_t start;
        size_t len;
        struct instance *inst;
    };

    tll(struct partial_run) pruns = tll_init();

    struct text_run run = {
        .size = len,
        .public = malloc(sizeof(*run.public)),
    };

    if (run.public == NULL)
        goto err;

    run.public->glyphs = malloc(len * sizeof(run.public->glyphs[0]));
    run.public->cluster = malloc(len * sizeof(run.public->cluster[0]));
    run.public->count = 0;

    if (run.public->glyphs == NULL || run.public->cluster == NULL)
        goto err;


    tll_push_back(pruns, ((struct partial_run){.start = 0}));

    /* Split run into graphemes */
    utf8proc_int32_t state = 0;
    for (size_t i = 1; i < len; i++) {
        if (utf8proc_grapheme_break_stateful(text[i - 1], text[i], &state)) {
            state = 0;

            struct partial_run *prun = &tll_back(pruns);

            assert(i > prun->start);
            prun->len = i - prun->start;

            if (!font_for_grapheme(
                    font, prun->len, &text[prun->start], &prun->inst, true))
            {
                goto err;
            }

            tll_push_back(pruns, ((struct partial_run){.start = i}));
        }
    }

    /* “Close” that last run */
    {
        struct partial_run *prun = &tll_back(pruns);

        assert(prun->len == 0);
        prun->len = len - prun->start;

        if (!font_for_grapheme(
                font, prun->len, &text[prun->start], &prun->inst, true))
        {
            goto err;
        }
    }

#if defined(_DEBUG) && LOG_ENABLE_DBG
    LOG_DBG("%zu partial runs (before merge):", tll_length(pruns));
    tll_foreach(pruns, it) {
        const struct partial_run *prun = &it->item;
        LOG_DBG("  %.*ls (start=%zu, %zu chars), inst=%p",
                (int)prun->len, &text[prun->start], prun->start,
                prun->len, prun->inst);
    }
#endif

    /*
     * Merge consecutive graphemes if:
     *  - they belong to the same script (“language”)
     *  - they have the same font instance
     */
    {
        hb_buffer_t *hb_buf = hb_buffer_create();
        if (hb_buf == NULL)
            goto err;

        struct partial_run *prev = NULL;
        hb_script_t prev_script = HB_SCRIPT_INVALID;

        tll_foreach(pruns, it) {
            struct partial_run *prun = &it->item;

            /* Get script (“language”) of grapheme */
            hb_buffer_add_utf32(
                hb_buf, (const uint32_t *)text, len, prun->start, prun->len);
            hb_buffer_guess_segment_properties(hb_buf);

            hb_script_t script = hb_buffer_get_script(hb_buf);
            hb_buffer_clear_contents(hb_buf);

            if (prev == NULL) {
                prev = prun;
                prev_script = script;
                continue;
            }

            if (prev->inst == prun->inst && prev_script == script) {
                prev->len += prun->len;
                tll_remove(pruns, it);
            } else {
                prev = prun;
                prev_script = script;
            }
        }

        hb_buffer_destroy(hb_buf);
    }

#if defined(_DEBUG) && LOG_ENABLE_DBG
    LOG_DBG("%zu partial runs (after merge):", tll_length(pruns));
    tll_foreach(pruns, it) {
        const struct partial_run *prun = &it->item;
        LOG_DBG("  %.*ls (start=%zu, %zu chars), inst=%p",
                (int)prun->len, &text[prun->start], prun->start,
                prun->len, prun->inst);
    }
#endif

    /* Shape each partial run */
    tll_foreach(pruns, it) {
        const struct partial_run *prun = &it->item;

        bool ret = rasterize_partial_run(
            &run, prun->inst, (const uint32_t *)text, len,
            prun->start, prun->len, subpixel, &font->options);

        hb_buffer_clear_contents(prun->inst->hb_buf);
        if (!ret)
            goto err;
    }

    /* Re-alloc glyphs/cluster arrays */
    if (run.public->count > 0) {
        const struct fcft_glyph **final_glyphs = realloc(
            run.public->glyphs, run.public->count * sizeof(final_glyphs[0]));
        int *final_cluster = realloc(
            run.public->cluster, run.public->count * sizeof(final_cluster[0]));

        if ((final_glyphs == NULL || final_cluster == NULL) &&
            run.public->count > 0)
        {
            free(final_glyphs);
            free(final_cluster);
            goto err;
        }

        run.public->glyphs = final_glyphs;
        run.public->cluster = final_cluster;
    } else {
        free(run.public->glyphs);
        free(run.public->cluster);

        run.public->glyphs = NULL;
        run.public->cluster = NULL;
    }

    LOG_DBG("glyph count: %zu", run.public->count);

    tll_free(pruns);
    mtx_unlock(&font->lock);
    return run.public;

err:

    if (run.public != NULL) {
        for (size_t i = 0; i < run.public->count; i++) {
            assert(run.public->glyphs[i] != NULL);
            glyph_destroy(run.public->glyphs[i]);
        }

        free(run.public->glyphs);
        free(run.public->cluster);
        free(run.public);
    }

    tll_free(pruns);
    mtx_unlock(&font->lock);
    return NULL;
}

#else /* !FCFT_HAVE_HARFBUZZ || !FCFT_HAVE_UTF8PROC */

FCFT_EXPORT struct fcft_text_run *
fcft_rasterize_text_run_utf32(
    struct fcft_font *font, size_t len, const uint32_t text[static len],
    enum fcft_subpixel subpixel)
{
    return NULL;
}

#endif /* !FCFT_HAVE_HARFBUZZ */

FCFT_EXPORT void
fcft_text_run_destroy(struct fcft_text_run *run)
{
    if (run == NULL)
        return;

    for (size_t i = 0; i < run->count; i++) {
        assert(run->glyphs[i] != NULL);
        glyph_destroy(run->glyphs[i]);
    }

    free(run->glyphs);
    free(run->cluster);
    free(run);
}

FCFT_EXPORT void
fcft_destroy(struct fcft_font *_font)
{
    if (_font == NULL)
        return;

    struct font_priv *font = (struct font_priv *)_font;

    bool in_cache = false;
    mtx_lock(&font_cache_lock);
    tll_foreach(font_cache, it) {
        if (it->item.font == font) {

            in_cache = true;

            mtx_lock(&font->lock);
            if (--font->ref_counter > 0) {
                mtx_unlock(&font->lock);
                mtx_unlock(&font_cache_lock);
                return;
            }
            mtx_unlock(&font->lock);

            cnd_destroy(&it->item.cond);

            for (size_t i = 0; i < it->item.name_count; i++)
                free(it->item.names[i]);
            free(it->item.names);
            free(it->item.attributes);

            tll_remove(font_cache, it);
            break;
        }
    };
    mtx_unlock(&font_cache_lock);

    if (!in_cache) {
        mtx_lock(&font->lock);
        if (--font->ref_counter > 0) {
            mtx_unlock(&font->lock);
            return;
        }
        mtx_unlock(&font->lock);
    }

    tll_foreach(font->fallbacks, it)
        fallback_destroy(&it->item);

    tll_free(font->fallbacks);
    mtx_destroy(&font->lock);

    for (size_t i = 0;
         i < font->glyph_cache.size && font->glyph_cache.table != NULL;
         i++)
    {
        struct glyph_priv *entry = font->glyph_cache.table[i];

        if (entry == NULL)
            continue;

        glyph_destroy_private(entry);
    }
    free(font->glyph_cache.table);
    pthread_rwlock_destroy(&font->glyph_cache_lock);

#if defined(FCFT_HAVE_HARFBUZZ)
    for (size_t i = 0;
         i < font->grapheme_cache.size && font->grapheme_cache.table != NULL;
         i++)
    {
        struct grapheme_priv *entry = font->grapheme_cache.table[i];

        if (entry == NULL)
            continue;

        for (size_t j = 0; j < entry->public.count; j++) {
            assert(entry->public.glyphs[j] != NULL);
            glyph_destroy(entry->public.glyphs[j]);
        }

        free(entry->public.glyphs);
        free(entry->cluster);
        free(entry);
    }
    free(font->grapheme_cache.table);
    pthread_rwlock_destroy(&font->grapheme_cache_lock);
#endif

    free(font);
}

FCFT_EXPORT bool
fcft_kerning(struct fcft_font *_font, uint32_t left, uint32_t right,
             long *restrict x, long *restrict y)
{
    struct font_priv *font = (struct font_priv *)_font;

    if (x != NULL)
        *x = 0;
    if (y != NULL)
        *y = 0;

    mtx_lock(&font->lock);

    assert(tll_length(font->fallbacks) > 0);
    const struct instance *primary = tll_front(font->fallbacks).font;

    if (!FT_HAS_KERNING(primary->face))
        goto err;

    FT_UInt left_idx = FT_Get_Char_Index(primary->face, left);
    if (left_idx == 0)
        goto err;

    FT_UInt right_idx = FT_Get_Char_Index(primary->face, right);
    if (right_idx == 0)
        goto err;

    FT_Vector kerning;
    FT_Error err = FT_Get_Kerning(
        primary->face, left_idx, right_idx, FT_KERNING_DEFAULT, &kerning);

    if (err != FT_Err_Ok) {
        LOG_WARN("%s: failed to get kerning for %lc -> %lc: %s",
                 primary->path, (int)left, (int)right, ft_error_string(err));
        goto err;
    }

    if (x != NULL)
        *x = kerning.x / 64. * primary->pixel_size_fixup;
    if (y != NULL)
        *y = kerning.y / 64. * primary->pixel_size_fixup;

    LOG_DBG("%s: kerning: %lc -> %lc: x=%ld 26.6, y=%ld 26.6",
            primary->path, (int)left, (int)right,
            kerning.x, kerning.y);

    mtx_unlock(&font->lock);
    return true;

err:
    mtx_unlock(&font->lock);
    return false;
}

#if defined(_DEBUG)
static void __attribute__((constructor))
verify_precompose_table_is_sorted(void)
{
    uint32_t last_base = 0, last_comb = 0;

    for (size_t i = 0; i < ALEN(precompose_table); i++) {
        uint32_t base = precompose_table[i].base;
        uint32_t comb = precompose_table[i].comb;

        assert(base >= last_base);
        if (base != last_base)
            last_comb = 0;

        assert(comb >= last_comb);

        last_base = base;
        last_comb = comb;
    }
}
#endif /* _DEBUG */

FCFT_EXPORT uint32_t
fcft_precompose(const struct fcft_font *_font, uint32_t base, uint32_t comb,
                bool *base_is_from_primary,
                bool *comb_is_from_primary,
                bool *composed_is_from_primary)
{
    _Static_assert(2 * sizeof(uint32_t) <= sizeof(uint64_t),
                  "two wchars does not fit in an uint64_t");

    const struct font_priv *font = (const struct font_priv *)_font;

    assert(tll_length(font->fallbacks) > 0);
    const struct fallback *primary = &tll_front(font->fallbacks);

    if (font != NULL) {
        if (base_is_from_primary != NULL)
            *base_is_from_primary = FcCharSetHasChar(primary->charset, base);
        if (comb_is_from_primary != NULL)
            *comb_is_from_primary = FcCharSetHasChar(primary->charset, comb);
    }

    const uint64_t match = (uint64_t)base << 32 | comb;

    ssize_t start = 0;
    ssize_t end = (sizeof(precompose_table) / sizeof(precompose_table[0])) - 1;

    while (start <= end) {
        size_t middle = (start + end) / 2;

        const uint64_t maybe =
            (uint64_t)precompose_table[middle].base << 32 | precompose_table[middle].comb;

        if (maybe < match)
            start = middle + 1;
        else if (maybe > match)
            end = middle - 1;
        else {
            uint32_t composed = precompose_table[middle].replacement;
            if (font != NULL && composed_is_from_primary != NULL) {
                *composed_is_from_primary = FcCharSetHasChar(
                    primary->charset, composed);
            }
            return composed;
        }
    }

    if (composed_is_from_primary != NULL)
        *composed_is_from_primary = false;
    return (uint32_t)-1;
}

FCFT_EXPORT void
fcft_set_emoji_presentation(struct fcft_font *_font,
                            enum fcft_emoji_presentation presentation)
{
    struct font_priv *font = (struct font_priv *)_font;
    font->options.emoji_presentation = presentation;
}

static int
cpwidth(uint32_t cp)
{
#if defined(FCFT_HAVE_UTF8PROC)
    return utf8proc_charwidth((utf8proc_int32_t)cp);
#else
    return wcwidth((wchar_t)cp);
#endif
}

/* ---- inlined: log.c ----
 * [amalgamation] Placed last: this section includes <syslog.h>,
 * whose LOG_* priority macros replace log.h's LOG_*() macros.
 * Upstream log.c relies on that (LOG_ERR as a syslog priority,
 * not a logging call), and no section below needs the macros. */


#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>
#include <errno.h>
#include <assert.h>
#include <unistd.h>

#include <syslog.h>


static bool colorize = false;
static bool do_syslog = false;
static enum fcft_log_class log_level = FCFT_LOG_CLASS_NONE;

void
fcft_log_init(enum fcft_log_colorize _colorize, bool _do_syslog,
              enum fcft_log_class _log_level)
{
    /* Don't use colors if NO_COLOR is defined and not empty */
    const char *no_color_str = getenv("NO_COLOR");
    const bool no_color = no_color_str != NULL && no_color_str[0] != '\0';

    colorize = _colorize == FCFT_LOG_COLORIZE_NEVER ? false
        : _colorize == FCFT_LOG_COLORIZE_ALWAYS ? true
        : !no_color && isatty(STDERR_FILENO);
    do_syslog = _do_syslog;
    log_level = _log_level;
}

static void
_log(enum fcft_log_class log_class, const char *module, const char *file, int lineno,
     const char *fmt, int sys_errno, va_list va)
{
    if (log_class > log_level)
        return;

    const char *class = "abcd";
    int class_clr = 0;
    switch (log_class) {
    case FCFT_LOG_CLASS_NONE:     assert(false); class = "none"; class_clr = 31; break;
    case FCFT_LOG_CLASS_ERROR:    class = " err"; class_clr = 31; break;
    case FCFT_LOG_CLASS_WARNING:  class = "warn"; class_clr = 33; break;
    case FCFT_LOG_CLASS_INFO:     class = "info"; class_clr = 97; break;
    case FCFT_LOG_CLASS_DEBUG:    class = " dbg"; class_clr = 36; break;
    }

    char clr[16];
    snprintf(clr, sizeof(clr), "\033[%dm", class_clr);
    fprintf(stderr, "%s%s%s: ", colorize ? clr : "", class, colorize ? "\033[0m" : "");

    if (colorize)
        fprintf(stderr, "\033[2m");
    fprintf(stderr, "%s:%d: ", file, lineno);
    if (colorize)
        fprintf(stderr, "\033[0m");

    vfprintf(stderr, fmt, va);

    if (sys_errno != 0)
        fprintf(stderr, ": %s", strerror(sys_errno));

    fprintf(stderr, "\n");
}

static void
_sys_log(enum fcft_log_class log_class, const char *module,
         const char *file __attribute__((unused)),
         int lineno __attribute__((unused)),
         const char *fmt, int sys_errno, va_list va)
{
    if (!do_syslog)
        return;

    if (log_class > log_level)
        return;

    /* Map our log level to syslog's level */
    int level = -1;
    switch (log_class) {
    case FCFT_LOG_CLASS_NONE:     assert(false); level = LOG_ERR; break;
    case FCFT_LOG_CLASS_ERROR:    level = LOG_ERR; break;
    case FCFT_LOG_CLASS_WARNING:  level = LOG_WARNING; break;
    case FCFT_LOG_CLASS_INFO:     level = LOG_INFO; break;
    case FCFT_LOG_CLASS_DEBUG:    level = LOG_DEBUG; break;
    }

    assert(level != -1);

    const char *sys_err = sys_errno != 0 ? strerror(sys_errno) : NULL;

    va_list va2;
    va_copy(va2, va);

    /* Calculate required size of buffer holding the entire log message */
    int required_len = 0;
    required_len += strlen(module) + 2;  /* "%s: " */
    required_len += vsnprintf(NULL, 0, fmt, va2); va_end(va2);

    if (sys_errno != 0)
        required_len += strlen(sys_err) + 2; /* ": %s" */

    /* Format the msg */
    char *msg = malloc(required_len + 1);
    int idx = 0;

    idx += snprintf(&msg[idx], required_len + 1 - idx, "%s: ", module);
    idx += vsnprintf(&msg[idx], required_len + 1 - idx, fmt, va);

    if (sys_errno != 0) {
        snprintf(
            &msg[idx], required_len + 1 - idx, ": %s", strerror(sys_errno));
    }

    syslog(level, "%s", msg);
    free(msg);
}

void
fcft_log_msg(enum fcft_log_class log_class, const char *module,
        const char *file, int lineno, const char *fmt, ...)
{
    va_list ap1, ap2;
    va_start(ap1, fmt);
    va_copy(ap2, ap1);
    _log(log_class, module, file, lineno, fmt, 0, ap1);
    _sys_log(log_class, module, file, lineno, fmt, 0, ap2);
    va_end(ap1);
    va_end(ap2);
}

void fcft_log_errno(enum fcft_log_class log_class, const char *module,
                    const char *file, int lineno,
                    const char *fmt, ...)
{
    va_list ap1, ap2;
    va_start(ap1, fmt);
    va_copy(ap2, ap1);
    _log(log_class, module, file, lineno, fmt, errno, ap1);
    _sys_log(log_class, module, file, lineno, fmt, errno, ap2);
    va_end(ap1);
    va_end(ap2);
}

void fcft_log_errno_provided(enum fcft_log_class log_class, const char *module,
                             const char *file, int lineno, int _errno,
                             const char *fmt, ...)
{
    va_list ap1, ap2;
    va_start(ap1, fmt);
    va_copy(ap2, ap1);
    _log(log_class, module, file, lineno, fmt, _errno, ap1);
    _sys_log(log_class, module, file, lineno, fmt, _errno, ap2);
    va_end(ap1);
    va_end(ap2);
}


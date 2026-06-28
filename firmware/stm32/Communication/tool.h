#ifndef __TOOL_H__
#define __TOOL_H__

char *insert(char *s1, char *s2, int n);

typedef unsigned short     TUINT16;
typedef unsigned int     		TUINT32;

#define RGB565(R, G, B) \
    (((TUINT16) ((R) >> 3)) << 11) + (((TUINT16) ((G) >> 2)) << 5) + ((TUINT16) ((B) >> 3))
 
#define RGB888(R, G, B) \
    (((TUINT32) ((R) )) << 16) + (((TUINT32) ((G) <<8)) ) + ((TUINT32) ((B) ))


#endif

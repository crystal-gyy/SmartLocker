#include "tool.h"
#include "string.h"

char *insert(char *s1, char *s2, int n)
{
	int len1 = 0, len2 = 0, j = 0, k = 0;
	char s4[256];
//	char *s3 = s4;
	if (s1 == NULL)
		return NULL;
	if (s2 == NULL)
		return s1;
	len1 = strlen(s1);
	len2 = strlen(s2);

	if(n>len1)
		return NULL;
	for (int i = 0; i<n; i++) 
	{ 
		j++; 
	}
	for (int i= 0; i<len1; i++)
	{ 
		s4[k++] = s1[i];
	}
 
	for (int i = 0; i<len2; i++)
		s1[j++] = s2[i];

	for(int i=n;i<len1;i++)
		s1[j++]=s4[i];
 
	s1[j] = '\0';
	
 
	return s1;
}
 
